//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Internal implementation of CPuzzleMaker, Source-backed OpenGL
//          compatibility shim, studio/3DS model rendering, and Qt event queue
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include <time.h>

#include "puzzlemaker_internal.h"
#include "mainwindow.h"
#include "viewport.h"
#include "datamodel.h"
#include "editoritemfactory.h"
#include "editoruimanager.h"
#include "itemvmfexport.h"
#include "keybindings.h"
#include "reader3ds.h"
#include "render_utils.h"
#include "save_versioning.h"
#include "utils.h"

#if defined( PUZZLEMAKER_DLL_EXPORT )
// Client/Engine interface globals not provided by interfaces.lib in DLL builds
IVEngineClient		*engine				= NULL;
CGlobalVarsBase		*gpGlobals			= NULL;
IVModelInfoClient	*modelinfo			= NULL;
IVModelRender		*modelrender		= NULL;
IGameEventManager2	*gameeventmanager	= NULL;

void DefaultRenderBoundsWorldspace( IClientRenderable *pRenderable, Vector &absMins, Vector &absMaxs )
{
	Vector mins, maxs;
	pRenderable->GetRenderBounds( mins, maxs );

	const QAngle &angles = pRenderable->GetRenderAngles();
	if ( angles == vec3_angle )
	{
		const Vector &origin = pRenderable->GetRenderOrigin();
		VectorAdd( mins, origin, absMins );
		VectorAdd( maxs, origin, absMaxs );
	}
	else
	{
		TransformAABB( pRenderable->RenderableToWorldTransform(), mins, maxs, absMins, absMaxs );
	}
}
#endif

//-----------------------------------------------------------------------------
// Global PuzzleMaker singleton & interface pointer
//-----------------------------------------------------------------------------
CPuzzleMaker g_PuzzleMaker;

#if defined( PUZZLEMAKER_DLL_EXPORT )
PUZZLEMAKER_EXPORT IPuzzleMaker *g_pPuzzleMaker = &g_PuzzleMaker;
#else
IPuzzleMaker *g_pPuzzleMaker = &g_PuzzleMaker;
#endif

// Force linker to pull in stdafx.obj
extern int pch_func( void );
static int pch_func_ref = pch_func();

//-----------------------------------------------------------------------------
// Shadow tweaks parameters
//-----------------------------------------------------------------------------
namespace ShadowTweaks
{
	float flInclBias		= 65.0f;
	float flInclScale		= 0.0f;
	float flAzBias			= 135.0f;
	float flAzScale			= 0.0f;
	float flFov				= 31.0f;
	bool  bTwoSidedVoxels	= true;
	bool  bMainCamCulling	= false;
	bool  bCookie			= false;
	float flAmbient			= 0.175f;
	float flDirectional		= 0.275f;
	float flFlashlight		= 0.7f;
	float flDimLight		= 0.75f;
	float flDimDark			= 1.0f;
	float flZoomBias		= 0.0f;
	float flZoomScale		= 1.0f;
	float flNearZoomScale	= 0.5f;
	float flFarZoomScale	= 2.0f;
	float flDepthBias		= 0.003f;
	float flDepthSlopeBias	= 0.0f;
}

//-----------------------------------------------------------------------------
// CGLStateScope - RAII guard for Source MaterialSystem / OpenGL shim state
//-----------------------------------------------------------------------------
class CGLStateScope
{
public:
	CGLStateScope( void );
	~CGLStateScope( void );

	void ValidateMatrixStack( void );
};

CGLStateScope::CGLStateScope( void )
{
	g_PuzzleMaker.m_pGLState->m_pRenderContext.GetFrom( materials );

	int vx, vy, vw, vh;
	g_PuzzleMaker.m_pGLState->m_pRenderContext->GetViewport( vx, vy, vw, vh );
	g_PuzzleMaker.m_pGLState->m_nViewportWidth = vw;
	g_PuzzleMaker.m_pGLState->m_nViewportHeight = vh;

	QVector3D vOrigin, vForward, vRight, vUp;
	QColor flashlightColour;
	QMatrix4x4 viewMatrix;
	float flShadowFOV, flNearZ, flFarZ;
	g_PuzzleMaker.m_pWindow->GetViewport()->GetShadowMapParams( viewMatrix, vOrigin, vRight, vUp, vForward, flShadowFOV, flNearZ, flFarZ, flashlightColour );
	g_PuzzleMaker.m_pGLState->m_vShadowDir = vForward;

	g_PuzzleMaker.m_pGLState->m_pRenderContext->FlipCullMode();

	ValidateMatrixStack();

	glMatrixMode( MATERIAL_PROJECTION );
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode( MATERIAL_MODEL );
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode( MATERIAL_VIEW );
	glPushMatrix();
	glLoadIdentity();
}

CGLStateScope::~CGLStateScope( void )
{
	glMatrixMode( MATERIAL_PROJECTION );
	glPopMatrix();

	glMatrixMode( MATERIAL_MODEL );
	glPopMatrix();

	glMatrixMode( MATERIAL_VIEW );
	glPopMatrix();

	ValidateMatrixStack();

	g_PuzzleMaker.m_pGLState->m_pRenderContext->FlipCullMode();

	g_PuzzleMaker.m_pGLState->m_pRenderContext.SafeRelease();
}

void CGLStateScope::ValidateMatrixStack( void )
{
	while ( g_PuzzleMaker.m_pGLState->m_nMatrixStackDepth > 0 )
	{
		glPopMatrix();
	}
}

//-----------------------------------------------------------------------------
// CPuzzleModel - wraps either a Source studio MDL or a 3DS selection mesh
//-----------------------------------------------------------------------------
class CPuzzleModel : public CDefaultClientRenderable
{
private:
	CPuzzleModel( void );

public:
	CPuzzleModel( const char *pModelName, bool bAdjustPath );
	virtual ~CPuzzleModel( void );

	// IClientRenderable overrides
	virtual const Vector &GetRenderOrigin( void );
	virtual const model_t *GetModel( void ) const;
	virtual const QAngle &GetRenderAngles( void );
	virtual const matrix3x4_t &RenderableToWorldTransform( void );
	virtual bool ShouldDraw( void );
	virtual int DrawModel( int flags, const RenderableInstance_t &instance );
	virtual void GetRenderBounds( Vector &absMins, Vector &absMaxs );
	virtual void GetRenderBoundsWorldspace( Vector &absMins, Vector &absMaxs );
	virtual bool SetupBones( matrix3x4a_t *pBoneToWorldOut, int nMaxBones, int boneMask, float currentTime );

	float GetSequenceCycleRate( int iSequence );
	bool IsSequenceLooping( int iSequence );

	void Render( bool bWireframe, int nSequence, float flCycle );
	void AddQuad( const Vector &v0, const Vector &v1, const Vector &v2, const Vector &v3 );
	bool LoadModel( void );
	void UnloadModel( void );
	bool IsValid( void ) const;
	const char *Name( void ) const { return m_ModelName.Get(); }

private:
	QString					m_ModelName;
	bool					m_bIsSelectionModel;
	bool					m_bIsHandle;
	bool					m_bAdjustPath;
	bool					m_bLoaded;
	Vector					m_ModelOrigin;
	QAngle					m_ModelAngles;
	int						m_nSequence;
	float					m_flCycle;
	const model_t			*m_pModel;
	const studiohwdata_t	*m_pStudioHWData;
	CStudioHdr				m_StudioHdr;
	Reader3DS				m_3DSReader;
};

CPuzzleModel::CPuzzleModel( const char *pModelName, bool bAdjustPath )
	: m_ModelName( pModelName )
	, m_bIsHandle( false )
	, m_bAdjustPath( bAdjustPath )
	, m_bLoaded( false )
	, m_ModelOrigin( vec3_origin )
	, m_ModelAngles( vec3_angle )
	, m_nSequence( -1 )
	, m_flCycle( 0.0f )
	, m_pModel( NULL )
	, m_pStudioHWData( NULL )
{
	m_bIsSelectionModel = ( V_stristr( pModelName, "selection_" ) != NULL );
	if ( m_bIsSelectionModel )
	{
		m_ModelName.replace( QString( ".mdl" ), QString( ".3ds" ), Qt::CaseInsensitive );
		if ( m_bAdjustPath )
		{
			m_ModelName = QString( "models/puzzlemaker/" ) + m_ModelName;
		}
	}
	else if ( m_bAdjustPath )
	{
		QString testPath = QString( "models/props_map_editor/" ) + m_ModelName;
		m_bIsHandle = !g_pFullFileSystem->FileExists( testPath );
		if ( m_bIsHandle )
		{
			m_ModelName = QString( "models/handles_map_editor/" ) + m_ModelName;
		}
		else
		{
			m_ModelName = QString( "models/props_map_editor/" ) + m_ModelName;
		}
	}
}

CPuzzleModel::~CPuzzleModel( void )
{
}

const Vector &CPuzzleModel::GetRenderOrigin( void )
{
	return vec3_origin;
}

const model_t *CPuzzleModel::GetModel( void ) const
{
	return m_pModel;
}

const QAngle &CPuzzleModel::GetRenderAngles( void )
{
	return vec3_angle;
}

const matrix3x4_t &CPuzzleModel::RenderableToWorldTransform( void )
{
	static matrix3x4_t I;
	SetIdentityMatrix( I );
	return I;
}

bool CPuzzleModel::ShouldDraw( void )
{
	return true;
}

int CPuzzleModel::DrawModel( int flags, const RenderableInstance_t &instance )
{
	return 0;
}

void CPuzzleModel::GetRenderBounds( Vector &absMins, Vector &absMaxs )
{
	absMaxs.Init( 1.0f / 128.0f, 1.0f / 128.0f, 1.0f / 128.0f );
	absMins.Init( -1.0f / 128.0f, -1.0f / 128.0f, -1.0f / 128.0f );
}

void CPuzzleModel::GetRenderBoundsWorldspace( Vector &absMins, Vector &absMaxs )
{
	absMaxs.Init( 8000.0f, 8000.0f, 8000.0f );
	absMins.Init( -8000.0f, -8000.0f, -8000.0f );
}

bool CPuzzleModel::SetupBones( matrix3x4a_t *pBoneToWorldOut, int nMaxBones, int boneMask, float currentTime )
{
	if ( !m_pStudioHWData )
	{
		MDLHandle_t hMDL = modelinfo->GetCacheHandle( m_pModel );
		m_pStudioHWData = g_pMDLCache->GetHardwareData( hMDL );
	}

	int nBoneMask = BONE_USED_BY_VERTEX_AT_LOD( MAX( 0, m_pStudioHWData->m_RootLOD ) );
	IBoneSetup boneSetup( &m_StudioHdr, nBoneMask, NULL );

	Vector pos[MAXSTUDIOBONES];
	QuaternionAligned q[MAXSTUDIOBONES];
	boneSetup.InitPose( pos, q );

	static int nSequenceOverride = -1;
	m_nSequence = ( nSequenceOverride >= 0 ) ? nSequenceOverride : m_nSequence;
	m_nSequence = ( m_nSequence >= m_StudioHdr.GetNumSeq() ) ? 0 : m_nSequence;

	if ( m_nSequence >= 0 )
	{
		boneSetup.AccumulatePose( pos, q, m_nSequence, m_flCycle, 1.0f, gpGlobals->realtime, NULL );
	}

	Studio_BuildMatrices( &m_StudioHdr, m_ModelAngles, m_ModelOrigin, pos, q, -1, 1.0f / 128.0f, pBoneToWorldOut, nBoneMask );
	return true;
}

float CPuzzleModel::GetSequenceCycleRate( int iSequence )
{
	if ( !m_StudioHdr.IsValid() )
	{
		return 1.0f;
	}

	return Studio_CPS( &m_StudioHdr, m_StudioHdr.pSeqdesc( iSequence ), iSequence, NULL );
}

bool CPuzzleModel::IsSequenceLooping( int iSequence )
{
	if ( !m_StudioHdr.IsValid() )
	{
		return false;
	}

	return ( m_StudioHdr.pSeqdesc( iSequence ).flags & STUDIO_LOOPING ) != 0;
}

void CPuzzleModel::Render( bool bWireframe, int nSequence, float flCycle )
{
	if ( !m_bLoaded )
	{
		return;
	}

	if ( m_bIsSelectionModel )
	{
		int numTris = m_3DSReader.TriArraySize();
		QColor obnoxiousRed( 255, 0, 0, 255 );

		if ( bWireframe )
		{
			glBeginLines( 3 * numTris, 1 );
			for ( int i = 0; i < numTris; ++i )
			{
				Reader3DS::Face_t f = m_3DSReader.FaceAt( i );
				QVector3D v0 = m_3DSReader.VertexPosAt( f.v1 );
				QVector3D v1 = m_3DSReader.VertexPosAt( f.v2 );
				QVector3D v2 = m_3DSReader.VertexPosAt( f.v3 );
				DrawLine( v0, v1, obnoxiousRed, obnoxiousRed, true );
				DrawLine( v1, v2, obnoxiousRed, obnoxiousRed, true );
				DrawLine( v2, v0, obnoxiousRed, obnoxiousRed, true );
			}
		}
		else
		{
			glBegin( GL_TRIANGLES, numTris );
			for ( int i = 0; i < numTris; ++i )
			{
				Reader3DS::Face_t f = m_3DSReader.FaceAt( i );
				QVector3D v0 = m_3DSReader.VertexPosAt( f.v1 );
				QVector3D v1 = m_3DSReader.VertexPosAt( f.v2 );
				QVector3D v2 = m_3DSReader.VertexPosAt( f.v3 );
				glVertex3f( v0.x(), v0.y(), v0.z() );
				glVertex3f( v1.x(), v1.y(), v1.z() );
				glVertex3f( v2.x(), v2.y(), v2.z() );
			}
		}
		glEnd();
	}
	else
	{
		MaterialMatrixMode_t nOldMatrixMode = g_PuzzleMaker.GLState().m_nMatrixMode;

		glMatrixMode( MATERIAL_MODEL );
		glPushMatrix();
		glMatrixMode( MATERIAL_VIEW );
		glPushMatrix();

		g_PuzzleMaker.GLState().m_pRenderContext->FlipCullMode();

		{
			MDLCACHE_CRITICAL_SECTION_( g_pMDLCache );

			if ( m_bIsHandle )
			{
				g_pStudioRender->SetLocalLights( 0, NULL );
				Vector ambientLightColors[6];
				for ( int i = 0; i < 6; ++i )
				{
					ambientLightColors[i].Init( 1.0f, 1.0f, 1.0f );
				}
				g_pStudioRender->SetAmbientLightColors( ambientLightColors );
			}
			else
			{
				bool bShadows = g_PuzzleMaker.GLState().m_bShadowsEnabled;
				float flDirectional = bShadows ? ShadowTweaks::flDirectional : 0.75f;
				float flAmbient = bShadows ? ShadowTweaks::flAmbient : 0.35f;

				LightDesc_t light;
				const Vector vLightDir = g_PuzzleMaker.GLState().m_vShadowDir;
				light.InitDirectional( vLightDir, Vector( flDirectional, flDirectional, flDirectional * 0.9f ) );
				g_pStudioRender->SetLocalLights( 1, &light );

				Vector ambientLightColors[6];
				for ( int i = 0; i < 6; ++i )
				{
					ambientLightColors[i].Init( flAmbient, flAmbient, flAmbient );
				}
				g_pStudioRender->SetAmbientLightColors( ambientLightColors );
			}

			VMatrix objectToWorld;
			glMatrixMode( MATERIAL_MODEL );
			g_PuzzleMaker.GLState().m_pRenderContext->GetMatrix( MATERIAL_MODEL, &objectToWorld );
			glLoadIdentity();

			m_ModelOrigin.x = objectToWorld.m[0][3];
			m_ModelOrigin.y = objectToWorld.m[1][3];
			m_ModelOrigin.z = objectToWorld.m[2][3];
			MatrixToAngles( objectToWorld, m_ModelAngles );

			DrawModelInfo_t info;
			memset( &info, 0, sizeof( info ) );

			m_nSequence = nSequence;
			m_flCycle = flCycle;

			matrix3x4a_t *pBoneToWorld = modelrender->DrawModelShadowSetup( this, 0, 0, &info, NULL );
			if ( pBoneToWorld )
			{
				float colorMod[4];
				colorMod[0] = g_PuzzleMaker.GLState().m_Color.r() / 255.0f;
				colorMod[1] = g_PuzzleMaker.GLState().m_Color.g() / 255.0f;
				colorMod[2] = g_PuzzleMaker.GLState().m_Color.b() / 255.0f;
				colorMod[3] = g_PuzzleMaker.GLState().m_Color.a() / 255.0f;

				g_pStudioRender->SetColorModulation( colorMod );
				g_pStudioRender->SetAlphaModulation( colorMod[3] );

				Vector vOrigin( 0.0f, 0.0f, 0.0f );
				g_pStudioRender->DrawModel( NULL, info, pBoneToWorld, NULL, NULL, vOrigin, STUDIORENDER_DRAW_ENTIRE_MODEL );

				g_PuzzleMaker.GLState().m_pRenderContext->SetFlashlightMode( g_PuzzleMaker.GLState().m_bFlashlightPass );
			}
		}

		g_PuzzleMaker.GLState().m_pRenderContext->FlipCullMode();

		glMatrixMode( MATERIAL_VIEW );
		glPopMatrix();
		glMatrixMode( MATERIAL_MODEL );
		glPopMatrix();

		glMatrixMode( nOldMatrixMode );
	}
}

void CPuzzleModel::AddQuad( const Vector &v0, const Vector &v1, const Vector &v2, const Vector &v3 )
{
	Vector verts[4] = { v0, v1, v2, v3 };
	for ( int i = 0; i < 4; ++i )
	{
		m_3DSReader.m_vecfvertU.AddToTail( 0.0f );
		m_3DSReader.m_vecfvertV.AddToTail( 0.0f );
		m_3DSReader.m_vecfvertX.AddToTail( verts[i].x );
		m_3DSReader.m_vecfvertY.AddToTail( verts[i].y );
		m_3DSReader.m_vecfvertZ.AddToTail( verts[i].z );
	}

	int nBase = ( m_3DSReader.m_vecFaces1.Count() / 2 ) * 4;
	m_3DSReader.m_vecFaces1.AddToTail( (unsigned short)nBase );
	m_3DSReader.m_vecFaces2.AddToTail( (unsigned short)( nBase + 1 ) );
	m_3DSReader.m_vecFaces3.AddToTail( (unsigned short)( nBase + 2 ) );

	m_3DSReader.m_vecFaces1.AddToTail( (unsigned short)nBase );
	m_3DSReader.m_vecFaces2.AddToTail( (unsigned short)( nBase + 2 ) );
	m_3DSReader.m_vecFaces3.AddToTail( (unsigned short)( nBase + 3 ) );
}

bool CPuzzleModel::LoadModel( void )
{
	if ( !m_bLoaded )
	{
		if ( m_bIsSelectionModel )
		{
			if ( !m_3DSReader.SetFile( m_ModelName ) || !m_3DSReader.ReadFile() )
			{
				qDebug() << "Failed to load selection mesh:" << m_ModelName;

				// Fallback unit cube selection mesh (-0.2 .. +0.2)
				AddQuad( Vector( -0.2f, -0.2f, -0.2f ), Vector( -0.2f, -0.2f,  0.2f ), Vector( -0.2f,  0.2f,  0.2f ), Vector( -0.2f,  0.2f, -0.2f ) );
				AddQuad( Vector(  0.2f, -0.2f, -0.2f ), Vector(  0.2f,  0.2f, -0.2f ), Vector(  0.2f,  0.2f,  0.2f ), Vector(  0.2f, -0.2f,  0.2f ) );
				AddQuad( Vector( -0.2f, -0.2f, -0.2f ), Vector(  0.2f, -0.2f, -0.2f ), Vector(  0.2f, -0.2f,  0.2f ), Vector( -0.2f, -0.2f,  0.2f ) );
				AddQuad( Vector( -0.2f,  0.2f, -0.2f ), Vector( -0.2f,  0.2f,  0.2f ), Vector(  0.2f,  0.2f,  0.2f ), Vector(  0.2f,  0.2f, -0.2f ) );
				AddQuad( Vector( -0.2f, -0.2f, -0.2f ), Vector( -0.2f,  0.2f, -0.2f ), Vector(  0.2f,  0.2f, -0.2f ), Vector(  0.2f, -0.2f, -0.2f ) );
				AddQuad( Vector( -0.2f, -0.2f,  0.2f ), Vector(  0.2f, -0.2f,  0.2f ), Vector(  0.2f,  0.2f,  0.2f ), Vector( -0.2f,  0.2f,  0.2f ) );

				m_bLoaded = true;
				return IsValid();
			}
		}
		else
		{
			const model_t *pModel = modelinfo->FindOrLoadModel( m_ModelName );
			MDLHandle_t hMDL = modelinfo->GetCacheHandle( pModel );
			const studiohdr_t *pStudioHdr = g_pMDLCache->GetStudioHdr( hMDL );
			if ( pModel && pStudioHdr )
			{
				m_pModel = pModel;
				m_StudioHdr.Init( pStudioHdr, g_pMDLCache );
			}
		}

		m_bLoaded = true;
	}

	return IsValid();
}

void CPuzzleModel::UnloadModel( void )
{
	if ( m_bLoaded )
	{
		if ( m_bIsSelectionModel )
		{
			m_3DSReader.UnloadFile();
		}
		else
		{
			m_pModel = NULL;
			m_pStudioHWData = NULL;
			m_StudioHdr.Init( NULL, NULL );
		}

		m_bLoaded = false;
	}
}

bool CPuzzleModel::IsValid( void ) const
{
	if ( !m_bIsSelectionModel )
	{
		if ( !m_pModel )
		{
			return false;
		}
		if ( V_stricmp( m_StudioHdr.pszName(), "error.mdl" ) == 0 )
		{
			return false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// CPuzzleTexture - wraps an UnlitGeneric + VertexLitGeneric flashlight material pair
//-----------------------------------------------------------------------------
class CPuzzleTexture
{
private:
	CPuzzleTexture( void );

public:
	CPuzzleTexture( const char *pTextureName, bool bAdjustPath );
	virtual ~CPuzzleTexture( void );

	IMaterial *GetMaterial( void );
	bool LoadTexture( void );
	void UnloadTexture( void );
	const char *Name( void ) { return m_TextureName.Get(); }

private:
	CUtlString			m_TextureName;
	bool				m_bShouldAdjustPath;
	CMaterialReference	m_Material;
	CMaterialReference	m_FlashlightMaterial;
};

CPuzzleTexture::CPuzzleTexture( const char *pTextureName, bool bAdjustPath )
	: m_TextureName( pTextureName )
	, m_bShouldAdjustPath( bAdjustPath )
{
}

CPuzzleTexture::~CPuzzleTexture( void )
{
}

IMaterial *CPuzzleTexture::GetMaterial( void )
{
	IMaterial *pOverride = g_PuzzleMaker.GLState().m_pOverrideMaterial;
	if ( pOverride )
	{
		return pOverride;
	}

	return g_PuzzleMaker.GLState().m_bFlashlightPass ? (IMaterial *)m_FlashlightMaterial : (IMaterial *)m_Material;
}

bool CPuzzleTexture::LoadTexture( void )
{
	if ( !m_Material.IsValid() )
	{
		if ( m_bShouldAdjustPath )
		{
			bool bIsProp = g_pFullFileSystem->FileExists( QString( "materials/models/props_map_editor/" ) + (const char *)m_TextureName + ".vtf" );
			if ( bIsProp )
			{
				m_TextureName = QString( "models/props_map_editor/" ) + (const char *)m_TextureName;
			}
			else
			{
				m_TextureName = QString( "models/handles_map_editor/" ) + (const char *)m_TextureName;
			}
			m_bShouldAdjustPath = false;
		}

		KeyValues *pVMTKeyValues = new KeyValues( "UnlitGeneric" );
		pVMTKeyValues->SetString( "$basetexture", m_TextureName );
		pVMTKeyValues->SetInt( "$vertexcolor", 1 );
		pVMTKeyValues->SetInt( "$vertexalpha", 1 );
		pVMTKeyValues->SetInt( "$translucent", 1 );
		m_Material.Init( materials->CreateMaterial( m_TextureName, pVMTKeyValues ) );

		KeyValues *pVMTKeyValues2 = new KeyValues( "VertexLitGeneric" );
		pVMTKeyValues2->SetString( "$basetexture", m_TextureName );
		pVMTKeyValues2->SetInt( "$vertexcolor", 1 );
		pVMTKeyValues2->SetInt( "$vertexalpha", 1 );
		pVMTKeyValues2->SetInt( "$translucent", 1 );
		pVMTKeyValues2->SetInt( "$flashlightnolambert", 1 );
		m_FlashlightMaterial.Init( materials->CreateMaterial( m_TextureName, pVMTKeyValues2 ) );

		if ( !m_Material.IsValid() )
		{
			return false;
		}
	}

	return m_FlashlightMaterial.IsValid();
}

void CPuzzleTexture::UnloadTexture( void )
{
	m_Material.Shutdown( true );
	m_FlashlightMaterial.Shutdown( true );
}

//-----------------------------------------------------------------------------
// CPuzzleMaker implementation
//-----------------------------------------------------------------------------
CPuzzleMaker::CPuzzleMaker( void )
	: m_bShowing( false )
	, m_bActive( false )
	, m_flTransition( 0.0f )
	, m_flZoomScale( 1.0f )
	, m_bInputEnabled( false )
	, m_LastUpdateFrame( -1 )
	, m_bIsInLevel( false )
	, m_bCanQuitGame( false )
	, m_nCachedSSSlot( 0 )
	, m_pWindow( NULL )
	, m_pGLState( NULL )
	, m_pFrame( NULL )
	, m_bSnapshotDirty( false )
	, m_nOldMatQueueMode( INT_MAX )
	, m_nCursorX( 0 )
	, m_nCursorY( 0 )
	, m_bScreenshotRequested( false )
	, m_bScreenshotForAutoSave( false )
	, m_pfnScreenshot( NULL )
	, m_bIsSaving( false )
	, m_flSaveStartTime( 0.0f )
	, m_bHasToggledViewMode( false )
{
	m_Models.AddToTail( new CPuzzleModel( "error.mdl", false ) );
	m_Textures.AddToTail( new CPuzzleTexture( "vgui/white", false ) );
	m_pGLState = new GLGlobalState();
}

CPuzzleMaker::~CPuzzleMaker( void )
{
	IQEvent *pEvent = NULL;
	while ( m_EventQueue.PopItem( &pEvent ) )
	{
		delete pEvent;
	}

	for ( int i = 0; i < m_Models.Count(); ++i )
	{
		delete m_Models[i];
	}

	for ( int i = 0; i < m_Textures.Count(); ++i )
	{
		delete m_Textures[i];
	}

	delete m_pWindow;
	delete m_pGLState;
}

void CPuzzleMaker::Connect(
	IFileSystem *_g_pFullFileSystem, IVEngineClient *_engine, IMaterialSystem *_materials, CGlobalVarsBase *_gpGlobals,
	IMDLCache *_g_pMDLCache, IVModelInfoClient *_modelinfo, IVModelRender *_modelrender, IStudioRender *_g_pStudioRender,
	vgui::ISurface *_g_pVGuiSurface, vgui::IInput *_g_pVGuiInput, vgui::IVGUILocalize *_g_pVGuiLocalize,
	IProcessUtils *_g_pProcessUtils, ICvar *_g_pCVar, IGameEventManager2 *_g_pGameEventManager )
{
#if defined( PUZZLEMAKER_DLL_EXPORT )
	g_pFullFileSystem	= _g_pFullFileSystem;
	engine				= _engine;
	materials			= _materials;
	gpGlobals			= _gpGlobals;
	g_pMDLCache			= _g_pMDLCache;
	modelinfo			= _modelinfo;
	modelrender			= _modelrender;
	g_pStudioRender		= _g_pStudioRender;
	g_pVGuiSurface		= _g_pVGuiSurface;
	g_pVGuiInput		= _g_pVGuiInput;
	g_pVGuiLocalize		= _g_pVGuiLocalize;
	g_pProcessUtils		= _g_pProcessUtils;
	g_pCVar				= _g_pCVar;
	gameeventmanager	= _g_pGameEventManager;
#endif
}

void CPuzzleMaker::PostInit( CPuzzleMakerFrame *pFrame )
{
	m_pFrame = pFrame;

	m_pWindow = new CQP2EditorMainWindow();
	m_pWindow->m_pViewport->initializeGL();
	m_pWindow->m_pViewport->OutlineWipeSpeedChanged( 4 );
	m_pWindow->CheckForAutoSave();

	int nScreenWidth, nScreenHeight;
	g_pVGuiSurface->GetScreenSize( nScreenWidth, nScreenHeight );
	m_nCursorX = nScreenWidth / 2;
	m_nCursorY = nScreenHeight / 2;

	{
		KeyValues *pVMTKeyValues = new KeyValues( "DepthWrite" );
		pVMTKeyValues->SetInt( "$no_fullbright", 1 );
		pVMTKeyValues->SetInt( "$alphatest", 0 );
		pVMTKeyValues->SetInt( "$nocull", 0 );
		m_pDepthWrite.Init( "DepthWrite", TEXTURE_GROUP_OTHER, pVMTKeyValues );
	}

	m_ShadowCookieTexture.Init( "effects/flashlight_security001", TEXTURE_GROUP_OTHER );
	m_NoShadowCookieTexture.Init( "effects/flashlight002", TEXTURE_GROUP_OTHER );

	{
		KeyValues *pVMTKeyValues = new KeyValues( "UnlitGeneric" );
		pVMTKeyValues->SetString( "$basetexture", "_rt_FullScreen" );
		pVMTKeyValues->SetInt( "$nocull", 1 );
		pVMTKeyValues->SetInt( "$nofog", 1 );
		pVMTKeyValues->SetInt( "$ignorez", 1 );
		m_pSnapshot.Init( "FreezeFrame_FullScreen", TEXTURE_GROUP_OTHER, pVMTKeyValues );
	}
}

void CPuzzleMaker::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	g_pUIManager->SetFont( UI_SMALL_FONT, QFont( pScheme->GetFont( "FriendsListStatusLine", true ) ) );
	g_pUIManager->SetFont( UI_MEDIUM_FONT, QFont( pScheme->GetFont( "ConfirmationText", true ) ) );
	g_pUIManager->SetFont( UI_LARGE_FONT, QFont( pScheme->GetFont( "FriendsList", true ) ) );
	g_pUIManager->SetFont( UI_FIXED_SMALL_FONT, QFont( pScheme->GetFont( "PuzzleMakerUISmall", false ) ) );
	g_pUIManager->SetFont( UI_FIXED_TINY_FONT, QFont( pScheme->GetFont( "FriendsListStatusLine", true ) ) );
	g_pUIManager->SetFont( UI_FIXED_SMALL_FONT_ITALIC, QFont( pScheme->GetFont( "PuzzleMakerUISmallItalic", false ) ) );
	g_pUIManager->SetFont( UI_FIXED_MENU_FONT_BOLD, QFont( pScheme->GetFont( "PuzzleMakerUIMenuBold", false ) ) );
	g_pUIManager->SetFont( UI_FIXED_MEDIUM_FONT, QFont( pScheme->GetFont( "PuzzleMakerUIMedium", false ) ) );

	int nScreenWidth, nScreenHeight;
	g_pVGuiSurface->GetScreenSize( nScreenWidth, nScreenHeight );
	g_pUIManager->Resize( nScreenWidth, nScreenHeight );
}

void CPuzzleMaker::LevelInitPreEntity( void )
{
	qDebug() << "--------START loading assets--------\n";

	for ( int i = 0; i < m_Models.Count(); ++i )
	{
		m_Models[i]->LoadModel();
	}

	for ( int i = 0; i < m_Textures.Count(); ++i )
	{
		m_Textures[i]->LoadTexture();
	}

	qDebug() << "---------END loading assets---------\n";
}

void CPuzzleMaker::LevelInitPostEntity( void )
{
	m_bIsInLevel = true;
	FrameUpdate( true );

	// portal2_src: precache the editor sounds again, a level load resets the sound precache list
	PrecacheSounds();

	if ( m_bShowing )
	{
		ConVarRef puzzlemaker_play_sounds( "puzzlemaker_play_sounds" );
		if ( puzzlemaker_play_sounds.GetBool() )
		{
			m_pFrame->PlaySoundEffect( "P2Editor.OnEditorStartup" );
		}
	}
}

void CPuzzleMaker::LevelShutdownPostEntity( void )
{
	engine->ClientCmd_Unrestricted( "unpause nomsg" );
	m_bIsInLevel = false;

	for ( int i = 0; i < m_Models.Count(); ++i )
	{
		m_Models[i]->UnloadModel();
	}

	for ( int i = 0; i < m_Textures.Count(); ++i )
	{
		m_Textures[i]->UnloadTexture();
	}
}

void CPuzzleMaker::Shutdown( void )
{
	m_EventQueue.PushItem( new QEvent( QEvent::Close ) );
	ProcessQtEventQueue();
}

void CPuzzleMaker::SetPuzzleName( const char *name )
{
	CUtlString fullName( name );
	if ( V_stristr( name, ".p2c" ) == NULL )
	{
		fullName += ".p2c";
	}
	m_pWindow->SetPuzzleFileName( QString( (const char *)fullName ) );
}

void CPuzzleMaker::LoadPuzzle_Dev( const char *name )
{
	SetPuzzleName( QString( "..\\sdk_content\\puzzles\\" ) + name );
	m_pWindow->OpenChamberSlot();
}

void CPuzzleMaker::SavePuzzle_Dev( const char *name )
{
	CUtlString oldPuzzleName = GetPuzzleInfo().m_strPuzzleTitle;
	SetPuzzleName( QString( "..\\sdk_content\\puzzles\\" ) + name );
	m_pWindow->SaveChamberAs();
	SetPuzzleName( oldPuzzleName );
}

void CPuzzleMaker::ExportPuzzle_Dev( const char *name )
{
	char szOldPuzzleName[MAX_PATH];
	const char *pOldPuzzleFileName = GetPuzzleInfo().m_strPuzzleTitle;
	V_strncpy( szOldPuzzleName, pOldPuzzleFileName, sizeof( szOldPuzzleName ) );

	m_pWindow->SetPuzzleTitle( QString( name ) );
	m_pWindow->ExportFileToVMF();
	m_pWindow->SetPuzzleTitle( QString( szOldPuzzleName ) );
}

void CPuzzleMaker::PublishPuzzle_Dev( void )
{
	m_pWindow->PublishToSteam();
}

void CPuzzleMaker::AutoSave_Dev( void )
{
	m_pWindow->SaveChamber( true );
}

void CPuzzleMaker::UpdateSaveFileVersion( KeyValues *pKeyValues, const char *pFileName )
{
	QString strFileName( pFileName );
	UpdateSaveFileVersionInternal( static_cast< CKeyValues * >( pKeyValues ), strFileName );
}

bool CPuzzleMaker::IsInCoopSession( void )
{
	return engine->GetMaxClients() > 1;
}

QString CPuzzleMaker::GetSteamIDPath( void ) const
{
	const char *pSaveDir = engine->GetSaveDirName();
	char szSaveDir[MAX_PATH];
	int nSaveDirLen = V_strlen( pSaveDir );
	V_strncpy( szSaveDir, pSaveDir, MIN( (int)sizeof( szSaveDir ), nSaveDirLen ) );
	V_FixSlashes( szSaveDir, '\\' );

	char *pLastSeparator = V_strrchr( szSaveDir, '\\' );
	if ( pLastSeparator )
	{
		char steamID[MAX_PATH];
		V_strncpy( steamID, pLastSeparator + 1, V_strlen( pLastSeparator + 1 ) + 1 );
		return QString( steamID ) + "\\";
	}

	return QString( "" );
}

void CPuzzleMaker::NewPuzzle( bool bFromGameMenu )
{
	if ( m_pWindow->NewChamber( bFromGameMenu ) )
	{
		m_pWindow->SetSteamIDPath( GetSteamIDPath() );
	}
	m_bIsSaving = false;
}

void CPuzzleMaker::LoadPuzzle( const char *name )
{
	m_pWindow->ResetPuzzleData();
	m_pWindow->SetPuzzleFileName( QString( name ) );
	m_pWindow->SetSteamIDPath( GetSteamIDPath() );
	m_pWindow->OpenChamber( QString( name ) );
	m_bIsSaving = false;
}

void CPuzzleMaker::SavePuzzle( bool bGenerateFileName )
{
	if ( GetPuzzleInfo().m_strPuzzleTitle == UNTITILED_PUZZLE_NAME )
	{
		engine->ClientCmd_Unrestricted( "puzzlemaker_save_chamber" );
		return;
	}

	if ( bGenerateFileName || GetPuzzleInfo().m_strPuzzleFileName.Length() == 0 )
	{
		__int64 timeNow = _time64( NULL );
		QString strpath = PUZZLE_PATH + (const char *)GetPuzzleInfo().m_strSteamIDPath + QString::number( timeNow );

		m_pWindow->SetPuzzleFileID( 0 );
		m_pWindow->SetTimeStampCreated( timeNow );
		SetPuzzleName( strpath.Get() );
	}

	m_bIsSaving = true;
	m_flSaveStartTime = (float)g_flCurTime;

	if ( m_pWindow->SaveChamberAs() )
	{
		if ( g_TestChamber.GetHasPreviewed() )
		{
			QString src = PORTAL2_INSTALL_FOLDER + EXPORT_PATH + PREVIEW_FILE_NAME + ".bsp";
			QString dest = PORTAL2_MOD_FOLDER + "maps/puzzlemaker/" + (const char *)GetPuzzleInfo().m_strSteamIDPath + QString::number( (__int64)GetPuzzleInfo().m_uTimeStamp_Created ) + ".bsp";
			m_pWindow->CopyFileTo( src, dest );
		}

		QString src = PORTAL2_MOD_FOLDER + PUZZLE_PATH + (const char *)GetPuzzleInfo().m_strSteamIDPath + "untitled.jpg";
		QFileInfo fileInfo( QString( GetPuzzleInfo().m_strPuzzleFileName.Get() ) );
		QString dest = PORTAL2_MOD_FOLDER + PUZZLE_PATH + (const char *)GetPuzzleInfo().m_strSteamIDPath + fileInfo.completeBaseName() + ".jpg";
		m_pWindow->CopyFileTo( src, dest );

		QString strAutosavePath = PUZZLE_PATH + (const char *)GetPuzzleInfo().m_strSteamIDPath + AUTOSAVE_FILE_NAME;
		char szFullPath[MAX_PATH];
		V_strncpy( szFullPath, strAutosavePath, sizeof( szFullPath ) );
		V_FixSlashes( szFullPath, '\\' );
		g_pFullFileSystem->RemoveFile( szFullPath, NULL );
	}
}

void CPuzzleMaker::CompilePuzzle( void )
{
	if ( !m_pWindow->IsCompiling() )
	{
		m_pWindow->ExportAndCompileForPreview();
	}
}

void CPuzzleMaker::CancelCompile( void )
{
	m_pWindow->CompileCanceled();
}

bool CPuzzleMaker::IsCompiling( void )
{
	return m_pWindow->IsCompiling();
}

void CPuzzleMaker::SetActive( bool bActive )
{
	if ( m_bActive == bActive )
	{
		return;
	}

	m_bActive = bActive;

	ConVarRef puzzlemaker_active( "puzzlemaker_active" );
	puzzlemaker_active.SetValue( bActive ? 1 : 0 );

	if ( m_bActive )
	{
		engine->ExecuteClientCmd( "cl_puzzlemaker_activate" );
		m_bHasToggledViewMode = false;
	}
	else
	{
		IGameEvent *event = gameeventmanager->CreateEvent( "puzzlemaker_showing" );
		if ( event )
		{
			gameeventmanager->FireEventClientSide( event );
		}

		m_pWindow->ClearAutoSaveFlag();

		ConVarRef in_forceuser( "in_forceuser" );
		in_forceuser.SetValue( 0 );

		engine->ExecuteClientCmd( "cl_puzzlemaker_deactivate" );
	}
}

bool CPuzzleMaker::GetActive( void ) const
{
	return m_bActive;
}

bool CPuzzleMaker::RequestQuitGame( PuzzleMakerQuitReason_t reason )
{
	if ( CanQuitGame() )
	{
		return true;
	}

	if ( HasUnsavedChanges() )
	{
		m_pWindow->m_pViewport->KeyAction_Quit( reason );
		return false;
	}

	SetActive( false );
	return true;
}

bool CPuzzleMaker::CanQuitGame( void )
{
	return m_bCanQuitGame || !m_bActive || !engine->IsInGame();
}

void CPuzzleMaker::QuitGame( void )
{
	SetActive( false );
	m_bCanQuitGame = true;
	engine->ClientCmd_Unrestricted( "quit" );
}

bool CPuzzleMaker::HasUnsavedChanges( void )
{
	return g_TestChamber.GetChamberDirty();
}

bool CPuzzleMaker::HasUncompiledChanges( void )
{
	return g_TestChamber.GetPreviewDirty();
}

bool CPuzzleMaker::HasErrors( void )
{
	return !g_ItemManager.AllItemsValid();
}

bool CPuzzleMaker::IsOverLimits( void )
{
	return g_pUIManager->IsOverLimits();
}

bool CPuzzleMaker::IsSaving( void )
{
	return m_bIsSaving;
}

void CPuzzleMaker::UpdateSaveAsync( void )
{
	if ( m_bIsSaving )
	{
		if ( !m_bActive )
		{
			m_bIsSaving = false;
		}
		if ( ( g_flCurTime - m_flSaveStartTime ) >= 2.0 )
		{
			m_bIsSaving = false;
		}
	}
}

void CPuzzleMaker::TakeScreenshotAsync( void (*pfnScreenshotCallback)( const char * ), bool bUsePuzzleName, bool bAutoSave )
{
	const PuzzleFilesInfo_t &puzzleInfo = GetPuzzleInfo();
	if ( bUsePuzzleName && puzzleInfo.m_strPuzzleFileName.Length() != 0 )
	{
		QFileInfo fileInfo( QString( puzzleInfo.m_strPuzzleFileName.Get() ) );
		m_pWindow->SetScreenShotName( PORTAL2_MOD_FOLDER + PUZZLE_PATH + (const char *)GetPuzzleInfo().m_strSteamIDPath + fileInfo.completeBaseName() + ".jpg" );
	}
	else
	{
		m_pWindow->SetScreenShotName( PORTAL2_MOD_FOLDER + PUZZLE_PATH + (const char *)GetPuzzleInfo().m_strSteamIDPath + "untitled.jpg" );
	}

	m_bScreenshotRequested = true;
	m_bScreenshotForAutoSave = bAutoSave;
	m_pfnScreenshot = pfnScreenshotCallback;
}

void CPuzzleMaker::UpdateScreenshotAsync( void )
{
	if ( m_bScreenshotRequested )
	{
		m_bScreenshotRequested = false;
		m_bScreenshotForAutoSave = false;

		if ( TakeScreenshotSync( QString( GetPuzzleInfo().m_strScreenshotFileName.Get() ) ) )
		{
			if ( m_pfnScreenshot )
			{
				m_pfnScreenshot( GetPuzzleInfo().m_strScreenshotFileName.Get() );
			}
		}
	}
}

bool CPuzzleMaker::TakeScreenshotSync( const QString &strImageName )
{
	return ScreenCapture_JPEG( strImageName );
}

const PuzzleFilesInfo_t &CPuzzleMaker::GetPuzzleInfo( void ) const
{
	return m_pWindow->GetPuzzleInfo();
}

void CPuzzleMaker::SetPuzzleInfo( const PuzzleFilesInfo_t &publishInfo )
{
	m_pWindow->SetPuzzleTitle( QString( (const char *)publishInfo.m_strPuzzleTitle ) );
	m_pWindow->SetPuzzleDescription( QString( (const char *)publishInfo.m_strDescription ) );
	m_pWindow->SetMapFileName( QString( (const char *)publishInfo.m_strMapFileName ) );
	m_pWindow->SetScreenShotName( QString( (const char *)publishInfo.m_strScreenshotFileName ) );
	m_pWindow->SetPuzzleFileName( QString( (const char *)publishInfo.m_strPuzzleFileName ) );
	m_pWindow->SetSteamIDPath( QString( (const char *)publishInfo.m_strSteamIDPath ) );
	m_pWindow->SetTimeStampCreated( publishInfo.m_uTimeStamp_Created );
	m_pWindow->SetTimeStampModified( publishInfo.m_uTimeStamp_Modified );
	m_pWindow->SetPuzzleFileID( (unsigned int)publishInfo.m_uFileID );
	m_pWindow->SetPuzzleCoopState( publishInfo.m_bIsCoop );
}

void CPuzzleMaker::GetTagsForCurrentPuzzle( CUtlVector< const char * > &vecTags )
{
	EnumerateTagsForCurrentPuzzle( vecTags );
}

bool CPuzzleMaker::CanShowInGameMenu( void )
{
	return !m_bActive || !m_bShowing || !m_pWindow->m_pViewport->CancelCurrentAction();
}

void CPuzzleMaker::ClientCmd( const char *pCommand )
{
	engine->ClientCmd_Unrestricted( pCommand );
}

void CPuzzleMaker::GetTextSize( unsigned long hFont, const wchar_t *pText, int &nWide, int &nTall )
{
	g_pVGuiSurface->GetTextSize( hFont, pText, nWide, nTall );
}

void CPuzzleMaker::PrecacheSounds( void )
{
	if ( m_pFrame == NULL ) // portal2_src: also called from LevelInitPostEntity
		return;

	KeyValues *pEditorSoundsKeys = new KeyValues( "game_sounds_editor.txt" );
	// portal2_src: "GAME" instead of "MOD". In a mod the MOD path is only game\mod_portal2, which has no
	// scripts/game_sounds_editor.txt (it is in portal2), so no editor sound was precached and the editor
	// was silent until a test map precached them.
	bool bLoaded = pEditorSoundsKeys->LoadFromFile( g_pFullFileSystem, "scripts/game_sounds_editor.txt", "GAME" );
	if ( bLoaded )
	{
		for ( KeyValues *pKey = pEditorSoundsKeys; pKey != NULL; pKey = pKey->GetNextKey() )
		{
			m_pFrame->PrecacheSound( pKey->GetName() );
		}
	}
}

void CPuzzleMaker::PlaySound( const char *pszSoundName )
{
	m_pFrame->PlaySoundEffect( pszSoundName );
}

void CPuzzleMaker::RestartSounds( void )
{
	if ( m_bActive && m_bShowing && m_bIsInLevel )
	{
		m_pFrame->PlaySoundEffect( "P2Editor.OnEditorStartup" );
	}
}

void CPuzzleMaker::StopSounds( void )
{
	if ( m_pFrame )
	{
		m_pFrame->PlaySoundEffect( "P2Editor.OnEditorExit" );
	}
}

float CPuzzleMaker::GetCurrentCompileProgress( int *pnFailedErrorCode, CUtlString *pstrFailedProcess, PuzzleCompileSteps *peCompileStep )
{
	QString strTemp;
	float flProgress = m_pWindow->GetCurrentCompileProgress( pnFailedErrorCode, &strTemp, peCompileStep );
	if ( pstrFailedProcess )
	{
		*pstrFailedProcess = strTemp.Get();
	}
	return flProgress;
}

wchar_t *CPuzzleMaker::FindLocalizedString( const char *pToken )
{
	return g_pVGuiLocalize->Find( pToken );
}

unsigned int CPuzzleMaker::LoadOpenGLTexture( const QString &strTextureName )
{
	QString vmtName( strTextureName );
	vmtName.replace( QString( ".png" ), QString( "" ), Qt::CaseInsensitive );
	return (unsigned int)m_Textures.AddToTail( new CPuzzleTexture( vmtName, true ) );
}

unsigned int CPuzzleMaker::LoadOpenGLModel( const QString &strModelName )
{
	QString mdlName( strModelName );
	mdlName.replace( QString( ".3ds" ), QString( ".mdl" ), Qt::CaseInsensitive );
	return (unsigned int)m_Models.AddToTail( new CPuzzleModel( mdlName, true ) );
}

CPuzzleModel *CPuzzleMaker::GetOpenGLModel( unsigned int handle )
{
	if ( (int)handle < 0 || (int)handle >= m_Models.Count() )
	{
		return NULL;
	}
	return m_Models[handle];
}

IMaterial *CPuzzleMaker::GetOpenGLTexture( unsigned int handle )
{
	if ( (int)handle < 0 || (int)handle >= m_Textures.Count() )
	{
		return NULL;
	}
	return m_Textures[handle]->GetMaterial();
}

void CPuzzleMaker::GetAnimationInfo( unsigned int handle, int nSequence, float *pflCycleRate, bool *pbLooping )
{
	CPuzzleModel *pModel = GetOpenGLModel( handle );
	if ( pModel )
	{
		*pflCycleRate = pModel->GetSequenceCycleRate( nSequence );
		*pbLooping = pModel->IsSequenceLooping( nSequence );
	}
	else
	{
		*pflCycleRate = 1.0f;
		*pbLooping = false;
	}
}

unsigned int CPuzzleMaker::LoadCustomCursor( const char *pFilename )
{
	return (unsigned int)g_pVGuiSurface->CreateCursorFromFile( pFilename, NULL );
}

void CPuzzleMaker::SetMouseCursor( unsigned int handle )
{
	switch ( handle )
	{
	case Qt::ArrowCursor:
	case Qt::PointingHandCursor:
		m_pFrame->SetCursor( vgui::dc_arrow );
		break;

	case Qt::CrossCursor:
		m_pFrame->SetCursor( vgui::dc_crosshair );
		break;

	case Qt::WaitCursor:
		m_pFrame->SetCursor( vgui::dc_waitarrow );
		break;

	default:
		m_pFrame->SetCursor( (vgui::HCursor)handle );
		break;
	}
}

void CPuzzleMaker::Show( bool bShow )
{
	m_bShowing = bShow;
	if ( bShow )
	{
		if ( m_bIsInLevel )
		{
			ConVarRef puzzlemaker_play_sounds( "puzzlemaker_play_sounds" );
			if ( puzzlemaker_play_sounds.GetBool() )
			{
				m_pFrame->PlaySoundEffect( "P2Editor.OnEditorStartup" );
			}
		}
	}
	else
	{
		m_pFrame->PlaySoundEffect( "P2Editor.OnEditorExit" );
		m_bIsSaving = false;
	}
}

bool CPuzzleMaker::ShouldRenderWorld( void )
{
	return m_bSnapshotDirty || !IsVisible();
}

void CPuzzleMaker::UpdateSnapshot( ITexture *pTexture )
{
	if ( m_bSnapshotDirty )
	{
		CMatRenderContextPtr pRenderContext( materials );
		pRenderContext->CopyRenderTargetToTextureEx( pTexture, 0, NULL, NULL );
		m_bSnapshotDirty = false;
	}
}

bool CPuzzleMaker::IsVisible_Internal( void )
{
	return m_bIsInLevel && ( m_bShowing || m_flTransition > 0.0f );
}

bool CPuzzleMaker::IsVisible( void )
{
	return FrameUpdate( false );
}

bool CPuzzleMaker::FrameUpdate( bool bWarpTransition )
{
	if ( !m_bIsInLevel )
	{
		return false;
	}

	if ( m_LastUpdateFrame == gpGlobals->framecount )
	{
		return IsVisible_Internal();
	}
	m_LastUpdateFrame = gpGlobals->framecount;

	static float duration = 0.4f;
	static float minZoomScale = 0.5f;

	float fDelta = bWarpTransition ? 1.0f : ( gpGlobals->absoluteframetime / duration );
	float fLastTransition = m_flTransition;
	m_flTransition = clamp( m_flTransition + ( m_bShowing ? 1.0f : -1.0f ) * fDelta, 0.0f, 1.0f );

	float t = m_flTransition;
	m_flZoomScale = ( ( 3.0f - 2.0f * t ) * ( t * t ) ) * ( 1.0f - minZoomScale ) + minZoomScale;
	m_pWindow->m_pViewport->SetZoomScale( m_flZoomScale );
	m_flZoomScale /= minZoomScale;

	if ( m_flTransition > 0.0f && fLastTransition == 0.0f )
	{
		engine->ClientCmd_Unrestricted( "setpause nomsg" );
	}
	else if ( m_flTransition == 0.0f && fLastTransition > 0.0f )
	{
		engine->ClientCmd_Unrestricted( "unpause nomsg" );
	}

	if ( m_flTransition > 0.0f && fLastTransition == 0.0f )
	{
		EnableMatQueueMode( false );
	}
	else if ( m_flTransition == 0.0f && fLastTransition > 0.0f )
	{
		EnableMatQueueMode( true );
	}

	if ( m_flTransition == 1.0f && fLastTransition < 1.0f )
	{
		EnableInput( true );
	}
	else if ( m_flTransition < 1.0f && fLastTransition == 1.0f )
	{
		EnableInput( false );
	}

	if ( ( m_flTransition > 0.0f && fLastTransition == 0.0f ) ||
		 ( m_flTransition < 1.0f && fLastTransition == 1.0f ) )
	{
		m_bSnapshotDirty = true;
	}

	ConVarRef in_forceuser( "in_forceuser" );
	if ( m_flTransition > 0.0f && fLastTransition == 0.0f )
	{
		m_nCachedSSSlot = in_forceuser.GetInt();
		in_forceuser.SetValue( 0 );
	}
	else if ( m_flTransition < 1.0f && fLastTransition == 1.0f && GetActive() && IsInCoopSession() )
	{
		in_forceuser.SetValue( m_nCachedSSSlot );
	}

	if ( GetActive() )
	{
		if ( m_flTransition == 0.0f && fLastTransition > 0.0f )
		{
			if ( IsInCoopSession() )
			{
				IGameEvent *event = gameeventmanager->CreateEvent( "puzzlemaker_fully_hidden" );
				if ( event )
				{
					gameeventmanager->FireEventClientSide( event );
				}
			}
			m_bHasToggledViewMode = true;
			engine->ExecuteClientCmd( "cl_puzzlemaker_start_previewing" );
		}
		else if ( m_flTransition > 0.0f && fLastTransition == 0.0f )
		{
			if ( IsInCoopSession() )
			{
				IGameEvent *event = gameeventmanager->CreateEvent( "puzzlemaker_showing" );
				if ( event )
				{
					gameeventmanager->FireEventClientSide( event );
				}
			}
			if ( m_bHasToggledViewMode )
			{
				engine->ExecuteClientCmd( "cl_puzzlemaker_start_editing" );
			}
		}
	}

	UpdateQProcesses();
	UpdateSaveAsync();

	bool bVisible = IsVisible_Internal();
	if ( bVisible )
	{
		DoAutosave();
		ProcessQtEventQueue();

		CGLStateScope glStateScope;

		m_pWindow->UpdateMainTimer();

		if ( m_flTransition != 1.0f )
		{
			m_pFrame->SetCursor( vgui::dc_none );
		}

		int nScreenWidth, nScreenHeight;
		g_pVGuiSurface->GetScreenSize( nScreenWidth, nScreenHeight );
		m_pWindow->m_pViewport->resizeGL( nScreenWidth, nScreenHeight );
	}

	return bVisible;
}

bool CPuzzleMaker::UpdateQProcesses( void )
{
	if ( m_pWindow->m_pVBSPProcess && m_pWindow->m_pVBSPProcess->state() == QProcess::NotRunning )
	{
		m_pWindow->CompileMapVis( m_pWindow->m_pVBSPProcess->exitCode() );
	}
	if ( m_pWindow->m_pVVISProcess && m_pWindow->m_pVVISProcess->state() == QProcess::NotRunning )
	{
		m_pWindow->CompileMapLight( m_pWindow->m_pVVISProcess->exitCode() );
	}
	if ( m_pWindow->m_pVRADProcess && m_pWindow->m_pVRADProcess->state() == QProcess::NotRunning )
	{
		m_pWindow->CopyToGameMaps( m_pWindow->m_pVRADProcess->exitCode() );
	}
	if ( m_pWindow->m_pPublishProcess && m_pWindow->m_pPublishProcess->state() == QProcess::NotRunning )
	{
		m_pWindow->PublishToSteamFinished( m_pWindow->m_pPublishProcess->exitCode() );
	}

	return ( ( m_pWindow->m_pVBSPProcess && m_pWindow->m_pVBSPProcess->state() != QProcess::NotRunning ) ||
			 ( m_pWindow->m_pVVISProcess && m_pWindow->m_pVVISProcess->state() != QProcess::NotRunning ) ||
			 ( m_pWindow->m_pVRADProcess && m_pWindow->m_pVRADProcess->state() != QProcess::NotRunning ) ||
			 ( m_pWindow->m_pPublishProcess && m_pWindow->m_pPublishProcess->state() != QProcess::NotRunning ) );
}

void CPuzzleMaker::EnableInput( bool bEnable )
{
	m_bInputEnabled = bEnable;
	if ( bEnable )
	{
		m_EventQueue.PushItem( new QEvent( QEvent::Enter ) );
		m_pFrame->SetCursor( vgui::dc_arrow );
	}
	else
	{
		m_EventQueue.PushItem( new QEvent( QEvent::Leave ) );
	}
}

void CPuzzleMaker::EnableMatQueueMode( bool bEnable )
{
	static ConVarRef mat_queue_mode( "mat_queue_mode", false );
	if ( bEnable )
	{
		mat_queue_mode.SetValue( m_nOldMatQueueMode );
		m_nOldMatQueueMode = INT_MAX;
	}
	else
	{
		m_nOldMatQueueMode = mat_queue_mode.GetInt();
		mat_queue_mode.SetValue( 0 );
	}
}

int CPuzzleMaker::GetKeyboardModifiers( void )
{
	int nModifiers = Qt::NoModifier;
	if ( g_pVGuiInput->IsKeyDown( KEY_LSHIFT ) || g_pVGuiInput->IsKeyDown( KEY_RSHIFT ) )
	{
		nModifiers |= Qt::ShiftModifier;
	}
	if ( g_pVGuiInput->IsKeyDown( KEY_LCONTROL ) || g_pVGuiInput->IsKeyDown( KEY_RCONTROL ) )
	{
		nModifiers |= Qt::ControlModifier;
	}
	if ( g_pVGuiInput->IsKeyDown( KEY_LALT ) || g_pVGuiInput->IsKeyDown( KEY_RALT ) )
	{
		nModifiers |= Qt::AltModifier;
	}
	return nModifiers;
}

void CPuzzleMaker::QueueKeyEvent( int nType, ButtonCode_t code )
{
	Qt::Key nKey;
	switch ( code )
	{
	case KEY_0:
	case KEY_PAD_0:
		nKey = Qt::Key_0;
		break;
	case KEY_1:
	case KEY_PAD_1:
		nKey = Qt::Key_1;
		break;
	case KEY_2:
	case KEY_PAD_2:
		nKey = Qt::Key_2;
		break;
	case KEY_3:
	case KEY_PAD_3:
		nKey = Qt::Key_3;
		break;
	case KEY_4:
	case KEY_PAD_4:
		nKey = Qt::Key_4;
		break;
	case KEY_5:
	case KEY_PAD_5:
		nKey = Qt::Key_5;
		break;
	case KEY_6:
	case KEY_PAD_6:
		nKey = Qt::Key_6;
		break;
	case KEY_7:
	case KEY_PAD_7:
		nKey = Qt::Key_7;
		break;
	case KEY_8:
	case KEY_PAD_8:
		nKey = Qt::Key_8;
		break;
	case KEY_9:
	case KEY_PAD_9:
		nKey = Qt::Key_9;
		break;
	case KEY_A:
		nKey = Qt::Key_A;
		break;
	case KEY_B:
		nKey = Qt::Key_B;
		break;
	case KEY_C:
		nKey = Qt::Key_C;
		break;
	case KEY_D:
		nKey = Qt::Key_D;
		break;
	case KEY_E:
		nKey = Qt::Key_E;
		break;
	case KEY_F:
		nKey = Qt::Key_F;
		break;
	case KEY_G:
		nKey = Qt::Key_G;
		break;
	case KEY_H:
		nKey = Qt::Key_H;
		break;
	case KEY_I:
		nKey = Qt::Key_I;
		break;
	case KEY_J:
		nKey = Qt::Key_J;
		break;
	case KEY_K:
		nKey = Qt::Key_K;
		break;
	case KEY_L:
		nKey = Qt::Key_L;
		break;
	case KEY_M:
		nKey = Qt::Key_M;
		break;
	case KEY_N:
		nKey = Qt::Key_N;
		break;
	case KEY_O:
		nKey = Qt::Key_O;
		break;
	case KEY_P:
		nKey = Qt::Key_P;
		break;
	case KEY_Q:
		nKey = Qt::Key_Q;
		break;
	case KEY_R:
		nKey = Qt::Key_R;
		break;
	case KEY_S:
		nKey = Qt::Key_S;
		break;
	case KEY_T:
		nKey = Qt::Key_T;
		break;
	case KEY_U:
		nKey = Qt::Key_U;
		break;
	case KEY_V:
		nKey = Qt::Key_V;
		break;
	case KEY_W:
		nKey = Qt::Key_W;
		break;
	case KEY_X:
		nKey = Qt::Key_X;
		break;
	case KEY_Y:
		nKey = Qt::Key_Y;
		break;
	case KEY_Z:
		nKey = Qt::Key_Z;
		break;
	case KEY_PAD_DIVIDE:
	case KEY_SLASH:
		nKey = Qt::Key_Slash;
		break;
	case KEY_PAD_MULTIPLY:
		nKey = Qt::Key_Asterisk;
		break;
	case KEY_PAD_MINUS:
	case KEY_MINUS:
		nKey = Qt::Key_Minus;
		break;
	case KEY_PAD_PLUS:
		nKey = Qt::Key_Plus;
		break;
	case KEY_PAD_ENTER:
	case KEY_ENTER:
		nKey = Qt::Key_Enter;
		break;
	case KEY_LBRACKET:
		nKey = Qt::Key_BracketLeft;
		break;
	case KEY_RBRACKET:
		nKey = Qt::Key_BracketRight;
		break;
	case KEY_SEMICOLON:
		nKey = Qt::Key_Semicolon;
		break;
	case KEY_APOSTROPHE:
		nKey = Qt::Key_Apostrophe;
		break;
	case KEY_BACKSLASH:
		nKey = Qt::Key_Backslash;
		break;
	case KEY_EQUAL:
		nKey = Qt::Key_Equal;
		break;
	case KEY_SPACE:
		nKey = Qt::Key_Space;
		break;
	case KEY_BACKSPACE:
		nKey = Qt::Key_Backspace;
		break;
	case KEY_TAB:
		nKey = Qt::Key_Tab;
		break;
	case KEY_ESCAPE:
		nKey = Qt::Key_Escape;
		break;
	case KEY_INSERT:
		nKey = Qt::Key_Insert;
		break;
	case KEY_DELETE:
		nKey = Qt::Key_Delete;
		break;
	case KEY_HOME:
		nKey = Qt::Key_Home;
		break;
	case KEY_END:
		nKey = Qt::Key_End;
		break;
	case KEY_PAGEUP:
		nKey = Qt::Key_PageUp;
		break;
	case KEY_PAGEDOWN:
		nKey = Qt::Key_PageDown;
		break;
	case KEY_BREAK:
		nKey = Qt::Key_Pause;
		break;
	case KEY_LSHIFT:
	case KEY_RSHIFT:
		nKey = Qt::Key_Shift;
		break;
	case KEY_LALT:
	case KEY_RALT:
		nKey = Qt::Key_Alt;
		break;
	case KEY_LCONTROL:
	case KEY_RCONTROL:
		nKey = Qt::Key_Control;
		break;
	case KEY_APP:
		nKey = Qt::Key_Menu;
		break;
	case KEY_UP:
		nKey = Qt::Key_Up;
		break;
	case KEY_LEFT:
		nKey = Qt::Key_Left;
		break;
	case KEY_DOWN:
		nKey = Qt::Key_Down;
		break;
	case KEY_RIGHT:
		nKey = Qt::Key_Right;
		break;
	case KEY_F1:
		nKey = Qt::Key_F1;
		break;
	case KEY_F2:
		nKey = Qt::Key_F2;
		break;
	case KEY_F3:
		nKey = Qt::Key_F3;
		break;
	case KEY_F4:
		nKey = Qt::Key_F4;
		break;
	case KEY_F5:
		nKey = Qt::Key_F5;
		break;
	case KEY_F6:
		nKey = Qt::Key_F6;
		break;
	case KEY_F7:
		nKey = Qt::Key_F7;
		break;
	case KEY_F8:
		nKey = Qt::Key_F8;
		break;
	case KEY_F9:
		nKey = Qt::Key_F9;
		break;
	case KEY_F10:
		nKey = Qt::Key_F10;
		break;
	case KEY_F11:
		nKey = Qt::Key_F11;
		break;
	case KEY_F12:
		nKey = Qt::Key_F12;
		break;
	default:
		return;
	}

	Qt::KeyboardModifiers nModifiers = (Qt::KeyboardModifiers)GetKeyboardModifiers();
	KeyAction_t action = KeyBindings_GetKeyActionForKey( nKey, nModifiers );
	if ( nType == QEvent::KeyPress && action == KEYACTION_GAME_VIEW )
	{
		engine->ClientCmd_Unrestricted( m_bShowing ? "puzzlemaker_show 0" : "puzzlemaker_show 1" );
	}
	else if ( m_bInputEnabled )
	{
		QKeyEvent *event = new QKeyEvent( (QEvent::Type)nType, nKey, nModifiers );
		m_EventQueue.PushItem( event );
	}
}

void CPuzzleMaker::OnKeyCodeTyped( ButtonCode_t code )
{
	QueueKeyEvent( QEvent::KeyPress, code );
}

void CPuzzleMaker::OnKeyCodeReleased( ButtonCode_t code )
{
	QueueKeyEvent( QEvent::KeyRelease, code );
}

void CPuzzleMaker::QueueMouseEvent( int type, ButtonCode_t code )
{
	if ( type != QEvent::MouseMove )
	{
		int nCursorX, nCursorY;
		g_pVGuiInput->GetCursorPos( nCursorX, nCursorY );
		if ( nCursorX != m_nCursorX || nCursorY != m_nCursorY )
		{
			OnCursorMoved( nCursorX, nCursorY );
		}
	}

	Qt::MouseButtons button;
	switch ( code )
	{
	case BUTTON_CODE_NONE:
		button = Qt::NoButton;
		break;
	case MOUSE_LEFT:
		button = Qt::LeftButton;
		break;
	case MOUSE_RIGHT:
		button = Qt::RightButton;
		break;
	case MOUSE_MIDDLE:
		button = Qt::MidButton;
		break;
	default:
		return;
	}

	int buttons = Qt::NoButton;
	if ( g_pVGuiInput->IsMouseDown( MOUSE_LEFT ) )
	{
		buttons |= Qt::LeftButton;
	}
	if ( g_pVGuiInput->IsMouseDown( MOUSE_MIDDLE ) )
	{
		buttons |= Qt::MidButton;
	}
	if ( g_pVGuiInput->IsMouseDown( MOUSE_RIGHT ) )
	{
		buttons |= Qt::RightButton;
	}

	Qt::KeyboardModifiers nModifiers = (Qt::KeyboardModifiers)GetKeyboardModifiers();
	QMouseEvent *event = new QMouseEvent( (QEvent::Type)type, QPoint( m_nCursorX, m_nCursorY ), button, (Qt::MouseButtons)buttons, nModifiers );
	m_EventQueue.PushItem( event );
}

void CPuzzleMaker::OnMousePressed( ButtonCode_t code )
{
	if ( m_bInputEnabled )
	{
		QueueMouseEvent( QEvent::MouseButtonPress, code );
	}
}

void CPuzzleMaker::OnMouseReleased( ButtonCode_t code )
{
	if ( m_bInputEnabled )
	{
		QueueMouseEvent( QEvent::MouseButtonRelease, code );
		if ( code == MOUSE_RIGHT )
		{
			Qt::KeyboardModifiers nModifiers = (Qt::KeyboardModifiers)GetKeyboardModifiers();
			QContextMenuEvent *event = new QContextMenuEvent( nModifiers );
			m_EventQueue.PushItem( event );
		}
	}
}

void CPuzzleMaker::OnMouseDoublePressed( ButtonCode_t code )
{
	if ( m_bInputEnabled )
	{
		QueueMouseEvent( QEvent::MouseButtonDblClick, code );
	}
}

void CPuzzleMaker::OnCursorMoved( int x, int y )
{
	if ( m_bInputEnabled && ( x != m_nCursorX || y != m_nCursorY ) )
	{
		m_nCursorX = x;
		m_nCursorY = y;
		QueueMouseEvent( QEvent::MouseMove, BUTTON_CODE_NONE );
	}
}

void CPuzzleMaker::OnMouseWheeled( int delta )
{
	if ( m_bInputEnabled )
	{
		Qt::KeyboardModifiers nModifiers = (Qt::KeyboardModifiers)GetKeyboardModifiers();
		QWheelEvent *event = new QWheelEvent( QPoint( m_nCursorX, m_nCursorY ), 120 * delta, nModifiers );
		m_EventQueue.PushItem( event );
	}
}

void QEvent::Process( void )
{
	CGLStateScope glStateScope;

	switch ( m_nType )
	{
	case MouseButtonPress:
		g_PuzzleMaker.GetMainWindow()->GetViewport()->mousePressEvent( static_cast< QMouseEvent * >( this ) );
		break;
	case MouseButtonRelease:
		g_PuzzleMaker.GetMainWindow()->GetViewport()->mouseReleaseEvent( static_cast< QMouseEvent * >( this ) );
		break;
	case MouseButtonDblClick:
		g_PuzzleMaker.GetMainWindow()->GetViewport()->mouseDoubleClickEvent( static_cast< QMouseEvent * >( this ) );
		break;
	case MouseMove:
		g_PuzzleMaker.GetMainWindow()->GetViewport()->mouseMoveEvent( static_cast< QMouseEvent * >( this ) );
		break;
	case KeyPress:
		g_PuzzleMaker.GetMainWindow()->GetViewport()->keyPressEvent( static_cast< QKeyEvent * >( this ) );
		break;
	case KeyRelease:
		g_PuzzleMaker.GetMainWindow()->GetViewport()->keyReleaseEvent( static_cast< QKeyEvent * >( this ) );
		break;
	case Enter:
		g_PuzzleMaker.GetMainWindow()->GetViewport()->enterEvent( this );
		break;
	case Leave:
		g_PuzzleMaker.GetMainWindow()->GetViewport()->leaveEvent( this );
		break;
	case Close:
		g_PuzzleMaker.GetMainWindow()->closeEvent( this );
		break;
	case Wheel:
		g_PuzzleMaker.GetMainWindow()->GetViewport()->wheelEvent( static_cast< QWheelEvent * >( this ) );
		break;
	case ContextMenu:
		g_PuzzleMaker.GetMainWindow()->GetViewport()->contextMenuEvent( static_cast< QContextMenuEvent * >( this ) );
		break;
	default:
		break;
	}
}

void CPuzzleMaker::ProcessQtEventQueue( void )
{
	CUtlVector< IQEvent * > deferredEvents;
	IQEvent *pEvent = NULL;
	while ( m_EventQueue.PopItem( &pEvent ) )
	{
		if ( pEvent->IsReady() )
		{
			pEvent->Process();
			delete pEvent;
		}
		else
		{
			deferredEvents.AddToTail( pEvent );
		}
	}

	for ( int i = 0; i < deferredEvents.Count(); ++i )
	{
		m_EventQueue.PushItem( deferredEvents[i] );
	}
}

void CPuzzleMaker::DoAutosave( void )
{
	static double flLastAutosaveTime = 0.0;
	if ( Plat_FloatTime() > ( flLastAutosaveTime + (double)m_pWindow->m_iSecsAutoSaveFrequency ) )
	{
		if ( m_pWindow->AutoSaveTimerUpdate() )
		{
			flLastAutosaveTime = Plat_FloatTime();
		}
	}
}

void CPuzzleMaker::RenderPuzzleMaker( FlashlightState_t *pFlashlightState, CTextureReference *pShadowDepthTexture, CTextureReference *pShadowColorTexture, VMatrix *pWorldToShadow )
{
	static ConVarRef puzzlemaker_drawselectionmeshes( "puzzlemaker_drawselectionmeshes" );
	m_pWindow->m_pViewport->SetShouldDrawSelectionMeshes( puzzlemaker_drawselectionmeshes.GetBool() );

	static ConVarRef puzzlemaker_zoom_to_mouse( "puzzlemaker_zoom_to_mouse" );
	m_pWindow->m_pViewport->SetZoomToMouseMode( puzzlemaker_zoom_to_mouse.GetInt() );

	UpdateDepthShadowMap( pFlashlightState, pShadowDepthTexture, pShadowColorTexture, pWorldToShadow );

	{
		CGLStateScope glStateScope;
		m_pGLState->m_bShadowsEnabled = ( pFlashlightState != NULL );
		m_pWindow->m_pViewport->DrawBackground();
		m_pWindow->m_pViewport->Draw3DScene( RENDERPASS_NORMAL );
	}

	RenderFlashlightPass( pFlashlightState, pShadowDepthTexture, pWorldToShadow );
}

void CPuzzleMaker::UpdateDepthShadowMap( FlashlightState_t *pFlashlightState, CTextureReference *pDepthTexture, CTextureReference *pColorTexture, VMatrix *pWorldToShadow )
{
	CGLStateScope glStateScope;

	if ( pFlashlightState )
	{
		int nShadowMapRes = qRound( pFlashlightState->m_flShadowMapResolution );
		m_pGLState->m_pRenderContext->PushRenderTargetAndViewport( *pColorTexture, *pDepthTexture, 0, 0, nShadowMapRes, nShadowMapRes );
		m_pGLState->m_pRenderContext->ClearBuffers( false, true, false );
		m_pGLState->m_pRenderContext->SetShadowDepthBiasFactors( pFlashlightState->m_flShadowSlopeScaleDepthBias, pFlashlightState->m_flShadowDepthBias );
		m_pGLState->m_pRenderContext->DepthRange( 0.0f, 1.0f );

		modelrender->ForcedMaterialOverride( NULL, OVERRIDE_DEPTH_WRITE );
		m_pGLState->m_pOverrideMaterial = m_pDepthWrite;

		m_pWindow->m_pViewport->EnableShadowMap( true, nShadowMapRes );
		m_pWindow->m_pViewport->Draw3DScene( RENDERPASS_SHADOWMAP );

		m_pGLState->m_pOverrideMaterial = CMaterialReference();
		modelrender->ForcedMaterialOverride( NULL, OVERRIDE_NORMAL );

		m_pGLState->m_pRenderContext->PopRenderTargetAndViewport();
	}
	else
	{
		m_pWindow->m_pViewport->EnableShadowMap( false, 0 );
	}
}

bool CPuzzleMaker::GetDepthShadowState( FlashlightState_t &flashlightState )
{
	CGLStateScope glStateScope;

	QVector3D vOrigin, vForward, vRight, vUp;
	QColor flashlightColour;
	QMatrix4x4 viewMatrix;
	float flShadowFOV;

	bool bResult = m_pWindow->m_pViewport->GetShadowMapParams(
		viewMatrix, vOrigin, vRight, vUp, vForward,
		flShadowFOV, flashlightState.m_NearZ, flashlightState.m_FarZ, flashlightColour );

	BasisToQuaternion( vForward, vRight, vUp, flashlightState.m_quatOrientation );

	flashlightState.m_vecLightOrigin = vOrigin;
	flashlightState.m_fHorizontalFOVDegrees = flShadowFOV;
	flashlightState.m_fVerticalFOVDegrees = flShadowFOV;

	flashlightState.m_bEnableShadows = true;
	flashlightState.m_bShadowHighRes = true;
	flashlightState.m_bOrtho = false;

	flashlightState.m_flShadowSlopeScaleDepthBias = ShadowTweaks::flDepthSlopeBias;
	flashlightState.m_flShadowDepthBias = ShadowTweaks::flDepthBias;
	flashlightState.m_flShadowFilterSize = 3.0f;
	flashlightState.m_nShadowQuality = 1;

	flashlightState.m_fConstantAtten = 0.0f;
	flashlightState.m_fLinearAtten = flashlightState.m_FarZ * 10.0f;
	flashlightState.m_fQuadraticAtten = 0.0f;
	flashlightState.m_FarZAtten = flashlightState.m_FarZ;

	flashlightState.m_Color[0] = flashlightColour.redF();
	flashlightState.m_Color[1] = flashlightColour.greenF();
	flashlightState.m_Color[2] = flashlightColour.blueF();
	flashlightState.m_Color[3] = 0.0f;

	flashlightState.m_pSpotlightTexture = (ITexture *)( ShadowTweaks::bCookie ? m_ShadowCookieTexture : m_NoShadowCookieTexture );
	flashlightState.m_nSpotlightTextureFrame = 0;

	static ConVarRef r_flashlightbrightness( "r_flashlightbrightness" );
	flashlightState.m_fBrightnessScale = ( 0.25f / r_flashlightbrightness.GetFloat() ) * ShadowTweaks::flFlashlight;

	return bResult;
}

void CPuzzleMaker::RenderFlashlightPass( FlashlightState_t *pFlashlightState, CTextureReference *pDepthTexture, VMatrix *pWorldToShadow )
{
	if ( !pFlashlightState )
	{
		return;
	}

	CGLStateScope glStateScope;

	m_pGLState->m_pRenderContext->SetFlashlightMode( true );
	m_pGLState->m_pRenderContext->SetFlashlightStateEx( *pFlashlightState, *pWorldToShadow, *pDepthTexture );

	g_pStudioRender->ClearAllShadows();
	g_pStudioRender->AddShadow( NULL, NULL, pFlashlightState, pWorldToShadow, *pDepthTexture );

	m_pGLState->m_bFlashlightPass = true;
	m_pGLState->m_bShadowsEnabled = true;

	m_pWindow->m_pViewport->Draw3DScene( RENDERPASS_FLASHLIGHT );

	m_pGLState->m_bFlashlightPass = false;
	m_pGLState->m_pRenderContext->SetFlashlightMode( false );
	g_pStudioRender->ClearAllShadows();
}

void CPuzzleMaker::RenderPuzzleMakerGlow( void )
{
	CGLStateScope glStateScope;

	UpdateScreenshotAsync();

	m_pGLState->m_bGlowPass = true;
	m_pWindow->m_pViewport->Draw3DScene( RENDERPASS_HIGHLIGHT );
	m_pGLState->m_bGlowPass = false;
}

void CPuzzleMaker::RenderPuzzleMakerUI( int xOrigin, int yOrigin )
{
	{
		CGLStateScope glStateScope;
		m_pWindow->m_pViewport->DrawForeground();
	}

	if ( g_pUIManager )
	{
		const QVector< TextRenderData_t > &textData = g_pUIManager->GetTextData();
		for ( int i = 0; i < textData.size(); ++i )
		{
			const QFont &font = g_pUIManager->GetFont( textData[i].font );
			g_pVGuiSurface->DrawSetTextFont( font.GetHandle() );
			g_pVGuiSurface->DrawSetTextColor( textData[i].color.red(), textData[i].color.green(), textData[i].color.blue(), textData[i].color.alpha() );
			g_pVGuiSurface->DrawSetTextPos( xOrigin + textData[i].x, yOrigin + textData[i].y );
			g_pVGuiSurface->DrawUnicodeString( textData[i].pwcsText, FONT_DRAW_DEFAULT );
		}
	}

	if ( m_flTransition < 1.0f )
	{
		int nScreenWidth, nScreenHeight;
		g_pVGuiSurface->GetScreenSize( nScreenWidth, nScreenHeight );

		float fadeAlpha = 1.0f - m_flTransition;
		m_pSnapshot->AlphaModulate( fadeAlpha );
		m_pSnapshot->ColorModulate( fadeAlpha, fadeAlpha, fadeAlpha );

		float dx = ( m_flZoomScale - 1.0f ) * (float)nScreenWidth;
		float dy = ( (float)nScreenHeight / (float)nScreenWidth ) * dx;
		float x1 = -dx;
		float y1 = -dy;
		float x2 = (float)( nScreenWidth - 1 ) + dx;
		float y2 = (float)( nScreenHeight - 1 ) + dy;

		CMatRenderContextPtr pRenderContext( materials );
		pRenderContext->DrawScreenSpaceRectangle(
			m_pSnapshot,
			0, 0, nScreenWidth, nScreenHeight,
			x1, y1, x2, y2,
			nScreenWidth, nScreenHeight,
			NULL, 1, 1 );
	}

	static bool spew = false;
	if ( spew )
	{
		Msg( "[PORTAL2 PUZZLEMAKER] last frame used %d OGL batches, %d depth clears, %d colour clears, %.1fms in %d picking calls\n",
			m_pGLState->m_nBatches,
			m_pGLState->m_nDepthClears,
			m_pGLState->m_nColourClears,
			m_pGLState->m_fPickTimeMS,
			m_pGLState->m_nPickCalls );
	}

	m_pGLState->m_nBatches = 0;
	m_pGLState->m_nDepthClears = 0;
	m_pGLState->m_nColourClears = 0;
	m_pGLState->m_fPickTimeMS = 0.0f;
	m_pGLState->m_nPickCalls = 0;
}

//-----------------------------------------------------------------------------
// Source-backed OpenGL compatibility shim
//-----------------------------------------------------------------------------
void glBegin_RenderState( void )
{
	if ( !g_PuzzleMaker.m_pGLState->m_bGlowPass )
	{
		g_PuzzleMaker.m_pGLState->m_pRenderContext->OverrideDepthEnable( true, g_PuzzleMaker.m_pGLState->m_bDepthWrite, g_PuzzleMaker.m_pGLState->m_bDepthTest );
		if ( g_PuzzleMaker.m_pGLState->m_bFogEnable )
		{
			g_PuzzleMaker.m_pGLState->m_pRenderContext->FogColor3ub(
				g_PuzzleMaker.m_pGLState->m_FogColour.r(),
				g_PuzzleMaker.m_pGLState->m_FogColour.g(),
				g_PuzzleMaker.m_pGLState->m_FogColour.b() );
			g_PuzzleMaker.m_pGLState->m_pRenderContext->FogStart( g_PuzzleMaker.m_pGLState->m_fFogStart );
			g_PuzzleMaker.m_pGLState->m_pRenderContext->FogEnd( g_PuzzleMaker.m_pGLState->m_fFogEnd );
			g_PuzzleMaker.m_pGLState->m_pRenderContext->FogMode( MATERIAL_FOG_LINEAR );
		}
	}
}

void glEnd_RenderState( void )
{
	if ( !g_PuzzleMaker.m_pGLState->m_bGlowPass )
	{
		g_PuzzleMaker.m_pGLState->m_pRenderContext->OverrideDepthEnable( false, true, true );
		if ( g_PuzzleMaker.m_pGLState->m_bFogEnable )
		{
			g_PuzzleMaker.m_pGLState->m_pRenderContext->FogMode( MATERIAL_FOG_NONE );
		}
	}
}

void glBegin( int prim, int num )
{
	if ( g_PuzzleMaker.m_pGLState->m_pMesh )
	{
		return;
	}

	MaterialPrimitiveType_t type;
	int vertsPerPrim;
	switch ( prim )
	{
	case GL_QUADS:
		type = MATERIAL_QUADS;
		vertsPerPrim = 4;
		break;
	case GL_LINES:
		type = MATERIAL_LINES;
		vertsPerPrim = 2;
		break;
	case GL_TRIANGLES:
		type = MATERIAL_TRIANGLES;
		vertsPerPrim = 3;
		break;
	default:
		return;
	}

	g_PuzzleMaker.m_pGLState->m_nPrimType = type;
	g_PuzzleMaker.m_pGLState->m_nVerts = num * vertsPerPrim;
	++g_PuzzleMaker.m_pGLState->m_nBatches;

	g_PuzzleMaker.m_pGLState->m_pRenderContext->Bind( g_PuzzleMaker.GetOpenGLTexture( 0 ), NULL );
	g_PuzzleMaker.m_pGLState->m_pMesh = g_PuzzleMaker.m_pGLState->m_pRenderContext->GetDynamicMesh();
	g_PuzzleMaker.m_pGLState->m_pMeshBuilder = new CMeshBuilder();
	g_PuzzleMaker.m_pGLState->m_pMeshBuilder->Begin( g_PuzzleMaker.m_pGLState->m_pMesh, type, num );
}

void glEnd( void )
{
	if ( g_PuzzleMaker.m_pGLState->m_pMesh )
	{
		g_PuzzleMaker.m_pGLState->m_pMeshBuilder->End();

		if ( g_PuzzleMaker.m_pGLState->m_bTextureEnable && (int)g_PuzzleMaker.m_pGLState->m_nPrimType != GL_LINES )
		{
			g_PuzzleMaker.m_pGLState->m_pRenderContext->Bind( g_PuzzleMaker.GetOpenGLTexture( g_PuzzleMaker.m_pGLState->m_nCurTextureHandle ), NULL );
		}

		glBegin_RenderState();
		g_PuzzleMaker.m_pGLState->m_pMesh->Draw();
		g_PuzzleMaker.m_pGLState->m_pRenderContext->MatrixMode( g_PuzzleMaker.m_pGLState->m_nMatrixMode );
		glEnd_RenderState();

		delete g_PuzzleMaker.m_pGLState->m_pMeshBuilder;
		g_PuzzleMaker.m_pGLState->m_pMeshBuilder = NULL;
		g_PuzzleMaker.m_pGLState->m_pMesh = NULL;
	}
}

void qglColor( const QColor &col )
{
	g_PuzzleMaker.m_pGLState->m_Color = col;
}

void glColor3ub( unsigned char r, unsigned char g, unsigned char b )
{
	g_PuzzleMaker.m_pGLState->m_Color.SetColor( r, g, b, 255 );
}

void glColor4ub( unsigned char r, unsigned char g, unsigned char b, unsigned char a )
{
	g_PuzzleMaker.m_pGLState->m_Color.SetColor( r, g, b, a );
}

void glTexCoord2f( const float u, const float v )
{
	g_PuzzleMaker.m_pGLState->m_TexCoord.x = u;
	g_PuzzleMaker.m_pGLState->m_TexCoord.y = 1.0f - v;
}

void glVertex3f( const float x, const float y, const float z )
{
	if ( g_PuzzleMaker.m_pGLState->m_pMesh )
	{
		if ( --g_PuzzleMaker.m_pGLState->m_nVerts >= 0 )
		{
			CMeshBuilder &mb = *g_PuzzleMaker.m_pGLState->m_pMeshBuilder;
			mb.TexCoord2f( 0, g_PuzzleMaker.m_pGLState->m_TexCoord.x, g_PuzzleMaker.m_pGLState->m_TexCoord.y );
			mb.Color4ub(
				g_PuzzleMaker.m_pGLState->m_Color.r(),
				g_PuzzleMaker.m_pGLState->m_Color.g(),
				g_PuzzleMaker.m_pGLState->m_Color.b(),
				g_PuzzleMaker.m_pGLState->m_Color.a() );
			mb.Position3f( x, y, z );
			mb.AdvanceVertex();
		}
	}
}

void glMatrixMode( MaterialMatrixMode_t mode )
{
	g_PuzzleMaker.m_pGLState->m_nMatrixMode = mode;
	g_PuzzleMaker.m_pGLState->m_pRenderContext->MatrixMode( mode );
}

void glPushMatrix( void )
{
	g_PuzzleMaker.m_pGLState->m_pRenderContext->PushMatrix();
	++g_PuzzleMaker.m_pGLState->m_nMatrixStackDepth;
}

void glPopMatrix( void )
{
	if ( g_PuzzleMaker.m_pGLState->m_nMatrixStackDepth > 0 )
	{
		g_PuzzleMaker.m_pGLState->m_pRenderContext->PopMatrix();
		--g_PuzzleMaker.m_pGLState->m_nMatrixStackDepth;
	}
}

void glLoadMatrixd( const float *m )
{
	VMatrix matrix;
	memcpy( matrix.Base(), m, sizeof( matrix ) );
	g_PuzzleMaker.m_pGLState->m_pRenderContext->LoadMatrix( matrix );
}

void glLoadIdentity( void )
{
	g_PuzzleMaker.m_pGLState->m_pRenderContext->LoadIdentity();
}

void glTranslatef( float x, float y, float z )
{
	g_PuzzleMaker.m_pGLState->m_pRenderContext->Translate( x, y, z );
}

void glRotatef( float ang, float x, float y, float z )
{
	g_PuzzleMaker.m_pGLState->m_pRenderContext->Rotate( ang, x, y, z );
}

void gluPerspective( double fovY, double aspect, double nearZ, double farZ )
{
	double fovX = CalcFovXFromFovY( (float)fovY, (float)aspect );
	g_PuzzleMaker.m_pGLState->m_pRenderContext->PerspectiveX( fovX, aspect, nearZ, farZ );
}

void glOrtho( double left, double right, double bottom, double top, double nearZ, double farZ )
{
	double dxFar = farZ - nearZ;
	g_PuzzleMaker.m_pGLState->m_pRenderContext->Ortho( left, bottom, right, top, 0.0, dxFar );
	g_PuzzleMaker.m_pGLState->m_pRenderContext->Translate( 0.5f, 0.5f, 0.0f );
}

void glBindTexture( int type, int handle )
{
	if ( type == GL_TEXTURE_2D )
	{
		g_PuzzleMaker.m_pGLState->m_nCurTextureHandle = (unsigned int)handle;
	}
}

void glEnable( int id )
{
	if ( id == GL_TEXTURE_2D )
	{
		g_PuzzleMaker.m_pGLState->m_bTextureEnable = true;
	}
	else if ( id == GL_FOG )
	{
		g_PuzzleMaker.m_pGLState->m_bFogEnable = true;
	}
}

void glDisable( int id )
{
	if ( id == GL_TEXTURE_2D )
	{
		g_PuzzleMaker.m_pGLState->m_bTextureEnable = false;
	}
	else if ( id == GL_FOG )
	{
		g_PuzzleMaker.m_pGLState->m_bFogEnable = false;
	}
}

void glDepthMask( bool enableDepthWrite )
{
	g_PuzzleMaker.m_pGLState->m_bDepthWrite = enableDepthWrite;
}

void glDepthFunc( int id )
{
	if ( id == GL_LESS )
	{
		g_PuzzleMaker.m_pGLState->m_bDepthTest = true;
	}
	else if ( id == GL_ALWAYS )
	{
		g_PuzzleMaker.m_pGLState->m_bDepthTest = false;
	}
}

void qglClearColor( const QColor &c )
{
	g_PuzzleMaker.m_pGLState->m_ClearColour = c;
}

void glClear( unsigned int nFlags )
{
	if ( !g_PuzzleMaker.m_pGLState->m_bSelectionMode )
	{
		bool bClearColour = ( nFlags & GL_COLOR_BUFFER_BIT ) != 0;
		bool bClearDepth = ( nFlags & GL_DEPTH_BUFFER_BIT ) != 0;
		if ( bClearColour || bClearDepth )
		{
			g_PuzzleMaker.m_pGLState->m_pRenderContext->ClearColor3ub(
				g_PuzzleMaker.m_pGLState->m_ClearColour.r(),
				g_PuzzleMaker.m_pGLState->m_ClearColour.g(),
				g_PuzzleMaker.m_pGLState->m_ClearColour.b() );
			g_PuzzleMaker.m_pGLState->m_pRenderContext->ClearBuffers( bClearColour, bClearDepth, false );
			g_PuzzleMaker.m_pGLState->m_nColourClears += bClearColour ? 1 : 0;
			g_PuzzleMaker.m_pGLState->m_nDepthClears += bClearDepth ? 1 : 0;
		}
	}
}

void glFogi( unsigned int id, unsigned int val )
{
}

void glFogf( unsigned int id, float fVal )
{
	if ( id == GL_FOG_END )
	{
		g_PuzzleMaker.m_pGLState->m_fFogEnd = fVal;
	}
	else if ( id == GL_FOG_START )
	{
		g_PuzzleMaker.m_pGLState->m_fFogStart = fVal;
	}
}

void glFogfv( unsigned int id, float *pVal )
{
	g_PuzzleMaker.m_pGLState->m_FogColour.SetColor(
		(int)( pVal[0] * 255.0f ),
		(int)( pVal[1] * 255.0f ),
		(int)( pVal[2] * 255.0f ),
		255 );
}

void glHint( unsigned int id, unsigned int val )
{
}

void glCallList( int list, int nSequence, float flCycle, bool bWireframe )
{
	glBegin_RenderState();
	CPuzzleModel *pModel = g_PuzzleMaker.GetOpenGLModel( list );
	if ( pModel )
	{
		pModel->Render( bWireframe, nSequence, flCycle );
	}
	glEnd_RenderState();
}

void glInitNames( void )
{
	g_PuzzleMaker.m_pGLState->m_nSelectionDepth = 0;
}

void glLoadName( unsigned int id )
{
	if ( g_PuzzleMaker.m_pGLState->m_bSelectionMode )
	{
		g_PuzzleMaker.m_pGLState->m_pRenderContext->LoadSelectionName( (int)id );
	}
}

void glPushName( unsigned int id )
{
	if ( g_PuzzleMaker.m_pGLState->m_bSelectionMode )
	{
		g_PuzzleMaker.m_pGLState->m_pRenderContext->PushSelectionName( (int)id );
		++g_PuzzleMaker.m_pGLState->m_nSelectionDepth;
	}
}

void glPopName( void )
{
	if ( g_PuzzleMaker.m_pGLState->m_bSelectionMode )
	{
		g_PuzzleMaker.m_pGLState->m_pRenderContext->PopSelectionName();
		--g_PuzzleMaker.m_pGLState->m_nSelectionDepth;
	}
}

void glSelectBuffer( int nBufferSize, unsigned int *pBuffer )
{
	g_PuzzleMaker.m_pGLState->m_nSelectionBufferSize = nBufferSize;
	g_PuzzleMaker.m_pGLState->m_pSelectionBuffer = pBuffer;
}

int glRenderMode( unsigned int nMode )
{
	if ( nMode == GL_RENDER )
	{
		g_PuzzleMaker.m_pGLState->m_nSelectionDepth = 0;
		g_PuzzleMaker.m_pGLState->m_bSelectionMode = false;
		int nNumHits = g_PuzzleMaker.m_pGLState->m_pRenderContext->SelectionMode( false );
		g_PuzzleMaker.m_pGLState->m_pSelectionBuffer = NULL;
		g_PuzzleMaker.m_pGLState->m_nSelectionBufferSize = 0;
		g_PuzzleMaker.m_pGLState->m_PickTimer.End();
		g_PuzzleMaker.m_pGLState->m_fPickTimeMS += g_PuzzleMaker.m_pGLState->m_PickTimer.GetDuration().GetMillisecondsF();
		return nNumHits;
	}
	else if ( nMode == GL_SELECT )
	{
		g_PuzzleMaker.m_pGLState->m_bSelectionMode = true;
		g_PuzzleMaker.m_pGLState->m_nSelectionDepth = 0;
		g_PuzzleMaker.m_pGLState->m_pRenderContext->SelectionBuffer(
			g_PuzzleMaker.m_pGLState->m_pSelectionBuffer,
			g_PuzzleMaker.m_pGLState->m_nSelectionBufferSize );
		g_PuzzleMaker.m_pGLState->m_pRenderContext->SelectionMode( true );
		g_PuzzleMaker.m_pGLState->m_pRenderContext->ClearSelectionNames();
		g_PuzzleMaker.m_pGLState->m_PickTimer.Start();
		++g_PuzzleMaker.m_pGLState->m_nPickCalls;
	}
	return 0;
}

void glGetIntegerv( unsigned int id, int *pValues )
{
	if ( id == GL_VIEWPORT )
	{
		pValues[0] = 0;
		pValues[1] = 0;
		pValues[2] = g_PuzzleMaker.m_pGLState->m_nViewportWidth;
		pValues[3] = g_PuzzleMaker.m_pGLState->m_nViewportHeight;
	}
}

void gluPickMatrix( double x, double y, double w, double h, int * const viewport )
{
	g_PuzzleMaker.m_pGLState->m_pRenderContext->PickMatrix( (int)x, (int)y, (int)w, (int)h );
}
