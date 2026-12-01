//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 3D OpenGL/MaterialSystem editor viewport and camera
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "viewport.h"
#include "viewcolors.h"
#include "actionfactory.h"
#include "actions.h"
#include "antline_texture_manager.h"
#include "datamodel.h"
#include "editoritembase.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "editoruibordercontrols.h"
#include "editoruicallbacks.h"
#include "editoruimainmenu.h"
#include "editoruimanager.h"
#include "itemcatapult.h"
#include "keybindings.h"
#include "mainwindow.h"
#include "render_batch.h"
#include "render_utils.h"
#include "utils.h"

//-----------------------------------------------------------------------------
// Global paths, state, and picking configuration
//-----------------------------------------------------------------------------
QString basepath( "../" );
QString modelpath = basepath + "portal2_dlc2/models/puzzlemaker/";
QString texturepath = basepath + "portal2_dlc2/materials/puzzlemaker/";
QString datapath = basepath + "portal2_dlc2/scripts/";

ViewportOperationState_t g_nOpState = OPRT_READY;
ViewportOperationState_t g_nOpState_BeforeView = OPRT_READY;
bool g_bDisableAllAsserts = false;

static bool drawAxes = false;

PickingInfo_t s_PickingInfo[RENDER_NAME_COUNT] =
{
	{ RENDER_NAME_NONE,					false,	false,	"RENDER_NAME_NONE" },
	{ RENDER_NAME_BACKGROUND,			false,	false,	"RENDER_NAME_BACKGROUND" },
	{ RENDER_NAME_SURFACE,				false,	true,	"RENDER_NAME_SURFACE" },
	{ RENDER_NAME_HANDLE_EXTRUDE,		false,	false,	"RENDER_NAME_HANDLE_EXTRUDE" },
	{ RENDER_NAME_NO_MOVE_MODEL,		false,	true,	"RENDER_NAME_NO_MOVE_MODEL" },
	{ RENDER_NAME_HANDLE_CARAT_MINS,	true,	true,	"RENDER_NAME_HANDLE_CARAT_MINS" },
	{ RENDER_NAME_HANDLE_CARAT_MAXS,	true,	true,	"RENDER_NAME_HANDLE_CARAT_MAXS" },
	{ RENDER_NAME_ITEM_HANDLE,			true,	false,	"RENDER_NAME_ITEM_HANDLE" },
	{ RENDER_NAME_HANDLE_DIR,			true,	false,	"RENDER_NAME_HANDLE_DIR" },
	{ RENDER_NAME_MODEL,				false,	true,	"RENDER_NAME_MODEL" },
	{ RENDER_NAME_DEADZONE,				true,	false,	"RENDER_NAME_DEADZONE" },
	{ RENDER_NAME_CENTER,				true,	false,	"RENDER_NAME_CENTER" },
	{ RENDER_NAME_GHOST_MODEL,			true,	true,	"RENDER_NAME_GHOST_MODEL" },
	{ RENDER_NAME_ITEM_SURFACE,			true,	true,	"RENDER_NAME_ITEM_SURFACE" },
	{ RENDER_NAME_UI,					true,	false,	"RENDER_NAME_UI" },
};

static unsigned int s_RenderPassGeomTypes[RENDERPASS_NUMPASSES] =
{
	GEOMETRY_OPAQUE | GEOMETRY_TRANSLUCENT | GEOMETRY_GHOST | GEOMETRY_DECORATOR,	// RENDERPASS_NORMAL
	GEOMETRY_OPAQUE | GEOMETRY_HIGHLIGHT,											// RENDERPASS_HIGHLIGHT
	GEOMETRY_OPAQUE | GEOMETRY_SELECTION,											// RENDERPASS_SELECTION
	GEOMETRY_OPAQUE | GEOMETRY_SHADOWCASTER,										// RENDERPASS_SHADOWMAP
	GEOMETRY_OPAQUE,																// RENDERPASS_FLASHLIGHT
};

//-----------------------------------------------------------------------------
// Purpose: Global viewport accessor
//-----------------------------------------------------------------------------
CQP2EditorViewport *GetViewport( void )
{
	return GetMainWindow()->GetViewport();
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CQP2EditorViewport::CQP2EditorViewport( QWidget *parent )
	: QGLWidget( parent )
	, m_bIsAutoSaving( false )
{
	ResetTestChamber();

	m_hDraggedModel = NullModelHandle;
	m_nCurrentDragItemIndex = -1;
	m_nCurrentRenderPass = RENDERPASS_NONE;

	m_glfOrbitAzimuth = 22.5f;
	m_glfOrbitInclination = 24.0f;
	m_glfZoomFactor = 39.0f;
	m_glfZoomFactorMin = 12.0f;
	m_glfZoomFactorMax = 140.0f;

	m_lastMovePoint = QPoint( width() / 2, height() / 2 );
	m_lastHoverPoint = QPoint( width() / 2, height() / 2 );

	m_flDraggedRotation = 0.0f;
	m_fCursorBlink = 0.0f;
	m_iCurrentRenderPassAllowedGeometryTypes = 0;
	m_iEnabledGeometryTypes = 0;
	m_glfZoomScale = 1.0f;
	m_pCurrentCamera = NULL;
	m_ShadowCamera.width = 0;
	m_ShadowCamera.height = 0;

	ZeroKineticMotion();

	m_glfTouchSpin = 0.0f;
	m_pTimerTouch = new QTimer( this );
	m_pTimerTouch->setInterval( 16.0f );
	m_pDragElapsedTimer = new QElapsedTimer();

	m_viSelectedFaces.resize( 0 );

	InitializeCursors();

	m_iFogMode = 1;
	m_pGamePieceConnectStart = NULL;
	m_nViewState = VIEW_READY;
	m_nInputState = INPT_HOVER;
	m_bDropShadowsEnabled = true;
	m_bProfileLinesEnabled = true;
	m_bFogItems = false;
	m_bDraw2DDebugEnabled = false;
	m_bVerticalCueEnabled = true;
	m_bAmbientShadingFloorEnabled = true;
	m_bAmbientShadingWallsEnabled = true;
	m_nZoomToMouseMode = 1;
	m_bDiagonalNudgingEnabled = true;
	m_bNudgeScreenspaceEnabled = true;
	m_nOutlineWipeSpeed = 0;
	m_bFull3DOutline = true;
	m_nProfileLineWidth = 3;
	m_nProfileLineAlpha = 195;
	m_bDrawCaratSolidHint = true;
	m_bDrawSelectionMeshes = false;
	m_bDrawItemsDebugInfo = false;
	m_nCurrentExtrude = 0;
	m_nCurrentDraggingDirection = INVALID_ORIENTATION;
	m_ivDraggingDirection = IntVector3D( 0, 0, 0 );
	m_iItemTypeBeingPlaced = -1;
	m_nItemSubTypeBeingPlaced = -1;
	m_flItemsBlockingExtrusionTimer = 0.0f;
	m_pPickedItem = NULL;
	m_nForceBackfaceSurfaceRendering = 0;
	m_flSurfaceOffset = 0.0f;
	m_bSelectionVisible = false;
	m_nCurWidth = 0;
	m_nCurHeight = 0;
	m_nPrevWidth = 0;
	m_nPrevHeight = 0;
	m_bUIHasFocus = false;
	m_bIsUIShown = true;
	m_bShouldShowContextMenu = true;
	m_bShowBackgroundContextMenu = true;
	m_bPossibleClickBackground = false;
	m_bDoubleClickedLMB = false;
	m_bMoveRevisedToCopy = false;
	m_bShift = false;
	m_bCtrl = false;
	m_bAlt = false;
	m_bMeta = false;
	m_bItemStamped = false;
	m_bItemDuplication = false;
	m_bShouldUpdateCachedVoxelData = true;

	for ( int i = 0; i < RENDER_NAME_COUNT; ++i )
	{
		for ( int j = 0; j < RENDER_NAME_COUNT; ++j )
		{
			if ( s_PickingInfo[j].m_RenderName == i )
			{
				m_pickingInfo.push_back( s_PickingInfo[j] );
				break;
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CQP2EditorViewport::~CQP2EditorViewport( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Randomly pick a tile variation index (0, 1, or 2)
//-----------------------------------------------------------------------------
unsigned int CQP2EditorViewport::RandMaterial( bool bPortalable )
{
	float a = (float)rand() / (float)RAND_MAX;
	if ( a > 0.9f )
	{
		return 2;
	}
	else if ( a > 0.6f )
	{
		return 1;
	}
	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: Randomly choose whether a voxel surface uses the lighter/darker variant
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::RandDK( void )
{
	float a = (float)rand() / (float)RAND_MAX;
	return ( a < 0.9f );
}

//-----------------------------------------------------------------------------
// Purpose: Reset test chamber voxels, carat, and default camera state
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ResetTestChamber( void )
{
	g_TestChamber.NewChamber();

	for ( int x = 0; x < MAX_VOXEL_DIM - 1; ++x )
	{
		for ( int y = 0; y < MAX_VOXEL_DIM - 1; ++y )
		{
			for ( int z = 0; z < MAX_VOXEL_DIM - 1; ++z )
			{
				VoxelData_t &voxel = g_TestChamber.GetVoxel( x, y, z );
				for ( int k = 0; k < 3; ++k )
				{
					voxel.m_nMaterial[k] = (char)RandMaterial( false );
					voxel.m_bDK[k] = RandDK();
				}
			}
		}
	}

	ClearCarat();

	m_glfOrbitAzimuth = 22.5f;
	m_glfOrbitInclination = 24.0f;
	m_glfZoomFactor = 39.0f;
	ZeroKineticMotion();
	ResetMainCameraPivot();
	g_nOpState = OPRT_READY;
}

//-----------------------------------------------------------------------------
// Purpose: Load and cache an OpenGL/Source model by name
//-----------------------------------------------------------------------------
unsigned int CQP2EditorViewport::LoadOpenGLModel( const QString &strModelName )
{
	if ( mapModels.contains( strModelName ) )
	{
		return mapModels[strModelName];
	}

	unsigned int list = g_PuzzleMaker.LoadOpenGLModel( strModelName );
	mapModels.insert( strModelName, list );
	return list;
}

//-----------------------------------------------------------------------------
// Purpose: Load render and selection models into a ModelHandle_t
//-----------------------------------------------------------------------------
ModelHandle_t CQP2EditorViewport::LoadOpenGLModel( const QString &strModelName, const QString &strTextureName )
{
	ModelHandle_t hModel = NullModelHandle;
	hModel.nRenderModel = LoadOpenGLModel( strModelName );
	hModel.nSelectModel = LoadOpenGLModel( QString( "selection_" ) + strModelName );
	return hModel;
}

//-----------------------------------------------------------------------------
// Purpose: Load and cache an OpenGL/Source texture by name
//-----------------------------------------------------------------------------
unsigned int CQP2EditorViewport::LoadOpenGLTexture( const QString &strTextureName )
{
	if ( mapTextures.contains( strTextureName ) )
	{
		return mapTextures[strTextureName];
	}

	unsigned int iTexture = g_PuzzleMaker.LoadOpenGLTexture( strTextureName );
	mapTextures.insert( strTextureName, iTexture );
	return iTexture;
}

//-----------------------------------------------------------------------------
// Purpose: Initialize OpenGL state, grid textures, item models, handles, UI, and fog
//-----------------------------------------------------------------------------
void CQP2EditorViewport::initializeGL( void )
{
	qglClearColor( QColor( 128, 32, 32, 255 ) );
	glEnable( GL_DEPTH_TEST );
	glEnable( GL_CULL_FACE );

	m_iGratingTexture = LoadOpenGLTexture( "grate_surface.png" );

	m_iPortalableTextures.append( LoadOpenGLTexture( "grid0.png" ) );
	m_iPortalableTextures.append( LoadOpenGLTexture( "grid1.png" ) );
	m_iPortalableTextures.append( LoadOpenGLTexture( "grid2.png" ) );
	m_iPortalableTextures.append( LoadOpenGLTexture( "grid3.png" ) );

	m_iUnportalableTextures.append( LoadOpenGLTexture( "grid0b.png" ) );
	m_iUnportalableTextures.append( LoadOpenGLTexture( "grid1b.png" ) );
	m_iUnportalableTextures.append( LoadOpenGLTexture( "grid2b.png" ) );
	m_i4x4NonPortalableTextureIndex = LoadOpenGLTexture( "grid3b.png" );
	m_iUnportalableTextures.append( m_i4x4NonPortalableTextureIndex );

	m_iApertureLogo = LoadOpenGLTexture( "aperturelogo.png" );

	unsigned int uiItemDataCount = g_ItemManager.GetItemDataCount();
	for ( unsigned int uiItemDataIndex = 0; uiItemDataIndex < uiItemDataCount; ++uiItemDataIndex )
	{
		const CEditorItemFactory::ItemData &data = g_ItemManager.GetItemDataFromIndex( uiItemDataIndex );
		for ( int i = 0; i < data.m_SubTypes.size(); ++i )
		{
			for ( int j = 0; j < data.m_SubTypes[i].m_Models.size(); ++j )
			{
				const CEditorItemFactory::Model &model = data.m_SubTypes[i].m_Models[j];
				ModelHandle_t hModel = LoadOpenGLModel( model.m_strModelName, model.m_strTextureName );
				g_ItemManager.SetRenderInfoForItemData( uiItemDataIndex, i, j, hModel );
			}
		}
	}

	g_ItemManager.PrecacheSounds();
	g_ItemManager.LoadRenderableModels();
	GetAntLineTextureManager()->LoadAntLineTextures();

	m_hDispListHandle_Grip_Sphere = LoadOpenGLModel( "handle_grip_sphere.3ds", "buttonweight.png" );
	m_hDispListHandle_Grip_Diamond = LoadOpenGLModel( "handle_grip_diamond.3ds", "buttonweight.png" );
	m_hDispListHandle_Grip_Square = LoadOpenGLModel( "handle_grip_square.3ds", "buttonweight.png" );
	m_hDispListHandle_Grip_Arrow = LoadOpenGLModel( "handle_grip_arrow.3ds", "buttonweight.png" );
	m_hDispListHandle_pos_4way = LoadOpenGLModel( "handle_pos_4way.3ds", "buttonweight.png" );
	m_hDispListHandleRotation = LoadOpenGLModel( "rotation.3ds", "buttonweight.png" );
	m_hDispListHandleRotation45 = LoadOpenGLModel( "rotation45.3ds", "buttonweight.png" );
	m_hDispListHandleRotationgrip = LoadOpenGLModel( "rotationgrip.3ds", "buttonweight.png" );
	m_hDispListHandleRotation5way = LoadOpenGLModel( "handle5way.3ds", "buttonweight.png" );
	m_hDispListHandleRotation6way = LoadOpenGLModel( "handle6way.3ds", "buttonweight.png" );
	m_hDispListHandleRotation6waygrip = LoadOpenGLModel( "handle6waygrip.3ds", "buttonweight.png" );
	m_hDispListHandleSelectionResize = LoadOpenGLModel( "handle_grip_resize.3ds", "buttonweight.png" );

	m_nCurHeight = height();
	m_nPrevHeight = height();
	m_nCurWidth = width();
	m_nPrevWidth = width();

	g_pUIManager = &m_UI;
	m_UI.Initialize( m_nCurWidth, m_nCurHeight );

	float fogColor[4] = { 0.1f, 0.1f, 0.1f, 1.0f };
	glFogi( GL_FOG_MODE, GL_LINEAR );
	glFogfv( GL_FOG_COLOR, fogColor );
	glFogf( GL_FOG_DENSITY, 1.0f );
	glHint( GL_FOG_HINT, GL_NICEST );
	glFogf( GL_FOG_START, 50.0f );
	glFogf( GL_FOG_END, 200.0f );
}

//-----------------------------------------------------------------------------
// Purpose: Handle viewport resize
//-----------------------------------------------------------------------------
void CQP2EditorViewport::resizeGL( int iWidthNew, int iHeightNew )
{
	if ( iHeightNew < 1 )
	{
		iHeightNew = 1;
	}
	resize( iWidthNew, iHeightNew );
}

//-----------------------------------------------------------------------------
// Purpose: Unused Qt paintGL entry point (rendering driven by CPuzzleMaker)
//-----------------------------------------------------------------------------
void CQP2EditorViewport::paintGL( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Configure distance fog for world voxels or items
//-----------------------------------------------------------------------------
void CQP2EditorViewport::EnableFog( bool bDrawItems )
{
	if ( m_iFogMode != 0 && ( !bDrawItems || m_bFogItems ) )
	{
		QColor baseFogColour( 229, 233, 230, 255 );
		QColor fogColour = baseFogColour.lighter( bDrawItems ? 80 : 23 );
		float fog[4] =
		{
			fogColour.redF(),
			fogColour.greenF(),
			fogColour.blueF(),
			1.0f
		};

		if ( m_iFogMode == 1 )
		{
			glFogi( GL_FOG_MODE, GL_LINEAR );
			glFogfv( GL_FOG_COLOR, fog );
			glFogf( GL_FOG_START, ( m_glfZoomScale * m_glfZoomFactor ) - 3.0f );
			glFogf( GL_FOG_END, ( m_glfZoomScale * m_glfZoomFactor ) + 30.0f );
		}
		else if ( m_iFogMode == 2 )
		{
			glFogi( GL_FOG_MODE, GL_EXP );
			glFogf( GL_FOG_DENSITY, 0.15f );
			glFogf( GL_FOG_START, ( m_glfZoomScale * m_glfZoomFactor ) - 5.0f );
			glFogf( GL_FOG_END, ( m_glfZoomScale * m_glfZoomFactor ) + 320.0f );
		}
		else if ( m_iFogMode == 3 )
		{
			glFogi( GL_FOG_MODE, GL_EXP2 );
			glFogf( GL_FOG_START, ( m_glfZoomScale * m_glfZoomFactor ) - 500.0f );
			glFogf( GL_FOG_END, ( m_glfZoomScale * m_glfZoomFactor ) + 320.0f );
		}
		else
		{
			return;
		}

		glEnable( GL_FOG );
	}
	else
	{
		glDisable( GL_FOG );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Clear buffers and draw radial vignette backdrop
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawBackground( void )
{
	qglClearColor( QColor( 205, 208, 206, 255 ) );
	glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
	Draw2DBackdropRadial();
}

//-----------------------------------------------------------------------------
// Purpose: Begin a rendering pass and set up camera matrices
//-----------------------------------------------------------------------------
void CQP2EditorViewport::StartRenderPass( RenderPass_t nRenderPass )
{
	m_nCurrentRenderPass = nRenderPass;
	m_iCurrentRenderPassAllowedGeometryTypes = s_RenderPassGeomTypes[nRenderPass];

	switch ( nRenderPass )
	{
	case RENDERPASS_NORMAL:
		EnableGeometry( GEOMETRY_DECORATOR );
		break;
	case RENDERPASS_HIGHLIGHT:
		EnableGeometry( GEOMETRY_HIGHLIGHT );
		break;
	case RENDERPASS_SELECTION:
		EnableGeometry( GEOMETRY_SELECTION );
		break;
	case RENDERPASS_SHADOWMAP:
		EnableGeometry( GEOMETRY_SHADOWCASTER );
		break;
	default:
		break;
	}

	glMatrixMode( GL_MODELVIEW );
	glPushMatrix();
	glLoadIdentity();
	glMatrixMode( GL_VIEW );
	glPushMatrix();
	glLoadIdentity();
	glMatrixMode( GL_PROJECTION );
	glPushMatrix();

	if ( m_nCurrentRenderPass == RENDERPASS_SHADOWMAP )
	{
		m_pCurrentCamera = &m_ShadowCamera;
		ApplyShadowCameraMatrix();
	}
	else
	{
		m_pCurrentCamera = &m_MainCamera;
		ApplyMainCameraMatrix();
	}

	glMatrixMode( GL_VIEW );
}

//-----------------------------------------------------------------------------
// Purpose: Restore matrices and clear render pass geometry flags
//-----------------------------------------------------------------------------
void CQP2EditorViewport::EndRenderPass( void )
{
	glMatrixMode( GL_PROJECTION );
	glPopMatrix();
	glMatrixMode( GL_VIEW );
	glPopMatrix();
	glMatrixMode( GL_MODELVIEW );
	glPopMatrix();

	m_pCurrentCamera = NULL;

	switch ( m_nCurrentRenderPass )
	{
	case RENDERPASS_NORMAL:
		DisableGeometry( GEOMETRY_DECORATOR );
		break;
	case RENDERPASS_HIGHLIGHT:
		DisableGeometry( GEOMETRY_HIGHLIGHT );
		break;
	case RENDERPASS_SELECTION:
		DisableGeometry( GEOMETRY_SELECTION );
		break;
	case RENDERPASS_SHADOWMAP:
		DisableGeometry( GEOMETRY_SHADOWCASTER );
		break;
	default:
		break;
	}

	m_nCurrentRenderPass = RENDERPASS_NONE;
	m_iCurrentRenderPassAllowedGeometryTypes = 0;
}

//-----------------------------------------------------------------------------
// Purpose: Enable geometry flags permitted by the current render pass
//-----------------------------------------------------------------------------
void CQP2EditorViewport::EnableGeometry( GeometryTypeFlag_t iGeomTypes )
{
	m_iEnabledGeometryTypes |= ( iGeomTypes & m_iCurrentRenderPassAllowedGeometryTypes );
}

//-----------------------------------------------------------------------------
// Purpose: Disable geometry flags
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DisableGeometry( GeometryTypeFlag_t iGeomTypes )
{
	m_iEnabledGeometryTypes &= ~iGeomTypes;
}

//-----------------------------------------------------------------------------
// Purpose: Render the 3D test chamber, items, handles, carat, and decorators
//-----------------------------------------------------------------------------
void CQP2EditorViewport::Draw3DScene( RenderPass_t nRenderPass )
{
	if ( m_bShouldUpdateCachedVoxelData )
	{
		g_TestChamber.UpdateVoxelCachedData();
		m_bShouldUpdateCachedVoxelData = false;
	}

	RenderPass_t pass = nRenderPass;
	if ( m_bSelectionVisible && nRenderPass == RENDERPASS_NORMAL )
	{
		pass = RENDERPASS_SELECTION;
	}

	StartRenderPass( pass );

	if ( m_bDropShadowsEnabled )
	{
		DrawDropShadowsSoft();
	}

	// Opaque voxels and decorators
	EnableFog( false );
	EnableGeometry( GEOMETRY_OPAQUE );
	DrawOpaqueVoxels();
	g_TestChamber.RenderGooSurfaces();
	DrawVoxelDecorators();
	DisableGeometry( GEOMETRY_OPAQUE );
	glDisable( GL_FOG );

	// Sort items back-to-front for rendering
	g_ItemManager.GetBackToFrontSortedItems( m_SortedItems );

	// Opaque items
	EnableFog( true );
	EnableGeometry( GEOMETRY_OPAQUE );
	for ( int i = 0; i < m_SortedItems.size(); ++i )
	{
		m_SortedItems[i]->Render();
	}

	if ( IsGeometryEnabled( GEOMETRY_SELECTION ) )
	{
		DrawHandles( g_ItemManager.GetSelectedItem() );
		DrawSelectionResizeHandles( false );
	}
	DisableGeometry( GEOMETRY_OPAQUE );

	// Translucent pass: carat, handles, and translucent item geometry
	glEnable( GL_BLEND );
	EnableGeometry( GEOMETRY_TRANSLUCENT );
	glDepthMask( false );

	if ( ShouldDrawCarat() )
	{
		if ( IsGeometryEnabled( GEOMETRY_SELECTION ) )
		{
			DrawCaratSelectionMesh();
		}
		else if ( g_TestChamber.m_carat.IsSurfaceSelection() )
		{
			DrawCaratSurface();
		}
		else if ( g_nOpState != VWPT_ROTATING )
		{
			DrawCaratVolume();
		}
	}

	DrawHandles( g_ItemManager.GetSelectedItem() );
	DrawSelectionResizeHandles( false );
	glDepthMask( true );

	for ( int i = 0; i < m_SortedItems.size(); ++i )
	{
		m_SortedItems[i]->Render();
	}
	DisableGeometry( GEOMETRY_TRANSLUCENT );

	// Ghost pass (always passes depth test)
	glDepthFunc( GL_ALWAYS );
	glDepthMask( false );
	EnableGeometry( GEOMETRY_GHOST );
	for ( int i = 0; i < m_SortedItems.size(); ++i )
	{
		m_SortedItems[i]->Render();
	}
	DrawHandles( g_ItemManager.GetSelectedItem() );
	DrawSelectionResizeHandles( true );
	DisableGeometry( GEOMETRY_GHOST );
	glDepthMask( true );
	glDepthFunc( GL_LESS );
	glDisable( GL_FOG );

	// Connections / antlines
	for ( int gp = 0; gp < g_ItemManager.ConnectionCount(); ++gp )
	{
		CEditorItemConnection *pConnection = g_ItemManager.GetConnectionAtIndex( gp );
		if ( pConnection && !pConnection->IsMarkedAsDeleted() )
		{
			pConnection->Render();
		}
	}

	// Optional debug world axes
	if ( IsGeometryEnabled( GEOMETRY_DECORATOR ) && drawAxes )
	{
		const IntVector3D &ivSize = g_TestChamber.GetChamberSize();
		QVector3D vCenter( ivSize.x() * 0.5f, ivSize.y() * 0.5f, ivSize.z() * 0.5f );
		DrawAxes( vCenter, IntVector3D( 1, 0, 0 ), IntVector3D( 0, 1, 0 ), IntVector3D( 0, 0, 1 ) );
	}

	// Optional item / antline debug overlays
	if ( m_bDrawItemsDebugInfo )
	{
		for ( int i = 0; i < m_SortedItems.size(); ++i )
		{
			m_SortedItems[i]->RenderDebugInfo();
		}
		g_TestChamber.RenderAntLineMap();
	}

	DrawExtrusionHint();
	DrawExtrusionCollisionHint();

	// Item status icons
	for ( int i = 0; i < m_SortedItems.size(); ++i )
	{
		m_SortedItems[i]->RenderIcons();
	}

	// Screen-space dragged palette item preview
	if ( !IsGeometryEnabled( GEOMETRY_SELECTION ) )
	{
		EnableGeometry( GEOMETRY_OPAQUE );
		DrawDisplayListModelScreenSpace( m_hDraggedModel.nRenderModel, m_hDraggedModel.nTexture, m_lastMovePoint );
		DisableGeometry( GEOMETRY_OPAQUE );
	}

	glDisable( GL_BLEND );
	EndRenderPass();
}

//-----------------------------------------------------------------------------
// Purpose: Render 2D foreground UI and reset per-frame drag delta
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawForeground( void )
{
	if ( m_bIsUIShown )
	{
		DrawUI();
	}

	ZeroDragSpeed();
}

//-----------------------------------------------------------------------------
// Purpose: Draw beveled outer chamber wall cut-away border around a visible voxel face
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawOutline( const IntVector3D &ivPos, Orientation_t side, const float frontDistance, CBatchGeometryQuad &outlineBatch )
{
	if ( IsGeometryEnabled( GEOMETRY_SELECTION ) ||
		 IsGeometryEnabled( GEOMETRY_SHADOWCASTER ) ||
		 g_TestChamber.IsSolid( ivPos ) )
	{
		return;
	}

	IntVector3D ivecX, ivecY;
	GetXYonPlane( side, ivecX, ivecY );

	IntVector3D ivTests[4];
	ivTests[0] = -ivecX;
	ivTests[1] = -ivecY;
	ivTests[2] = ivecX;
	ivTests[3] = ivecY;

	IntVector3D ivQuadStart = GetQuadStartPosition( ivecX, ivecY, ivPos, side );
	QVector3D vFronts[4];
	InitQuad(
		ivecX,
		ivecY,
		(float)ivQuadStart.x(),
		(float)ivQuadStart.y() + 1.0f,
		(float)ivQuadStart.x() + 1.0f,
		(float)ivQuadStart.y(),
		(float)ivQuadStart.z(),
		vFronts );

	const QColor innerColor( 129, 131, 128, 255 );
	const QColor outerColor( 64, 66, 65, 255 );
	const QColor outerColorBatch[5] = { outerColor, outerColor, outerColor, outerColor, outerColor };

	QVector3D vShade( 1.0f, 2.0f, 3.0f );
	vShade.normalize();

	const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[side];
	QVector3D vSurfaceNormal = ivSurfaceNormal.ToQVector3D();

	const float flOuterThickness = 0.15f;
	const float flInnerThickness = flOuterThickness * 0.8f;

	for ( int i = 0; i < 4; ++i )
	{
		int j = ( i + 1 ) % 4;
		if ( g_TestChamber.IsSolid( ivPos + ivTests[i] ) &&
			 g_TestChamber.IsSolid( ivPos + ivTests[i] - ivSurfaceNormal ) )
		{
			IntVector3D ivLeft = IntVector3D::crossProduct( ivTests[i], ivSurfaceNormal );
			IntVector3D ivRight = -ivLeft;

			QVector3D vOut = ivTests[i].ToQVector3D();
			QVector3D vLeft = ivLeft.ToQVector3D();
			QVector3D vRight = ivRight.ToQVector3D();

			QVector3D vInnerI = vFronts[i] + ( vOut + vLeft - vSurfaceNormal ) * flInnerThickness;
			QVector3D vInnerJ = vFronts[j] + ( vOut + vRight - vSurfaceNormal ) * flInnerThickness;
			QVector3D vOuterI = vFronts[i] + ( vOut + vLeft - vSurfaceNormal ) * flOuterThickness;
			QVector3D vOuterJ = vFronts[j] + ( vOut + vRight - vSurfaceNormal ) * flOuterThickness;

			if ( !g_TestChamber.IsSolid( ivPos + ivTests[i] - ivSurfaceNormal ) )
			{
				vInnerI -= vOut * ( 2.0f * flInnerThickness );
				vInnerJ -= vOut * ( 2.0f * flInnerThickness );
				vOuterI -= vOut * ( 2.0f * flOuterThickness );
				vOuterJ -= vOut * ( 2.0f * flOuterThickness );
			}

			bool bLeftSolid = g_TestChamber.IsSolid( ivPos + ivLeft - ivSurfaceNormal );
			bool bOutLeftSolid = g_TestChamber.IsSolid( ivPos + ivTests[i] - ivSurfaceNormal + ivLeft );
			if ( !bLeftSolid || !bOutLeftSolid )
			{
				vInnerI -= vLeft * ( 2.0f * flInnerThickness );
				vOuterI -= vLeft * ( 2.0f * flOuterThickness );
			}

			bool bRightSolid = g_TestChamber.IsSolid( ivPos + ivRight - ivSurfaceNormal );
			bool bOutRightSolid = g_TestChamber.IsSolid( ivPos + ivTests[i] - ivSurfaceNormal + ivRight );
			bool bFrontRightSolid = g_TestChamber.IsSolid( ivPos + ivRight );
			if ( !bRightSolid || !bOutRightSolid || !bFrontRightSolid )
			{
				vInnerJ -= vRight * ( 2.0f * flInnerThickness );
				vOuterJ -= vRight * ( 2.0f * flOuterThickness );
			}

			QVector3D vNormal = QVector3D::crossProduct( vInnerJ - vInnerI, vFronts[i] - vInnerI );

			vInnerI = vOuterI - ( vOuterI - vInnerI ) * frontDistance;
			vInnerJ = vOuterJ - ( vOuterJ - vInnerJ ) * frontDistance;
			QVector3D vFrontI = vInnerI - ( vInnerI - vFronts[i] ) * frontDistance;
			QVector3D vFrontJ = vInnerJ - ( vInnerJ - vFronts[j] ) * frontDistance;

			float flDot = QVector3D::dotProduct( vNormal, vShade );
			QColor lighterInnerColor = innerColor.lighter( (int)( 100.0f - ( ( ( 1.0f - flDot ) * 0.5f ) * 35.0f ) ) );

			QVector3D innerQuad[4] = { vFrontI, vInnerI, vInnerJ, vFrontJ };
			QColor innerColorBatch[5] =
			{
				lighterInnerColor,
				lighterInnerColor,
				lighterInnerColor,
				lighterInnerColor,
				lighterInnerColor
			};
			outlineBatch->Add( innerQuad, innerColorBatch, NULL, 0 );

			QVector3D outerQuad[4] = { vInnerI, vOuterI, vOuterJ, vInnerJ };
			outlineBatch->Add( outerQuad, outerColorBatch, NULL, 0 );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Check whether obscured back-facing wireframe outlines should be drawn
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::ShouldDrawObscured( void )
{
	return ( g_nOpState == VWPT_EXTRUDING ) ||
		   ( g_nOpState == VWPT_PRESS_ORBIT ) ||
		   ( m_nForceBackfaceSurfaceRendering != 0 ) ||
		   m_bAlt;
}

//-----------------------------------------------------------------------------
// Purpose: Draw dotted backface corner wireframe edges for voxels or embedded items
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawBackfaceOutline( const IntVector3D &ivPos, Orientation_t side, const CEditorItemBase *pItem, QColor color )
{
	if ( !pItem && ( !m_bFull3DOutline || g_TestChamber.IsSolid( ivPos ) || !ShouldDrawObscured() ) )
	{
		return;
	}

	QVector3D vSurfaceNormal = g_vSurfaceNormals[side];
	QVector3D vVoxelCenter = GetVoxelCenter( ivPos );

	IntVector3D ivecX, ivecY;
	GetXYonPlane( side, ivecX, ivecY );

	IntVector3D ivTests[4];
	ivTests[0] = -ivecX;
	ivTests[1] = -ivecY;
	ivTests[2] = ivecX;
	ivTests[3] = ivecY;

	for ( int i = 0; i < 4; ++i )
	{
		const IntVector3D &ivDirI = ivTests[i];
		const IntVector3D &ivDirJ = ivTests[( i + 1 ) % 4];
		IntVector3D ivCorner = ivDirI + ivDirJ;

		QVector3D vDirI = ivDirI.ToQVector3D();
		QVector3D vDirJ = ivDirJ.ToQVector3D();
		QVector3D vCorner = ivCorner.ToQVector3D();

		if ( pItem )
		{
			if ( g_TestChamber.ItemEmbedsAtVoxel( ivPos + ivCorner, pItem ) )
			{
				continue;
			}

			bool bSideI = g_TestChamber.ItemEmbedsAtVoxel( ivPos + ivDirI, pItem );
			bool bSideJ = g_TestChamber.ItemEmbedsAtVoxel( ivPos + ivDirJ, pItem );
			if ( bSideJ != bSideI )
			{
				continue;
			}
		}
		else
		{
			if ( !g_TestChamber.IsSolid( ivPos + ivCorner ) )
			{
				continue;
			}

			bool bSideI = g_TestChamber.IsSolid( ivPos + ivDirI );
			bool bSideJ = g_TestChamber.IsSolid( ivPos + ivDirJ );
			if ( bSideJ != bSideI )
			{
				continue;
			}

			QVector3D vFaceI = vVoxelCenter + vDirI * 0.5f;
			if ( QVector3D::dotProduct( vFaceI - m_MainCamera.vPos, -vDirI ) <= 0.0f )
			{
				continue;
			}

			QVector3D vFaceJ = vVoxelCenter + vDirJ * 0.5f;
			if ( QVector3D::dotProduct( vFaceJ - m_MainCamera.vPos, -vDirJ ) <= 0.0f )
			{
				continue;
			}
		}

		QVector3D vStart = vVoxelCenter + ( vCorner + vSurfaceNormal ) * 0.5f;
		QVector3D vEnd = vVoxelCenter + ( vCorner - vSurfaceNormal ) * 0.5f;
		DrawDottedLine_NumSegments( vStart, vEnd, color, 2, 16 );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Draw dark silhouette profile lines on convex edges of visible faces
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawFrontFaceProfile( const IntVector3D &ivPos, Orientation_t side )
{
	if ( m_nProfileLineWidth < 1 )
	{
		return;
	}

	const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[side];

	IntVector3D ivecX, ivecY;
	GetXYonPlane( side, ivecX, ivecY );

	IntVector3D ivTests[4];
	ivTests[0] = ivecX;
	ivTests[1] = ivecY;
	ivTests[2] = -ivecX;
	ivTests[3] = -ivecY;

	IntVector3D iVert( ivPos );
	switch ( side )
	{
	case ORIENTATION_Y_POS:
		iVert += IntVector3D( 1, 0, 0 );
		break;
	case ORIENTATION_X_NEG:
		iVert += IntVector3D( 0, 1, 0 );
		iVert += IntVector3D( 1, 0, 0 );
		break;
	case ORIENTATION_Y_NEG:
		iVert += IntVector3D( 0, 1, 0 );
		break;
	case ORIENTATION_Z_NEG:
		iVert += IntVector3D( 0, 1, 1 );
		break;
	default:
		break;
	}

	for ( int i = 0; i < 4; ++i )
	{
		IntVector3D ivtest = ivPos + ivTests[i] - ivSurfaceNormal;
		iVert += ivTests[i];

		if ( !g_TestChamber.IsSolid( ivtest ) )
		{
			Orientation_t neighborSide = NormalSurface( ivTests[i] );
			if ( !IsSurfaceVisible( ivtest, neighborSide ) )
			{
				glBeginLines( 1, m_nProfileLineWidth );
				QColor profileColor( 0, 0, 0, 195 );
				IntVector3D iNext = iVert + ivTests[( i + 1 ) % 4];
				DrawLine( iVert.ToQVector3D(), iNext.ToQVector3D(), profileColor );
				glEnd();
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Compute final voxel face tint from selection, placement, vertical cue, and shadows
//-----------------------------------------------------------------------------
QColor CQP2EditorViewport::SetSurfaceColor( const IntVector3D &ivPos, Orientation_t orient, const QColor &colLight, const QColor &standardColor, bool bPortalable )
{
	CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
	if ( ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK ) &&
		 pSelectedItem &&
		 pSelectedItem->ShouldHighlightValidPlacementSurface( ivPos, g_ivSurfaceNormals[orient] ) )
	{
		return QColor( 240, 255, 240, 255 );
	}

	QColor returncolor = standardColor;

	const CaratData_t &startCarat = g_TestChamber.m_carat.GetStartCarat();
	const CaratData_t &currentCarat = g_TestChamber.m_carat.GetCurrentCarat();

	bool bIsInSelection = false;
	if ( g_TestChamber.m_carat.IsSurfaceSelection() )
	{
		if ( orient == startCarat.m_planeSide &&
			 g_TestChamber.IsInSelectionBoundary( ivPos, orient ) )
		{
			bIsInSelection = true;
		}
	}
	else
	{
		if ( g_TestChamber.IsInSelection( ivPos ) ||
			 g_TestChamber.IsInSelection( ivPos - g_ivSurfaceNormals[orient] ) )
		{
			bIsInSelection = true;
		}
	}

	bool bIsTakingScreenshot = g_PuzzleMaker.IsTakingScreenshotASyncNotAutoSave();
	if ( bIsInSelection && !bIsTakingScreenshot )
	{
		bool bIsDragging =
			( g_nOpState == VWPT_PRESS_SURFACE ) ||
			( g_nOpState == VWPT_PRESS_RMB ) ||
			( g_nOpState == VWPT_EXTRUDING ) ||
			( g_nOpState == VWPT_DRAG_CREATING ) ||
			( g_nOpState == VWPT_PLACEITEM_CLICKLOCKED ) ||
			( g_nOpState == VWPT_PRESS_PIECE ) ||
			( g_nOpState == VWPT_PRESS_PIECE_LOCK );

		if ( ivPos == currentCarat.m_ivVoxelPos && orient == currentCarat.m_planeSide )
		{
			QColor caratColor( 211, 189, 119, 255 );
			returncolor = bIsDragging ? caratColor : caratColor.lighter( 105 );
		}
		else if ( bIsDragging && ivPos == startCarat.m_ivVoxelPos && orient == startCarat.m_planeSide )
		{
			returncolor = QColor( 211, 189, 119, 255 ).lighter( 110 );
		}
		else if ( g_nOpState == VWPT_PRESS_SURFACE )
		{
			returncolor = QColor( 234, 223, 148, 255 ).lighter( 105 );
		}
		else if ( g_nOpState == VWPT_EXTRUDING )
		{
			returncolor = QColor( 234, 223, 148, 255 ).lighter( 100 );
		}
		else if ( m_nHoverRenderType == RENDER_NAME_HANDLE_EXTRUDE )
		{
			returncolor = QColor( 234, 223, 148, 255 ).lighter( 115 );
		}
		else
		{
			returncolor = QColor( 234, 223, 148, 255 ).lighter( 110 );
		}
	}

	if ( m_bVerticalCueEnabled )
	{
		int nFactor = (int)( 100.0 - (double)g_TestChamber.GetChamberSize().z() * 1.3 + (double)( 2 * ivPos.z() ) );
		returncolor = returncolor.lighter( nFactor );
	}

	if ( ShadowsEnabled() )
	{
		float flDim = bPortalable ? ShadowTweaks::flDimLight : ShadowTweaks::flDimDark;
		returncolor = returncolor.lighter( (int)( flDim * 100.0f ) );
	}

	return returncolor;
}

//-----------------------------------------------------------------------------
// Purpose: Determine whether a voxel surface faces the active camera
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::IsSurfaceVisible( const IntVector3D &ivPos, Orientation_t orient, float *pFrontDistance )
{
	if ( !g_TestChamber.HasSurface( ivPos, orient ) )
	{
		return false;
	}

	QVector3D vCameraPos = m_MainCamera.vPos;
	if ( IsGeometryEnabled( GEOMETRY_SHADOWCASTER ) )
	{
		if ( orient == ORIENTATION_Z_NEG )
		{
			return false;
		}
		if ( ShadowTweaks::bTwoSidedVoxels )
		{
			return true;
		}
		if ( !ShadowTweaks::bMainCamCulling )
		{
			vCameraPos = m_ShadowCamera.vPos;
		}
	}

	const QVector3D &vNormal = g_vSurfaceNormals[orient];
	QVector3D vCamToFace = GetCenterOnPlane( ivPos, orient ) - vCameraPos;
	float flDot = QVector3D::dotProduct( vCamToFace, vNormal );

	float flFrontDistance;
	if ( m_nOutlineWipeSpeed <= 0 )
	{
		flFrontDistance = ( flDot <= 0.0f ) ? 1.0f : -1.0f;
	}
	else
	{
		float wipeRange = ( vCamToFace.length() / (float)m_nOutlineWipeSpeed ) * 0.15f;
		flFrontDistance = clamp( 1.0f - ( flDot / wipeRange ), 0.0f, 1.0f );
	}

	if ( pFrontDistance )
	{
		*pFrontDistance = flFrontDistance;
	}

	return ( flFrontDistance > 0.0f );
}

//-----------------------------------------------------------------------------
// Purpose: Return the currently hovered item if eligible for hover highlighting
//-----------------------------------------------------------------------------
CEditorItemBase *CQP2EditorViewport::GetHoveringItem( void )
{
	if ( !m_pPickedItem || g_nOpState != OPRT_READY || ( m_bMeta && CanDragExtrude() ) )
	{
		return NULL;
	}
	return m_pPickedItem;
}

//-----------------------------------------------------------------------------
// Purpose: Compute ambient-occlusion corner shading weights (0..3) for a voxel face
//-----------------------------------------------------------------------------
void CQP2EditorViewport::VertexShading( const IntVector3D &ivPos, Orientation_t orient, int &sw, int &se, int &ne, int &nw )
{
	sw = 0;
	se = 0;
	ne = 0;
	nw = 0;

	switch ( orient )
	{
	case ORIENTATION_X_POS:
		if ( !m_bAmbientShadingWallsEnabled )
			break;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, -1, 0 ) ) )
		{
			++sw;
			++nw;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 1, 0 ) ) )
		{
			++se;
			++ne;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 0, 1 ) ) )
		{
			nw += 2;
			ne += 2;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, -1, -1 ) ) )
			++sw;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 1, -1 ) ) )
			++se;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, -1, 1 ) ) )
			++nw;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 1, 1 ) ) )
			++ne;
		if ( ivPos.z() == g_TestChamber.GetChamberSize().z() - 1 )
		{
			ne = 0;
			nw = 0;
		}
		break;

	case ORIENTATION_Y_POS:
		if ( !m_bAmbientShadingWallsEnabled )
			break;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( -1, 0, 0 ) ) )
		{
			++se;
			++ne;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 1, 0, 0 ) ) )
		{
			++sw;
			++nw;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 0, 1 ) ) )
		{
			ne += 2;
			nw += 2;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( -1, 0, -1 ) ) )
			++se;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 1, 0, -1 ) ) )
			++sw;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( -1, 0, 1 ) ) )
			++ne;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 1, 0, 1 ) ) )
			++nw;
		if ( ivPos.z() == g_TestChamber.GetChamberSize().z() - 1 )
		{
			ne = 0;
			nw = 0;
		}
		break;

	case ORIENTATION_Z_POS:
		if ( !m_bAmbientShadingFloorEnabled )
			break;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( -1, 0, 0 ) ) )
		{
			++sw;
			++nw;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, -1, 0 ) ) )
		{
			++sw;
			++se;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 1, 0, 0 ) ) )
		{
			++se;
			++ne;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 1, 0 ) ) )
		{
			++nw;
			++ne;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( -1, -1, 0 ) ) )
			++sw;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 1, -1, 0 ) ) )
			++se;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 1, 1, 0 ) ) )
			++ne;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( -1, 1, 0 ) ) )
			++nw;

		if ( ivPos.z() < g_TestChamber.GetChamberSize().z() - 2 )
		{
			if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 0, 1 ) ) )
			{
				++nw;
				++ne;
				++sw;
				++se;
			}
			if ( g_TestChamber.IsSolid( ivPos + IntVector3D( -1, 0, 1 ) ) )
			{
				++sw;
				++nw;
			}
			if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, -1, 1 ) ) )
			{
				++sw;
				++se;
			}
			if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 1, 0, 1 ) ) )
			{
				++se;
				++ne;
			}
			if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 1, 1 ) ) )
			{
				++nw;
				++ne;
			}
			if ( g_TestChamber.IsSolid( ivPos + IntVector3D( -1, -1, 1 ) ) )
				++sw;
			if ( g_TestChamber.IsSolid( ivPos + IntVector3D( -1, 1, 1 ) ) )
				++nw;
			if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 1, -1, 1 ) ) )
				++se;
			if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 1, 1, 1 ) ) )
				++ne;
		}
		break;

	case ORIENTATION_X_NEG:
		if ( !m_bAmbientShadingWallsEnabled )
			break;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, -1, 0 ) ) )
		{
			++se;
			++ne;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 1, 0 ) ) )
		{
			++sw;
			++nw;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 0, 1 ) ) )
		{
			ne += 2;
			nw += 2;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, -1, -1 ) ) )
			++se;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 1, -1 ) ) )
			++sw;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, -1, 1 ) ) )
			++ne;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 1, 1 ) ) )
			++nw;
		if ( ivPos.z() == g_TestChamber.GetChamberSize().z() - 1 )
		{
			ne = 0;
			nw = 0;
		}
		break;

	case ORIENTATION_Y_NEG:
		if ( !m_bAmbientShadingWallsEnabled )
			break;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 1, 0, 0 ) ) )
		{
			++se;
			++ne;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( -1, 0, 0 ) ) )
		{
			++sw;
			++nw;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 0, 0, 1 ) ) )
		{
			ne += 2;
			nw += 2;
		}
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 1, 0, -1 ) ) )
			++se;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( -1, 0, -1 ) ) )
			++sw;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( 1, 0, 1 ) ) )
			++ne;
		if ( g_TestChamber.IsSolid( ivPos + IntVector3D( -1, 0, 1 ) ) )
			++nw;
		if ( ivPos.z() == g_TestChamber.GetChamberSize().z() - 1 )
		{
			ne = 0;
			nw = 0;
		}
		break;

	default:
		break;
	}

	sw = qMin( sw, 3 );
	se = qMin( se, 3 );
	ne = qMin( ne, 3 );
	nw = qMin( nw, 3 );
}

//-----------------------------------------------------------------------------
// Purpose: Lookup base wall shading color by face orientation and light/dark flag
//-----------------------------------------------------------------------------
static const QColor &GetWallColor( Orientation_t side, bool dk )
{
	static const QColor faceColor[ORIENTATION_COUNT] =
	{
		QColor( 179, 180, 178, 255 ),
		QColor( 206, 207, 205, 255 ),
		COLOR_FACE_FLOOR_LT,
		QColor( 179, 180, 178, 255 ),
		QColor( 206, 207, 205, 255 ),
		QColor( 151, 153, 150, 255 ),
	};

	static const QColor faceColorDK[ORIENTATION_COUNT] =
	{
		QColor( 169, 169, 168, 255 ),
		QColor( 201, 202, 200, 255 ),
		QColor( 238, 239, 237, 255 ),
		QColor( 169, 169, 168, 255 ),
		QColor( 201, 202, 200, 255 ),
		QColor( 145, 146, 142, 255 ),
	};

	return dk ? faceColor[side] : faceColorDK[side];
}

//-----------------------------------------------------------------------------
// Purpose: Lookup selected wall shading color by face orientation and light/dark flag
//-----------------------------------------------------------------------------
static const QColor &GetSelectedWallColor( Orientation_t side, bool dk )
{
	static const QColor selectedFaceColor[ORIENTATION_COUNT] =
	{
		QColor( 195, 187, 161, 255 ),
		QColor( 194, 181, 162, 255 ),
		COLOR_FACE_FLOOR_LT_SEL,
		QColor( 195, 187, 161, 255 ),
		QColor( 194, 181, 162, 255 ),
		QColor( 195, 187, 161, 255 ),
	};

	static const QColor selectedFaceColorDK[ORIENTATION_COUNT] =
	{
		QColor( 189, 180, 155, 255 ),
		QColor( 189, 180, 155, 255 ),
		QColor( 190, 179, 160, 255 ),
		QColor( 189, 180, 155, 255 ),
		QColor( 189, 180, 155, 255 ),
		QColor( 189, 180, 155, 255 ),
	};

	return dk ? selectedFaceColor[side] : selectedFaceColorDK[side];
}

//-----------------------------------------------------------------------------
// Purpose: Render all visible opaque chamber voxel surfaces and cut-away borders
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawOpaqueVoxels( void )
{
	if ( !IsGeometryEnabled( GEOMETRY_OPAQUE ) ||
		 IsGeometryEnabled( GEOMETRY_HIGHLIGHT ) ||
		 ( IsGeometryEnabled( GEOMETRY_SELECTION ) && ( g_nOpState == VWPT_ROTATING || g_nOpState == VWPT_EXTRUDING ) ) )
	{
		return;
	}

	int maxX = g_TestChamber.GetChamberSize().x();
	int maxY = g_TestChamber.GetChamberSize().y();
	int maxZ = g_TestChamber.GetChamberSize().z();

	CBatchGeometrySurfaceTexture surfaceBatch;
	CBatchGeometryQuad outlineBatch;

	glLoadName( RENDER_NAME_SURFACE );
	glPushMatrix();
	glEnable( GL_BLEND );

	for ( int x = 0; x < maxX; ++x )
	{
		for ( int y = 0; y < maxY; ++y )
		{
			for ( int z = 0; z < maxZ; ++z )
			{
				IntVector3D ivPos( x, y, z );
				if ( g_TestChamber.GetVoxel( ivPos ).m_iCachedVisibleSurfaceFlag == 0 )
				{
					continue;
				}

				for ( int i = 0; i < ORIENTATION_COUNT; ++i )
				{
					float flFrontDistance = 0.0f;
					if ( IsSurfaceVisible( ivPos, (Orientation_t)i, &flFrontDistance ) )
					{
						DrawTexturedSquareXYShaded( (Orientation_t)i, ivPos, flFrontDistance, surfaceBatch, outlineBatch );
					}
					else
					{
						DrawBackfaceSelection( ivPos, (Orientation_t)i );
					}
				}
			}
		}
	}

	glDisable( GL_BLEND );
	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Render front-face silhouette profile lines and backface dotted outlines
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawVoxelDecorators( void )
{
	if ( !IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		return;
	}

	int maxX = g_TestChamber.GetChamberSize().x();
	int maxY = g_TestChamber.GetChamberSize().y();
	int maxZ = g_TestChamber.GetChamberSize().z();

	glLoadName( RENDER_NAME_SURFACE );
	glPushMatrix();
	glEnable( GL_BLEND );
	glDepthMask( false );

	for ( int x = 0; x < maxX; ++x )
	{
		for ( int y = 0; y < maxY; ++y )
		{
			for ( int z = 0; z < maxZ; ++z )
			{
				IntVector3D ivPos( x, y, z );
				if ( g_TestChamber.GetVoxel( ivPos ).m_iCachedVisibleSurfaceFlag == 0 )
				{
					continue;
				}

				for ( int i = 0; i < ORIENTATION_COUNT; ++i )
				{
					if ( m_bProfileLinesEnabled && IsSurfaceVisible( ivPos, (Orientation_t)i ) )
					{
						DrawFrontFaceProfile( ivPos, (Orientation_t)i );
					}
					else
					{
						DrawBackfaceOutline( ivPos, (Orientation_t)i, NULL, QColor( 0, 0, 0, 60 ) );
					}
				}
			}
		}
	}

	glDepthMask( true );
	glDisable( GL_BLEND );
	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Draw simple flat drop shadows beneath the chamber
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawDropShadowsSimple( void )
{
	if ( !IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		return;
	}

	int maxX = g_TestChamber.GetChamberSize().x();
	int maxY = g_TestChamber.GetChamberSize().y();

	glEnable( GL_BLEND );
	glDepthMask( false );

	for ( int x = 0; x < maxX; ++x )
	{
		for ( int y = 0; y < maxY; ++y )
		{
			bool bVoidFound = false;
			for ( int z = 0; z < 4; ++z )
			{
				if ( !bVoidFound && !g_TestChamber.IsSolid( IntVector3D( x, y, z ) ) )
				{
					bVoidFound = true;
				}
			}

			if ( bVoidFound )
			{
				glColor4ub( 0, 0, 0, 10 );
				glBegin( GL_QUADS, 1 );
				for ( int k = 0; k < 4; ++k )
				{
					glVertex3f( (float)x,       (float)y,       -1.0f );
					glVertex3f( (float)( x + 1 ), (float)y,     -1.0f );
					glVertex3f( (float)( x + 1 ), (float)( y + 1 ), -1.0f );
					glVertex3f( (float)x,       (float)( y + 1 ), -1.0f );
				}
				glEnd();
			}
		}
	}

	glDepthMask( true );
	glDisable( GL_BLEND );
}

//-----------------------------------------------------------------------------
// Purpose: Draw height-attenuated hard drop shadows beneath the chamber
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawDropShadowsHard( void )
{
	if ( !IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		return;
	}

	int maxX = g_TestChamber.GetChamberSize().x();
	int maxY = g_TestChamber.GetChamberSize().y();
	int maxZ = g_TestChamber.GetChamberSize().z();
	if ( maxZ > 8 )
	{
		maxZ = 8;
	}

	glEnable( GL_BLEND );
	glDepthMask( false );

	for ( int x = 0; x < maxX; ++x )
	{
		for ( int y = 0; y < maxY; ++y )
		{
			bool bVoidFound = false;
			int distancefound = 0;
			for ( int z = 0; z < maxZ; ++z )
			{
				if ( !bVoidFound && !g_TestChamber.IsSolid( IntVector3D( x, y, z ) ) )
				{
					bVoidFound = true;
					distancefound = z;
				}
			}

			if ( bVoidFound )
			{
				glColor4ub( 0, 0, 0, (unsigned char)( 7 - distancefound ) );
				glBegin( GL_QUADS, 1 );
				for ( int k = 0; k < 4; ++k )
				{
					glVertex3f( (float)x,       (float)y,       -1.0f );
					glVertex3f( (float)( x + 1 ), (float)y,     -1.0f );
					glVertex3f( (float)( x + 1 ), (float)( y + 1 ), -1.0f );
					glVertex3f( (float)x,       (float)( y + 1 ), -1.0f );
				}
				glEnd();
			}
		}
	}

	glDepthMask( true );
	glDisable( GL_BLEND );
}

//-----------------------------------------------------------------------------
// Purpose: Draw multi-layered soft drop shadows beneath the chamber
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawDropShadowsSoft( void )
{
	if ( !IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		return;
	}

	int maxX = g_TestChamber.GetChamberSize().x();
	int maxY = g_TestChamber.GetChamberSize().y();
	int maxZ = g_TestChamber.GetChamberSize().z();
	if ( maxZ > 8 )
	{
		maxZ = 8;
	}

	int mapWidth = maxX + 4;
	int mapHeight = maxY + 4;
	QVector< int > vShadowMap;

	for ( int x = 0; x < mapWidth; ++x )
	{
		for ( int y = 0; y < mapHeight; ++y )
		{
			if ( x < 1 || x == mapWidth - 1 || y < 1 || y == mapHeight - 1 )
			{
				vShadowMap.append( 0 );
			}
			else
			{
				bool bVoidFound = false;
				int distancefound = 0;
				for ( int z = 0; z < maxZ; ++z )
				{
					if ( !bVoidFound && !g_TestChamber.IsSolid( IntVector3D( x - 2, y - 2, z ) ) )
					{
						bVoidFound = true;
						distancefound = 8 - z;
					}
				}
				vShadowMap.append( distancefound );
			}
		}
	}

	glDepthMask( false );
	glEnable( GL_BLEND );

	for ( int z = 8; z > 0; --z )
	{
		glBegin( GL_QUADS, ( mapWidth - 2 ) * ( mapHeight - 2 ) );
		for ( int x = 1; x < mapWidth - 1; ++x )
		{
			int shad = (int)( ( (float)z / 8.0f ) * 18.0f );
			float d = (float)( -1.0 - (double)z * 0.025 );
			bool corner = ( z % 2 ) == 0;

			for ( int y = 1; y < mapHeight - 1; ++y )
			{
				bool bse = false;
				bool bne = false;
				bool bnw = false;
				bool bsw = false;

				if ( vShadowMap[x * mapHeight + y] >= z )
				{
					bse = true;
					bnw = true;
					bne = true;
					bsw = true;
				}
				else
				{
					if ( vShadowMap[( x - 1 ) * mapHeight + y] >= z )
					{
						bsw = true;
						bnw = true;
					}
					else if ( vShadowMap[( x - 1 ) * mapHeight + ( y + 1 )] >= z )
					{
						bnw = true;
					}

					if ( vShadowMap[x * mapHeight + ( y + 1 )] >= z )
					{
						bnw = true;
						bne = true;
					}
					else if ( vShadowMap[( x + 1 ) * mapHeight + ( y + 1 )] >= z )
					{
						bne = true;
					}

					if ( vShadowMap[( x + 1 ) * mapHeight + y] >= z )
					{
						bne = true;
						bse = true;
					}
					else if ( vShadowMap[( x + 1 ) * mapHeight + ( y - 1 )] >= z )
					{
						bse = true;
					}

					if ( vShadowMap[x * mapHeight + ( y - 1 )] >= z )
					{
						bse = true;
						bsw = true;
					}
					else if ( !bsw && vShadowMap[( x - 1 ) * mapHeight + ( y - 1 )] >= z )
					{
						bsw = true;
					}
				}

				if ( corner )
				{
					qglColor( QColor( 0, 0, 0, bsw ? shad : 0 ) );
					glVertex3f( (float)( x - 2 ), (float)( y - 2 ), d );
				}

				qglColor( QColor( 0, 0, 0, bse ? shad : 0 ) );
				glVertex3f( (float)( x - 1 ), (float)( y - 2 ), d );

				qglColor( QColor( 0, 0, 0, bne ? shad : 0 ) );
				glVertex3f( (float)( x - 1 ), (float)( y - 1 ), d );

				qglColor( QColor( 0, 0, 0, bnw ? shad : 0 ) );
				glVertex3f( (float)( x - 2 ), (float)( y - 1 ), d );

				if ( !corner )
				{
					qglColor( QColor( 0, 0, 0, bsw ? shad : 0 ) );
					glVertex3f( (float)( x - 2 ), (float)( y - 2 ), d );
				}
			}
		}
		glEnd();
	}

	glDisable( GL_BLEND );
	glDepthMask( true );
}

//-----------------------------------------------------------------------------
// Purpose: Draw selection-pass picking quad on back-facing chamber surfaces
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawBackfaceSelection( const IntVector3D &ivPos, Orientation_t side )
{
	if ( !IsGeometryEnabled( GEOMETRY_SELECTION ) )
	{
		return;
	}

	if ( g_TestChamber.HasSurface( ivPos, side ) &&
		 ( ( m_bAlt && ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK ) ) ||
		   ( ( ( 1 << side ) & m_nForceBackfaceSurfaceRendering ) != 0 ) ) )
	{
		glPushName( side );
		glPushName( ivPos.x() );
		glPushName( ivPos.y() );
		glPushName( ivPos.z() );

		Orientation_t oppositeSide = GetOppositeSide( side );
		IntVector3D ivecX, ivecY;
		GetXYonPlane( oppositeSide, ivecX, ivecY );

		QVector3D quad[4];
		IntVector3D ivQuadStart = GetQuadStartPosition( ivecX, ivecY, ivPos, oppositeSide );
		InitQuad(
			ivecX,
			ivecY,
			(float)ivQuadStart.x(),
			(float)ivQuadStart.y() + 1.0f,
			(float)ivQuadStart.x() + 1.0f,
			(float)ivQuadStart.y(),
			(float)ivQuadStart.z(),
			quad );

		const QVector3D &vOppositeNormal = g_vSurfaceNormals[oppositeSide];
		for ( int i = 0; i < 4; ++i )
		{
			quad[i] += vOppositeNormal;
		}

		DrawQuad( quad, QColor( 190, 210, 230, 255 ) );

		glPopName();
		glPopName();
		glPopName();
		glPopName();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Draw highlighted rectangular outline on the selected carat surface face
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawFaceHighlight( const QVector3D &vMins, const QVector3D &vMaxs, const QColor &color, float offset, int nLineWidth, bool bStipple )
{
	float xoffset = offset;
	float yoffset = offset;
	float zoffset = offset;

	switch ( g_TestChamber.m_carat.GetCurrentCarat().m_planeSide )
	{
	case ORIENTATION_X_POS:
	case ORIENTATION_X_NEG:
		xoffset = 0.0f;
		break;
	case ORIENTATION_Y_POS:
	case ORIENTATION_Y_NEG:
		yoffset = 0.0f;
		break;
	case ORIENTATION_Z_POS:
	case ORIENTATION_Z_NEG:
		zoffset = 0.0f;
		break;
	default:
		break;
	}

	float xmin = vMins.x() - xoffset;
	float ymin = vMins.y() - yoffset;
	float zmin = vMins.z() - zoffset;
	float xmax = vMaxs.x() + xoffset;
	float ymax = vMaxs.y() + yoffset;
	float zmax = vMaxs.z() + zoffset;

	int nStippleSize = 0;
	if ( bStipple )
	{
		nStippleSize = qRound( 8.0f - ( ( m_glfZoomScale * m_glfZoomFactor ) / m_glfZoomFactorMax ) * 5.0f );
	}

	switch ( g_TestChamber.m_carat.GetCurrentCarat().m_planeSide )
	{
	case ORIENTATION_X_POS:
		{
			QVector3D v0( xmin, ymin, zmin );
			QVector3D v1( xmin, ymax, zmin );
			QVector3D v2( xmin, ymax, zmax );
			QVector3D v3( xmin, ymin, zmax );
			DrawLineLoop( v0, v1, v2, v3, color, nLineWidth, nStippleSize );
		}
		break;

	case ORIENTATION_Y_POS:
		{
			QVector3D v0( xmax, ymin, zmin );
			QVector3D v1( xmin, ymin, zmin );
			QVector3D v2( xmin, ymin, zmax );
			QVector3D v3( xmax, ymin, zmax );
			DrawLineLoop( v0, v1, v2, v3, color, nLineWidth, nStippleSize );
		}
		break;

	case ORIENTATION_Z_POS:
		{
			QVector3D v0( xmin, ymin, zmin );
			QVector3D v1( xmax, ymin, zmin );
			QVector3D v2( xmax, ymax, zmin );
			QVector3D v3( xmin, ymax, zmin );
			DrawLineLoop( v0, v1, v2, v3, color, nLineWidth, nStippleSize );
		}
		break;

	case ORIENTATION_X_NEG:
		{
			QVector3D v0( xmax, ymin, zmin );
			QVector3D v1( xmax, ymin, zmax );
			QVector3D v2( xmax, ymax, zmax );
			QVector3D v3( xmax, ymax, zmin );
			DrawLineLoop( v0, v1, v2, v3, color, nLineWidth, nStippleSize );
		}
		break;

	case ORIENTATION_Y_NEG:
		{
			QVector3D v0( xmin, ymax, zmin );
			QVector3D v1( xmax, ymax, zmin );
			QVector3D v2( xmax, ymax, zmax );
			QVector3D v3( xmin, ymax, zmax );
			DrawLineLoop( v0, v1, v2, v3, color, nLineWidth, nStippleSize );
		}
		break;

	case ORIENTATION_Z_NEG:
		{
			QVector3D v0( xmin, ymin, zmax );
			QVector3D v1( xmin, ymax, zmax );
			QVector3D v2( xmax, ymax, zmax );
			QVector3D v3( xmax, ymin, zmax );
			DrawLineLoop( v0, v1, v2, v3, color, nLineWidth, nStippleSize );
		}
		break;

	default:
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Draw wireframe AABB highlight around carat volume bounds
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawBoundingQuadsInner( const QVector3D &vMins, const QVector3D &vMaxs, const QColor &color, float offset, int nLineWidth, bool bStipple )
{
	int nStippleSize = 0;
	if ( bStipple )
	{
		nStippleSize = qRound( 8.0f - ( ( m_glfZoomScale * m_glfZoomFactor ) / m_glfZoomFactorMax ) * 5.0f );
	}
	DrawLineAABB( vMins, vMaxs, color, offset, nLineWidth, nStippleSize );
}

//-----------------------------------------------------------------------------
// Purpose: Begin orbit drag operation
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragOrbitStart( bool bBack )
{
	setCursor( m_vCursors[CURS_ARROW_ORBIT_PRESS] );
	m_nInputState = INPT_PRESSING;
	m_nViewState = bBack ? VIEW_ORBIT_BACKGROUND : VIEW_ORBIT;
	g_nOpState_BeforeView = g_nOpState;
	g_nOpState = VWPT_PRESS_ORBIT;
}

//-----------------------------------------------------------------------------
// Purpose: Update camera orbit angles from mouse delta
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragOrbitUpdate( const QVector2D &vecDelta )
{
	m_glfOrbitAzimuth += ( vecDelta.x() / (float)width() ) * 310.0f;
	m_glfOrbitInclination += ( vecDelta.y() / (float)height() ) * 120.0f;
	m_glfOrbitInclination = (float)clamp( (double)m_glfOrbitInclination, -90.0, 90.0 );
}

//-----------------------------------------------------------------------------
// Purpose: End orbit drag operation
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragOrbitEnd( void )
{
	setCursor( m_vCursors[CURS_ARROW_ORBIT] );
	m_nViewState = VIEW_READY;
	m_nInputState = INPT_HOVER;
	if ( g_nOpState_BeforeView == VWPT_DRAG_CREATING )
	{
		g_nOpState = VWPT_DRAG_CREATING;
	}
	else
	{
		g_nOpState = ( g_nOpState_BeforeView == VWPT_PLACEITEM_CLICKLOCKED ) ? VWPT_PLACEITEM_CLICKLOCKED : OPRT_READY;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Begin pan drag operation
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragPanStart( void )
{
	setCursor( m_vCursors[CURS_HAND_CLOSED] );
	m_nViewState = VIEW_PAN;
	m_nInputState = INPT_PRESSING;
	if ( g_nOpState_BeforeView != VWPT_DRAG_CREATING && g_nOpState_BeforeView != VWPT_PLACEITEM_CLICKLOCKED )
	{
		g_nOpState_BeforeView = g_nOpState;
	}
	g_nOpState = VWPT_PRESS_PAN;
}

//-----------------------------------------------------------------------------
// Purpose: Update camera pan position from mouse delta
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragPanUpdate( const QVector2D &vecDelta )
{
	float factor = ( m_glfZoomScale * m_glfZoomFactor ) * m_MainCamera.flViewplanePixelScale;
	Pan( vecDelta.x() * factor, vecDelta.y() * factor );
	ConstrainPan();
}

//-----------------------------------------------------------------------------
// Purpose: End pan drag operation
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragPanEnd( void )
{
	setCursor( m_vCursors[CURS_HAND_OPEN] );
	m_nViewState = VIEW_READY;
	m_nInputState = INPT_HOVER;
	if ( g_nOpState_BeforeView == VWPT_DRAG_CREATING )
	{
		g_nOpState = VWPT_DRAG_CREATING;
	}
	else
	{
		g_nOpState = ( g_nOpState_BeforeView == VWPT_PLACEITEM_CLICKLOCKED ) ? VWPT_PLACEITEM_CLICKLOCKED : OPRT_READY;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Begin zoom drag operation
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragZoomStart( void )
{
	setCursor( m_vCursors[CURS_MAGNIFY] );
	m_nViewState = VIEW_ZOOM;
	m_nInputState = INPT_PRESSING;
	g_nOpState_BeforeView = g_nOpState;
	g_nOpState = VWPT_PRESS_ZOOM;
}

//-----------------------------------------------------------------------------
// Purpose: Update camera zoom factor from vertical mouse delta
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragZoomUpdate( const QVector2D &vecDelta )
{
	m_glfZoomFactor *= ( 1.0f - ( vecDelta.y() / (float)height() ) * 3.198f );
	ConstrainPan();
	ConstrainZoom();
}

//-----------------------------------------------------------------------------
// Purpose: End zoom drag operation
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragZoomEnd( void )
{
	setCursor( m_vCursors[CURS_ARROW] );
	m_nViewState = VIEW_READY;
	m_nInputState = INPT_HOVER;
	if ( g_nOpState_BeforeView == VWPT_DRAG_CREATING )
	{
		g_nOpState = VWPT_DRAG_CREATING;
	}
	else
	{
		g_nOpState = ( g_nOpState_BeforeView == VWPT_PLACEITEM_CLICKLOCKED ) ? VWPT_PLACEITEM_CLICKLOCKED : OPRT_READY;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Compute mouse drag delta since last recorded point
//-----------------------------------------------------------------------------
const QVector2D &CQP2EditorViewport::UpdateDragSpeed( const QPoint &newMovePoint )
{
	m_vecLastDragDelta = QVector2D( (float)( newMovePoint.x() - m_lastMovePoint.x() ), (float)( newMovePoint.y() - m_lastMovePoint.y() ) );
	m_lastMovePoint = newMovePoint;
	return m_vecLastDragDelta;
}

//-----------------------------------------------------------------------------
// Purpose: Reset per-frame mouse drag velocity
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ZeroDragSpeed( void )
{
	UpdateDragSpeed( m_lastMovePoint );
}

//-----------------------------------------------------------------------------
// Purpose: Clear all active kinetic camera flick and snap motion
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ZeroKineticMotion( void )
{
	m_vecKineticFlickOrbitDelta = QVector2D( 0.0f, 0.0f );
	m_vecKineticFlickPanDelta = QVector2D( 0.0f, 0.0f );
	m_vecKineticFlickZoomDelta = QVector2D( 0.0f, 0.0f );
	m_glfOrbitAzimuthTarget = m_glfOrbitAzimuth;
	m_glfOrbitInclinationTarget = m_glfOrbitInclination;
	m_glfZoomFactorTarget = m_glfZoomFactor;
	m_bSnapOrbit = false;
	ZeroDragSpeed();
}

//-----------------------------------------------------------------------------
// Purpose: Start kinetic camera flick after releasing a view drag
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::InitKineticFlick( void )
{
	float flSpeed = m_vecLastDragDelta.length();
	ViewportOperationState_t nEndingState = g_nOpState;

	switch ( g_nOpState )
	{
	case VWPT_PRESS_ORBIT:
		DragOrbitEnd();
		break;
	case VWPT_PRESS_PAN:
		DragPanEnd();
		break;
	case VWPT_PRESS_ZOOM:
		DragZoomEnd();
		break;
	default:
		return false;
	}

	bool bStartFlick = ( flSpeed > 1.0f );
	if ( bStartFlick )
	{
		switch ( nEndingState )
		{
		case VWPT_PRESS_ORBIT:
			m_vecKineticFlickOrbitDelta = m_vecLastDragDelta;
			break;
		case VWPT_PRESS_PAN:
			m_vecKineticFlickPanDelta = m_vecLastDragDelta;
			break;
		case VWPT_PRESS_ZOOM:
			m_vecKineticFlickZoomDelta = m_vecLastDragDelta;
			break;
		default:
			break;
		}
		setCursor( m_vCursors[CURS_ARROW] );
	}

	return bStartFlick;
}

//-----------------------------------------------------------------------------
// Purpose: Exponentially decay kinetic flick delta by half-life
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ApplyKineticFlickDecay( float halflife, float framedelta, QVector2D &vecKineticFlickDelta )
{
	float flDecay = expf( -0.69314718f * framedelta / halflife );
	vecKineticFlickDelta.setX( vecKineticFlickDelta.x() * flDecay );
	vecKineticFlickDelta.setY( vecKineticFlickDelta.y() * flDecay );
}

//-----------------------------------------------------------------------------
// Purpose: Advance kinetic camera motion, orbit snapping, and cursor/drag animations
//-----------------------------------------------------------------------------
void CQP2EditorViewport::UpdateAnimatedMotion( void )
{
	if ( m_vecKineticFlickPanDelta.length() > 0.0f )
	{
		DragPanUpdate( m_vecKineticFlickPanDelta );
		ApplyKineticFlickDecay( 0.09f, (float)g_flDeltaTime, m_vecKineticFlickPanDelta );
		if ( fabsf( m_vecKineticFlickPanDelta.x() ) < 0.1f && fabsf( m_vecKineticFlickPanDelta.y() ) < 0.1f )
		{
			m_vecKineticFlickPanDelta = QVector2D( 0.0f, 0.0f );
		}
	}

	if ( m_vecKineticFlickZoomDelta.length() > 0.0f )
	{
		DragZoomUpdate( m_vecKineticFlickZoomDelta );
		ApplyKineticFlickDecay( 0.06f, (float)g_flDeltaTime, m_vecKineticFlickZoomDelta );
		if ( fabsf( m_vecKineticFlickZoomDelta.x() ) < 0.125f && fabsf( m_vecKineticFlickZoomDelta.y() ) < 0.125f )
		{
			m_vecKineticFlickZoomDelta = QVector2D( 0.0f, 0.0f );
		}
	}

	if ( m_vecKineticFlickOrbitDelta.length() > 0.0f )
	{
		m_bSnapOrbit = false;
		DragOrbitUpdate( m_vecKineticFlickOrbitDelta );
		ApplyKineticFlickDecay( 0.075f, (float)g_flDeltaTime, m_vecKineticFlickOrbitDelta );
		if ( fabsf( m_vecKineticFlickOrbitDelta.x() ) < 0.0125f && fabsf( m_vecKineticFlickOrbitDelta.y() ) < 0.0125f )
		{
			m_vecKineticFlickOrbitDelta = QVector2D( 0.0f, 0.0f );
		}
	}

	if ( m_bSnapOrbit )
	{
		float flDeltaH = m_glfOrbitAzimuthTarget - m_glfOrbitAzimuth;
		float flDeltaV = m_glfOrbitInclinationTarget - m_glfOrbitInclination;
		bool allDone = true;

		if ( fabsf( flDeltaH ) > 0.1f )
		{
			m_glfOrbitAzimuth = (float)( (double)flDeltaH * 0.1 + (double)m_glfOrbitAzimuth );
			allDone = false;
		}

		if ( fabsf( flDeltaV ) > 0.1f )
		{
			m_glfOrbitInclination = (float)( (double)flDeltaV * 0.07 + (double)m_glfOrbitInclination );
			allDone = false;
		}

		if ( allDone )
		{
			m_glfOrbitAzimuth = m_glfOrbitAzimuthTarget;
			m_glfOrbitInclination = m_glfOrbitInclinationTarget;
			m_bSnapOrbit = false;
		}
	}

	glMatrixMode( GL_PROJECTION );
	glPushMatrix();
	glMatrixMode( GL_VIEW );
	glPushMatrix();
	ApplyShadowCameraMatrix();
	ApplyMainCameraMatrix();
	glMatrixMode( GL_PROJECTION );
	glPopMatrix();
	glMatrixMode( GL_VIEW );
	glPopMatrix();

	m_flDraggedRotation = (float)( g_flDeltaTime * 40.0 + (double)m_flDraggedRotation );
	if ( !m_bCursorDescent )
	{
		m_fCursorBlink = (float)( g_flDeltaTime * 1.8f + (double)m_fCursorBlink );
		if ( m_fCursorBlink > 1.0f )
		{
			m_bCursorDescent = true;
			m_fCursorBlink = 1.0f;
		}
	}
	else
	{
		m_fCursorBlink = (float)( (double)m_fCursorBlink - g_flDeltaTime * 1.5 );
		if ( m_fCursorBlink < 0.0f )
		{
			m_bCursorDescent = false;
			m_fCursorBlink = 0.0f;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Unused hotkey item placement hook
//-----------------------------------------------------------------------------
void CQP2EditorViewport::PlaceItemForHotKey( int key )
{
}

//-----------------------------------------------------------------------------
// Purpose: Duplicate the currently selected item and begin moving the copy
//-----------------------------------------------------------------------------
void CQP2EditorViewport::PlaceItemDuplicateSelected( void )
{
	if ( m_bItemDuplication )
	{
		return;
	}

	m_bItemDuplication = true;
	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	if ( pItem )
	{
		CEditorItemBase *pCopy = g_ItemManager.CopyItem( pItem );
		g_ItemManager.SetSelectedItem( pCopy );
		pCopy->OnMoveStart();
		setCursor( m_vCursors[CURS_ARROW_PLUS] );
		g_nOpState = VWPT_PRESS_PIECE_LOCK;
		Hover( (float)m_lastHoverPoint.x(), (float)m_lastHoverPoint.y(), m_bCtrl );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Start click-locked item placement mode at the mouse cursor
//-----------------------------------------------------------------------------
void CQP2EditorViewport::PlaceItemAtMouseCursor( int nItemDataIndex, int nItemSubType )
{
	g_nOpState = VWPT_PLACEITEM_CLICKLOCKED;
	m_hDraggedModel = g_ItemManager.GetModelHandleFromIndex( nItemDataIndex, nItemSubType );
	setCursor( QCursor( Qt::PointingHandCursor ) );
	m_nItemSubTypeBeingPlaced = nItemSubType;
	m_iItemTypeBeingPlaced = nItemDataIndex;
}

//-----------------------------------------------------------------------------
// Purpose: Execute OpenGL selection-mode picking pass at a screen coordinate
//-----------------------------------------------------------------------------
int CQP2EditorViewport::GetPickingInfo( const QPoint &pos, unsigned int *piSelectBuffer, int nMaxSize )
{
	int viewport[4];

	glSelectBuffer( nMaxSize, piSelectBuffer );
	glRenderMode( GL_SELECT );

	glMatrixMode( GL_PROJECTION );
	glPushMatrix();
	glLoadIdentity();

	glGetIntegerv( GL_VIEWPORT, viewport );
	gluPickMatrix( (double)pos.x(), (double)( viewport[3] - pos.y() ), 1.0, 1.0, viewport );

	glInitNames();
	glPushName( RENDER_NAME_BACKGROUND );
	Draw3DScene( RENDERPASS_SELECTION );
	glPopName();

	glMatrixMode( GL_PROJECTION );
	glPopMatrix();
	glMatrixMode( GL_VIEW );

	return glRenderMode( GL_RENDER );
}

//-----------------------------------------------------------------------------
// Purpose: Pick entity/surface at screen point and optionally update the carat
//-----------------------------------------------------------------------------
RenderName_t CQP2EditorViewport::GetFaceIDAtPositionUpdateCarat( const QPoint &pos, bool bMoveStartCarat, bool bMoveCurrentCarat )
{
	static unsigned int iSelectBuffer[1024];

	int iTotalHits = GetPickingInfo( pos, iSelectBuffer, 1024 );
	if ( iTotalHits == 0 )
	{
		return RENDER_NAME_BACKGROUND;
	}

	RenderName_t selectedSurface = RENDER_NAME_NONE;
	int closestX = -1;
	int closestY = -1;
	int closestZ = -1;
	int surfaceOffset = 0;
	Orientation_t closestSide = ORIENTATION_X_POS;
	unsigned int TotalminZ = 0xFFFFFFFF;
	m_pPickedItem = NULL;
	RenderName_t nCurrentSelected = RENDER_NAME_NONE;

	QString btxt = QString::number( iTotalHits ) + " selection hits:\n";

	int iRecord = 0;
	for ( int i = 0; i < iTotalHits; ++i )
	{
		int iFoundNames = (int)iSelectBuffer[iRecord];
		unsigned int minZ = iSelectBuffer[iRecord + 1];

		float flDepth = (float)( (double)minZ / (double)0xFFFFFFFF );
		btxt += QString( "\t{ depth:" ) + QString::number( flDepth );

		bool bIsClosestSoFar = false;
		if ( minZ < TotalminZ )
		{
			TotalminZ = minZ;
			bIsClosestSoFar = true;
		}

		iRecord += 3;
		for ( int j = 0; j < iFoundNames; ++j )
		{
			switch ( j )
			{
			case 0:
				nCurrentSelected = (RenderName_t)iSelectBuffer[iRecord];
				btxt += QString( "\ttype:" ) + m_pickingInfo[nCurrentSelected].m_strName;
				if ( ( ( nCurrentSelected >= selectedSurface && m_pickingInfo[nCurrentSelected].m_bIgnoreDepth ) ||
					   ( bIsClosestSoFar && !m_pickingInfo[selectedSurface].m_bIgnoreDepth ) ) &&
					 nCurrentSelected != RENDER_NAME_NONE )
				{
					bIsClosestSoFar = true;
					selectedSurface = nCurrentSelected;
				}
				else
				{
					bIsClosestSoFar = false;
				}
				break;

			case 1:
				if ( nCurrentSelected == RENDER_NAME_MODEL ||
					 nCurrentSelected == RENDER_NAME_GHOST_MODEL ||
					 nCurrentSelected == RENDER_NAME_NO_MOVE_MODEL )
				{
					CEditorItemBase *pPickedItem = g_ItemManager.GetItemByID( iSelectBuffer[iRecord] );
					if ( pPickedItem )
					{
						btxt += QString( "\titem:" ) + pPickedItem->m_pItemData->m_strType;
						if ( bIsClosestSoFar )
						{
							m_pPickedItem = pPickedItem;
						}
					}
					m_iPieceBeingDraggedRotation = closestSide;
				}
				else
				{
					if ( nCurrentSelected == RENDER_NAME_SURFACE )
					{
						btxt += QString( "\tsurf:" ) + GetOrientationString( (Orientation_t)iSelectBuffer[iRecord] );
					}
					if ( bIsClosestSoFar )
					{
						closestSide = (Orientation_t)iSelectBuffer[iRecord];
					}
					m_iPieceBeingDraggedRotation = closestSide;
				}
				break;

			case 2:
				if ( bIsClosestSoFar )
				{
					closestX = (int)iSelectBuffer[iRecord];
				}
				btxt += QString( "\tX:" ) + QString::number( iSelectBuffer[iRecord] );
				break;

			case 3:
				if ( bIsClosestSoFar )
				{
					closestY = (int)iSelectBuffer[iRecord];
				}
				btxt += QString( ",Y:" ) + QString::number( iSelectBuffer[iRecord] );
				break;

			case 4:
				if ( bIsClosestSoFar )
				{
					closestZ = (int)iSelectBuffer[iRecord];
				}
				btxt += QString( ",Z:" ) + QString::number( iSelectBuffer[iRecord] );
				break;

			case 5:
				if ( bIsClosestSoFar )
				{
					surfaceOffset = (int)iSelectBuffer[iRecord];
				}
				btxt += QString( ", Offset:" ) + QString::number( iSelectBuffer[iRecord] );
				break;

			case 6:
				if ( bIsClosestSoFar && (int)iSelectBuffer[iRecord] != -1 )
				{
					closestSide = (Orientation_t)iSelectBuffer[iRecord];
				}
				break;

			default:
				break;
			}

			++iRecord;
		}

		btxt.append( " }\n" );
	}

	if ( ( bMoveStartCarat || bMoveCurrentCarat ) && m_pickingInfo[selectedSurface].m_bMoveCarat )
	{
		if ( ( ( selectedSurface == RENDER_NAME_MODEL || selectedSurface == RENDER_NAME_GHOST_MODEL ) && m_pPickedItem ) ||
			 ( selectedSurface == RENDER_NAME_NO_MOVE_MODEL && m_pPickedItem &&
			   !g_TestChamber.IsSolid( IntVector3D( closestX, closestY, closestZ ) - g_ivSurfaceNormals[closestSide] ) ) )
		{
			closestX = m_pPickedItem->GetVoxelPos().x();
			closestY = m_pPickedItem->GetVoxelPos().y();
			closestZ = m_pPickedItem->GetVoxelPos().z();
			closestSide = NormalSurface( m_pPickedItem->GetUp() );
		}

		m_flSurfaceOffset = (float)surfaceOffset / 128.0f;
		const CaratData_t &previousStart = g_TestChamber.m_carat.GetStartCarat();
		IntVector3D ivNewPos( closestX, closestY, closestZ );
		if ( bMoveStartCarat || !g_TestChamber.m_carat.IsValid() )
		{
			g_TestChamber.MoveCarat( ivNewPos, closestSide, ivNewPos, closestSide );
		}
		else
		{
			g_TestChamber.MoveCarat( previousStart.m_ivVoxelPos, previousStart.m_planeSide, ivNewPos, closestSide );
		}
	}

	return selectedSurface;
}

//-----------------------------------------------------------------------------
// Purpose: Pick entity/surface render type at a screen point without moving carat
//-----------------------------------------------------------------------------
RenderName_t CQP2EditorViewport::GetFaceIDAtPosition( const QPoint &pos )
{
	static unsigned int iSelectBuffer[1024];

	int iTotalHits = GetPickingInfo( pos, iSelectBuffer, 1024 );
	if ( iTotalHits == 0 )
	{
		return RENDER_NAME_BACKGROUND;
	}

	RenderName_t selectedSurface = RENDER_NAME_NONE;
	QString btxt;
	m_pPickedItem = NULL;
	unsigned int TotalminZ = 0xFFFFFFFF;

	int iRecord = 0;
	for ( int i = 0; i < iTotalHits; ++i )
	{
		btxt.append( "\n\t{" );
		int iFoundNames = (int)iSelectBuffer[iRecord];
		unsigned int minZ = iSelectBuffer[iRecord + 1];

		bool bIsClosestSoFar = false;
		if ( minZ < TotalminZ )
		{
			TotalminZ = minZ;
			bIsClosestSoFar = true;
		}

		iRecord += 3;
		RenderName_t currentRenderName = (RenderName_t)iSelectBuffer[iRecord];
		if ( ( ( currentRenderName >= selectedSurface && m_pickingInfo[currentRenderName].m_bIgnoreDepth ) ||
			   ( bIsClosestSoFar && !m_pickingInfo[selectedSurface].m_bIgnoreDepth ) ) &&
			 currentRenderName != RENDER_NAME_NONE )
		{
			bIsClosestSoFar = true;
			selectedSurface = currentRenderName;
		}

		if ( ( currentRenderName == RENDER_NAME_MODEL ||
			   currentRenderName == RENDER_NAME_GHOST_MODEL ||
			   currentRenderName == RENDER_NAME_NO_MOVE_MODEL ) &&
			 bIsClosestSoFar )
		{
			unsigned int itemID = iSelectBuffer[iRecord + 1];
			CEditorItemBase *pPickedItem = g_ItemManager.GetItemByID( itemID );
			if ( pPickedItem )
			{
				btxt += QString( "\titem:" ) + pPickedItem->m_pItemData->m_strType;
				m_pPickedItem = pPickedItem;
			}
		}

		btxt += QString( "\ttype:" ) + m_pickingInfo[currentRenderName].m_strName;
		iRecord += iFoundNames;
		btxt.append( "\t}" );
	}

	return selectedSurface;
}

//-----------------------------------------------------------------------------
// Purpose: Submit a shaded, textured voxel surface face (or shadow/picking geometry)
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawTexturedSquareXYShaded( Orientation_t side, const IntVector3D &ivPos, float flFrontDistance, CBatchGeometrySurfaceTexture &surfaceBatch, CBatchGeometryQuad &outlineBatch )
{
	IntVector3D ivecX, ivecY;
	GetXYonPlane( side, ivecX, ivecY );

	if ( IsGeometryEnabled( GEOMETRY_SHADOWCASTER ) )
	{
		const QVector3D &vNormal = g_vSurfaceNormals[side];
		QVector3D vFaceCenter = AddCenterVoxelOffset( ivPos.ToQVector3D() ) - vNormal * 0.5f;
		QVector3D vHalfX = ivecX.ToQVector3D() * 0.5f;
		QVector3D vHalfY = ivecY.ToQVector3D() * 0.5f;

		QVector3D vMins = vFaceCenter - vHalfX - vHalfY;
		QVector3D vMaxs = vFaceCenter + vHalfX + vHalfY - vNormal * 0.15f;
		DrawAABB( vMins, vMaxs, QColor( 32, 32 * side, 32, 255 ), 63 );
	}
	else if ( IsGeometryEnabled( GEOMETRY_SELECTION ) )
	{
		IntVector3D ivQuadStart = GetQuadStartPosition( ivecX, ivecY, ivPos, side );
		QVector3D quad[4];
		InitQuad(
			ivecX,
			ivecY,
			(float)ivQuadStart.x(),
			(float)ivQuadStart.y() + 1.0f,
			(float)ivQuadStart.x() + 1.0f,
			(float)ivQuadStart.y(),
			(float)ivQuadStart.z(),
			quad );

		glPushName( side );
		glPushName( ivPos.x() );
		glPushName( ivPos.y() );
		glPushName( ivPos.z() );

		glBegin( GL_QUADS, 1 );
		for ( int i = 0; i < 4; ++i )
		{
			qglVertex( quad[i] );
		}
		glEnd();

		glPopName();
		glPopName();
		glPopName();
		glPopName();
	}
	else
	{
		bool portalable = g_TestChamber.IsPortalableSide( ivPos, side );
		unsigned int nMaterial = 0;
		bool dk = false;
		g_TestChamber.GetMaterial( ivPos, side, nMaterial, dk );

		unsigned int nTextureIndex;
		if ( g_TestChamber.IsGoo( ivPos ) )
		{
			nTextureIndex = m_i4x4NonPortalableTextureIndex;
		}
		else
		{
			nTextureIndex = portalable ? m_iPortalableTextures[nMaterial] : m_iUnportalableTextures[nMaterial];
		}

		const QColor &wallColor = GetWallColor( side, dk );
		const QColor &selWallColor = GetSelectedWallColor( side, dk );
		QColor basecolor = SetSurfaceColor( ivPos, side, selWallColor, wallColor, portalable );
		QColor midcolor = basecolor.lighter( 95 );
		QColor darkercolor = basecolor.lighter( 88 );
		QColor muchdarkercolor = basecolor.lighter( 72 );

		IntVector3D ivQuadStart = GetQuadStartPosition( ivecX, ivecY, ivPos, side );
		QVector3D quad[4];
		InitQuad(
			ivecX,
			ivecY,
			(float)ivQuadStart.x(),
			(float)ivQuadStart.y() + 1.0f,
			(float)ivQuadStart.x() + 1.0f,
			(float)ivQuadStart.y(),
			(float)ivQuadStart.z(),
			quad );

		int sw = 0, se = 0, ne = 0, nw = 0;
		g_TestChamber.GetCachedVertexShading( ivPos, side, sw, se, ne, nw );

		QColor aoLevels[4] = { basecolor, midcolor, darkercolor, muchdarkercolor };
		QColor cSW = aoLevels[sw];
		QColor cSE = aoLevels[se];
		QColor cNE = aoLevels[ne];
		QColor cNW = aoLevels[nw];

		QColor average(
			( cNW.red() + cNE.red() + cSE.red() + cSW.red() ) / 4,
			( cNW.green() + cSW.green() + cSE.green() + cNE.green() ) / 4,
			( cNW.blue() + cSW.blue() + cSE.blue() + cNE.blue() ) / 4,
			( cNW.alpha() + cSW.alpha() + cSE.alpha() + cNE.alpha() ) / 4 );

		QColor colors[5] = { cNW, cSW, cSE, cNE, average };
		float uvs[4][2] =
		{
			{ 0.0f, 0.0f },
			{ 0.0f, 1.0f },
			{ 1.0f, 1.0f },
			{ 1.0f, 0.0f },
		};

		surfaceBatch->Add( quad, colors, &uvs, (int)nTextureIndex );
		DrawOutline( ivPos, side, flFrontDistance, outlineBatch );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render a floating dragged palette item preview under the mouse cursor
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawDisplayListModelScreenSpace( unsigned int iModel, unsigned int iTexture, const QPoint &mousePos )
{
	if ( !IsGeometryEnabled( GEOMETRY_OPAQUE ) || m_hDraggedModel.nRenderModel == 0 )
	{
		return;
	}

	glMatrixMode( GL_MODELVIEW );
	glPushMatrix();

	float flZ = GetZoomRatio() * 50.0f + 15.0f;
	QVector3D vPos = ProjectMousePointToWorld( mousePos, flZ, true );

	glTranslatef( vPos.x(), vPos.y(), vPos.z() + 0.5f );
	glRotatef( -m_MainCamera.flAzimuth, 0.0f, 0.0f, 1.0f );
	glRotatef( 45.0f - m_MainCamera.flInclination, 1.0f, 0.0f, 0.0f );
	glRotatef( m_flDraggedRotation, 0.0f, 0.0f, 1.0f );

	int nAlpha = (int)( m_fCursorBlink * 98.0f + 157.0f );
	qglColor( QColor( 255, 247, 219, nAlpha ) );

	glEnable( GL_TEXTURE_2D );
	glBindTexture( GL_TEXTURE_2D, iTexture );
	glCallList( iModel, 0, 0.0f, false );
	glDisable( GL_TEXTURE_2D );

	glMatrixMode( GL_MODELVIEW );
	glPopMatrix();
	glMatrixMode( GL_VIEW );
}

//-----------------------------------------------------------------------------
// Purpose: Render a 3D display list / studio model with picking names pushed
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawDisplayList( unsigned int list, unsigned int texture, const QColor &color, const QVector3D &vPos, const IntVector3D &ivAngles, unsigned int glRenderName, unsigned int itemID, int nSequence, float flCycle, bool bWireframe )
{
	glMatrixMode( GL_MODELVIEW );
	glPushMatrix();

	QVector3D vCenterPos = AddCenterVoxelOffset( vPos );
	glTranslatef( vCenterPos.x(), vCenterPos.y(), vCenterPos.z() );
	glRotateEulerAngles( ivAngles );

	glEnable( GL_TEXTURE_2D );
	glBindTexture( GL_TEXTURE_2D, texture );
	qglColor( color );

	glLoadName( glRenderName );
	glPushName( itemID );
	glPushName( (unsigned int)(int)vPos.x() );
	glPushName( (unsigned int)(int)vPos.y() );
	glPushName( (unsigned int)(int)vPos.z() );
	glPushName( 0 );
	glPushName( (unsigned int)-1 );

	glCallList( list, nSequence, flCycle, bWireframe );

	glPopName();
	glPopName();
	glPopName();
	glPopName();
	glPopName();
	glPopName();

	glDisable( GL_TEXTURE_2D );
	glMatrixMode( GL_MODELVIEW );
	glPopMatrix();
	glMatrixMode( GL_VIEW );
}

//-----------------------------------------------------------------------------
// Purpose: Render either the selection mesh or render mesh (plus optional wireframe debug)
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawDisplayListModel( ModelHandle_t model, const QColor &color, const QVector3D &vPos, const IntVector3D &ivAngles, unsigned int glRenderName, unsigned int itemID, int nSequence, float flCycle )
{
	if ( IsGeometryEnabled( GEOMETRY_SELECTION ) )
	{
		DrawDisplayList( model.nSelectModel, model.nTexture, color, vPos, ivAngles, glRenderName, itemID, nSequence, flCycle, false );
	}
	else
	{
		if ( IsGeometryEnabled( GEOMETRY_DECORATOR ) && m_bDrawSelectionMeshes )
		{
			DrawDisplayList( model.nSelectModel, model.nTexture, QColor( 255, 0, 0, 255 ), vPos, ivAngles, glRenderName, itemID, nSequence, flCycle, true );
		}
		DrawDisplayList( model.nRenderModel, model.nTexture, color, vPos, ivAngles, glRenderName, itemID, nSequence, flCycle, false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Draw rotation/position/catapult manipulation handles for the selected item
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawHandles( const CEditorItemBase *pItem )
{
	if ( !IsGeometryEnabled( (GeometryTypeFlag_t)( GEOMETRY_TRANSLUCENT | GEOMETRY_GHOST | GEOMETRY_SELECTION ) ) || !pItem )
	{
		return;
	}

	HandleType_t nHandle = pItem->GetHandleType();
	if ( nHandle == HANDLE_NONE )
	{
		return;
	}

	float flCamForwardDotItemUp = QVector3D::dotProduct( m_MainCamera.vForward, pItem->GetUp().ToQVector3D() );
	if ( flCamForwardDotItemUp >= -0.1f && nHandle != HANDLE_CATAPULT )
	{
		return;
	}

	float flSharpAlpha = 1.0f;
	if ( flCamForwardDotItemUp >= -0.15f && nHandle != HANDLE_CATAPULT )
	{
		flSharpAlpha = 1.0f - fabsf( ( flCamForwardDotItemUp - ( -0.15f ) ) / ( -0.15f - ( -0.1f ) ) );
	}

	bool bSelection = IsGeometryEnabled( GEOMETRY_SELECTION );
	bool bGhost = IsGeometryEnabled( GEOMETRY_GHOST );
	bool bMovingPiece = ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK );

	if ( bGhost )
	{
		flSharpAlpha = 0.35f;
	}

	int nRotatingAlpha = bGhost ? 155 : 255;
	int nAlpha = (int)( ( bMovingPiece ? 50.0f : 155.0f ) * flSharpAlpha );
	bool bDrawInvisibleRotationHandles = ( bSelection && g_nOpState == VWPT_ROTATING );
	bool bDrawRotationHandles = ( !bSelection || !bMovingPiece );

	QVector3D vUp = pItem->GetUp().ToQVector3D();
	float flLocalUp = QVector3D::dotProduct( pItem->GetLocalPos(), vUp );
	QVector3D vVerticalOffset = vUp * flLocalUp;
	QVector3D vPickingRenderPos = GetVoxelCenter( pItem->GetVoxelPos() ) + vVerticalOffset;
	QVector3D vPos = pItem->GetVoxelPos().ToQVector3D() + vVerticalOffset;
	IntVector3D ivAngles = pItem->GetAngles();
	QVector3D vFacingOffset = pItem->GetFacingOffset();

	switch ( nHandle )
	{
	case HANDLE_4_DIRECTIONS:
		if ( bDrawInvisibleRotationHandles )
		{
			DrawHandleSelection4Way( vPickingRenderPos, ivAngles );
		}
		else if ( bDrawRotationHandles )
		{
			QColor color( 255, 255, 255, nAlpha );
			if ( g_nOpState == VWPT_ROTATING )
			{
				color = QColor( 255, 250, 250, nRotatingAlpha );
				DrawDisplayListModel( m_hDispListHandle_pos_4way, QColor( 255, 255, 128, nAlpha ), vPos, ivAngles, RENDER_NAME_ITEM_HANDLE, 0, 0, 0.0f );
			}
			QVector3D vBigDotPos = vPos - pItem->GetForward().ToQVector3D() * 0.58f - pItem->GetUp().ToQVector3D() * 0.32f;
			DrawDisplayListModel( m_hDispListHandle_Grip_Arrow, color, vBigDotPos, ivAngles, RENDER_NAME_ITEM_HANDLE, 0, 0, 0.0f );
		}
		break;

	case HANDLE_36_DIRECTIONS:
		if ( bDrawInvisibleRotationHandles )
		{
			DrawHandleSelection36Way( vPickingRenderPos, ivAngles );
		}
		else if ( bDrawRotationHandles )
		{
			IntVector3D ivDisplayAngles = ivAngles + IntVector3D::ApproximateQVector3D_Round( vFacingOffset );
			if ( g_nOpState == VWPT_ROTATING )
			{
				ModelHandle_t hModel = m_bShift ? m_hDispListHandleRotation45 : m_hDispListHandleRotation;
				DrawDisplayListModel( hModel, QColor( 255, 255, 255, nAlpha ), vPos, ivDisplayAngles, RENDER_NAME_ITEM_HANDLE, 0, 0, 0.0f );
			}
			else
			{
				DrawDisplayListModel( m_hDispListHandleRotationgrip, QColor( 255, 255, 255, nAlpha ), vPos, ivDisplayAngles, RENDER_NAME_ITEM_HANDLE, 0, 0, 0.0f );
			}
		}
		break;

	case HANDLE_8_POSITIONS:
		if ( bDrawInvisibleRotationHandles )
		{
			DrawHandleSelection6Way( vPickingRenderPos, ivAngles );
		}
		else if ( bDrawRotationHandles )
		{
			QColor color( 255, 255, 255, nAlpha );
			if ( g_nOpState == VWPT_ROTATING )
			{
				color = QColor( 255, 250, 250, nRotatingAlpha );
				DrawDisplayListModel( m_hDispListHandleRotation6way, QColor( 255, 255, 128, nRotatingAlpha ), vPos, ivAngles, RENDER_NAME_ITEM_HANDLE, 0, 0, 0.0f );
			}
			QVector3D vBigDotPos = ( fabsf( pItem->GetLocalPos().lengthSquared() - 0.015625f ) > 0.01f )
				? ( vPos - pItem->GetForward().ToQVector3D() * 0.35f )
				: vPos;
			DrawDisplayListModel( m_hDispListHandleRotation6waygrip, color, vBigDotPos, ivAngles, RENDER_NAME_ITEM_HANDLE, 0, 0, 0.0f );
		}
		break;

	case HANDLE_6_POSITIONS:
		if ( bDrawInvisibleRotationHandles )
		{
			DrawHandleSelection6Way( vPickingRenderPos, ivAngles );
		}
		else if ( bDrawRotationHandles )
		{
			QColor color( 255, 255, 255, nAlpha );
			if ( g_nOpState == VWPT_ROTATING )
			{
				color = QColor( 255, 250, 250, nRotatingAlpha );
				DrawDisplayListModel( m_hDispListHandleRotation6way, QColor( 255, 255, 128, nRotatingAlpha ), vPos, ivAngles, RENDER_NAME_ITEM_HANDLE, 0, 0, 0.0f );
			}
			QVector3D vBigDotPos = NearEnough( pItem->GetLocalPos(), QVector3D( 0.0f, 0.0f, 0.0f ), 0.01f )
				? vPos
				: ( vPos - pItem->GetForward().ToQVector3D() * 0.4f );
			DrawDisplayListModel( m_hDispListHandleRotation6waygrip, color, vBigDotPos, ivAngles, RENDER_NAME_ITEM_HANDLE, 0, 0, 0.0f );
		}
		break;

	case HANDLE_5_POSITIONS:
		if ( bDrawInvisibleRotationHandles )
		{
			DrawHandleSelection5Way( vPickingRenderPos, ivAngles );
		}
		else if ( bDrawRotationHandles )
		{
			QColor color( 255, 255, 255, nAlpha );
			if ( g_nOpState == VWPT_ROTATING )
			{
				color = QColor( 255, 250, 250, nRotatingAlpha );
				DrawDisplayListModel( m_hDispListHandleRotation5way, QColor( 255, 255, 128, nRotatingAlpha ), vPos, ivAngles, RENDER_NAME_ITEM_HANDLE, 0, 0, 0.0f );
			}
			QVector3D vBigDotPos;
			if ( pItem->GetConfig() == 11 )
			{
				vBigDotPos = vPos - pItem->GetUp().ToQVector3D() * 0.25f;
			}
			else
			{
				vBigDotPos = vPos - pItem->GetForward().ToQVector3D() * 0.5f - pItem->GetUp().ToQVector3D() * 0.25f;
			}
			DrawDisplayListModel( m_hDispListHandle_Grip_Diamond, color, vBigDotPos, ivAngles, RENDER_NAME_ITEM_HANDLE, 0, 0, 0.0f );
		}
		break;

	case HANDLE_CATAPULT:
		{
			CEditorItemBase *pSender = NULL;
			if ( GetConnectionTypeItems( pItem, &pSender, NULL, CONNECTION_CATAPULT_TARGET ) &&
				 !pSender->GetInvalidFlag( INVALID_POSITION_NOT_ALLIGNED ) )
			{
				QVector3D vApex = static_cast< CItemCatapult * >( pSender )->GetCatapultHandlePosition();
				if ( bDrawRotationHandles && IsExtrudableDirection( g_vSurfaceNormals[ORIENTATION_Z_POS] ) )
				{
					vApex -= QVector3D( 0.5f, 0.5f, 0.5f );
					DrawDisplayListModel(
						m_hDispListHandle_Grip_Sphere,
						QColor( 255, 228, 68, nAlpha ),
						vApex,
						IntVector3D( 0, 0, 0 ),
						RENDER_NAME_HANDLE_DIR,
						0,
						0,
						0.0f );
				}
			}
		}
		break;

	default:
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Draw corner resize handles on volume selections
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawSelectionResizeHandles( bool bGhost )
{
	if ( !ShouldDrawCarat() ||
		 g_TestChamber.m_carat.IsSurfaceSelection() ||
		 g_nOpState == VWPT_ROTATING ||
		 g_nOpState == VWPT_EXTRUDING )
	{
		return;
	}

	int alpha = bGhost ? 128 : 255;
	QColor normalColor( 240, 210, 0, alpha );
	QColor selectedColor( 255, 255, 0, alpha );

	QColor minColor = ( m_nHoverRenderType == RENDER_NAME_HANDLE_CARAT_MINS ) ? selectedColor : normalColor;
	QVector3D vMinsHandlePos = g_TestChamber.m_carat.GetMins().ToQVector3D() - QVector3D( 0.5f, 0.5f, 0.5f ) - QVector3D( 0.05f, 0.05f, 0.05f );
	DrawDisplayListModel( m_hDispListHandleSelectionResize, minColor, vMinsHandlePos, IntVector3D(), RENDER_NAME_HANDLE_CARAT_MINS, 0, 0, 0.0f );

	QColor maxColor = ( m_nHoverRenderType == RENDER_NAME_HANDLE_CARAT_MAXS ) ? selectedColor : normalColor;
	QVector3D vMaxsHandlePos = g_TestChamber.m_carat.GetMaxs().ToQVector3D() - QVector3D( 0.5f, 0.5f, 0.5f ) + QVector3D( 1.0f, 1.0f, 1.0f ) + QVector3D( 0.05f, 0.05f, 0.05f );
	DrawDisplayListModel( m_hDispListHandleSelectionResize, maxColor, vMaxsHandlePos, IntVector3D(), RENDER_NAME_HANDLE_CARAT_MAXS, 0, 0, 0.0f );
}

//-----------------------------------------------------------------------------
// Purpose: Draw radial light-to-gray vignette backdrop behind the 3D chamber
//-----------------------------------------------------------------------------
void CQP2EditorViewport::Draw2DBackdropRadial( void )
{
	glMatrixMode( GL_VIEW );
	glPushMatrix();
	glLoadIdentity();
	glTranslatef( 0.0f, 0.0f, -25.0f );

	float aspect = (float)width() / (float)height();
	float r = qMax( 3.7505f, aspect * 3.7505f );

	glDepthMask( false );
	glBegin( GL_TRIANGLES, 36 );

	int a = 0;
	float y = (float)sin( DEG2RAD( (double)a ) ) * r;
	float x = (float)cos( DEG2RAD( (double)a ) ) * r;

	do
	{
		qglColor( QColor( 229, 233, 230, 255 ) );
		glVertex3f( 0.0f, 0.0f, 0.0f );

		qglColor( QColor( 205, 208, 206, 255 ) );
		glVertex3f( x, y, 0.0f );

		a += 10;
		y = sinf( DEG2RAD( (float)a ) ) * r;
		x = cosf( DEG2RAD( (float)a ) ) * r;
		glVertex3f( x, y, 0.0f );
	}
	while ( a < 360 );

	glEnd();
	glDepthMask( true );
	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Project a 3D world point to 2D viewport screen space + camera depth
//-----------------------------------------------------------------------------
QVector3D CQP2EditorViewport::ProjectPointToScreen( const QVector3D &vPos, bool bMainCamera ) const
{
	const Camera_t *pCamera = bMainCamera ? &m_MainCamera : m_pCurrentCamera;
	QVector3D vDelta = vPos - pCamera->vPos;

	float z = QVector3D::dotProduct( vDelta, pCamera->vForward );
	float flInvScale = 1.0f / pCamera->flViewplanePixelScale;
	float x = (float)( width() / 2 ) + ( QVector3D::dotProduct( vDelta, pCamera->vRight ) / z ) * flInvScale;
	float y = (float)( height() / 2 ) - ( QVector3D::dotProduct( vDelta, pCamera->vUp ) / z ) * flInvScale;
	return QVector3D( x, y, z );
}

//-----------------------------------------------------------------------------
// Purpose: Unproject a 2D viewport mouse position to a 3D world point
//-----------------------------------------------------------------------------
QVector3D CQP2EditorViewport::ProjectMousePointToWorld( const QPoint &pos, float zDist, bool bMainCamera )
{
	static unsigned int iSelectBuffer[1024];

	Camera_t *pCamera;
	if ( zDist == 0.0f )
	{
		pCamera = &m_MainCamera;
		int iTotalHits = GetPickingInfo( pos, iSelectBuffer, 1024 );
		if ( iTotalHits == 0 )
		{
			return QVector3D( -1.0f, -1.0f, -1.0f );
		}

		int iRecord = 0;
		unsigned int TotalminZ = 0xFFFFFFFF;
		for ( int i = 0; i < iTotalHits; ++i )
		{
			int iFoundNames = (int)iSelectBuffer[iRecord];
			unsigned int minZ = iSelectBuffer[iRecord + 1];
			if ( minZ < TotalminZ )
			{
				TotalminZ = minZ;
			}
			iRecord += iFoundNames + 3;
		}

		float f = m_MainCamera.flFarZ;
		float n = m_MainCamera.flNearZ;
		double flZ = (double)TotalminZ / (double)0xFFFFFFFF;
		zDist = (float)( -( ( 2.0 * (double)f * (double)n ) / (double)( f - n ) ) /
						 ( ( 2.0 * flZ ) - 1.0 - ( (double)( f + n ) / (double)( f - n ) ) ) );
	}
	else
	{
		pCamera = bMainCamera ? &m_MainCamera : m_pCurrentCamera;
	}

	float x = ( (float)pos.x() - (float)width() * 0.5f ) * pCamera->flViewplanePixelScale * zDist;
	float y = -( (float)pos.y() - (float)height() * 0.5f ) * pCamera->flViewplanePixelScale * zDist;
	return pCamera->vPos + pCamera->vRight * x + pCamera->vUp * y + pCamera->vForward * zDist;
}

//-----------------------------------------------------------------------------
// Purpose: Compute world-space width of one screen pixel at a 3D point
//-----------------------------------------------------------------------------
float CQP2EditorViewport::ComputePixelWidthAtPoint( const QVector3D &vPos, bool bMainCamera )
{
	const Camera_t *pCamera = bMainCamera ? &m_MainCamera : m_pCurrentCamera;
	QVector3D vDelta = vPos - pCamera->vPos;
	return (float)( ( ( (double)vDelta.y() * (double)pCamera->vForward.y() ) +
					  ( (double)vDelta.x() * (double)pCamera->vForward.x() ) +
					  ( (double)vDelta.z() * (double)pCamera->vForward.z() ) ) *
					(double)pCamera->flViewplanePixelScale );
}

//-----------------------------------------------------------------------------
// Purpose: Update camera pivot and recompute camera matrices and frustum
//-----------------------------------------------------------------------------
void Camera_t::MovePivot( const QVector3D &pivot )
{
	vPivot = pivot;
	Update();
}

//-----------------------------------------------------------------------------
// Purpose: Recompute camera view matrix, basis vectors, position, and frustum planes
//-----------------------------------------------------------------------------
void Camera_t::Update( void )
{
	viewMatrix.setToIdentity();
	viewMatrix.translate( 0.0f, 0.0f, -flZoom );
	viewMatrix.rotate( flInclination, 1.0f, 0.0f, 0.0f );
	viewMatrix.rotate( flAzimuth, 0.0f, 1.0f, 0.0f );
	viewMatrix.rotate( -90.0f, 1.0f, 0.0f, 0.0f );
	viewMatrix.translate( -vPivot.x(), -vPivot.y(), -vPivot.z() );

	vRight = viewMatrix.row( 0 ).toVector3D();
	vUp = viewMatrix.row( 1 ).toVector3D();
	vForward = -viewMatrix.row( 2 ).toVector3D();

	QMatrix4x4 invView = viewMatrix.inverted();
	vPos = invView.column( 3 ).toVector3D();

	float flTanHalfFovY = tanf( DEG2RAD( flFovY * 0.5f ) );
	flViewplanePixelScale = ( 2.0f * flTanHalfFovY ) / (float)height;

	QVector3D vDeltaX = vRight * tanf( DEG2RAD( flFovX * 0.5f ) );
	QVector3D vDeltaY = vUp * flTanHalfFovY;

	QVector3D vTR = vPos + vForward + vDeltaX + vDeltaY;
	QVector3D vTL = vPos + vForward - vDeltaX + vDeltaY;
	QVector3D vBL = vPos + vForward - vDeltaX - vDeltaY;
	QVector3D vBR = vPos + vForward + vDeltaX - vDeltaY;

	frustum[FRUSTUM_NEAR_PLANE].vNormal = vForward;
	frustum[FRUSTUM_NEAR_PLANE].vDist = QVector3D::dotProduct( vPos, vForward ) + flNearZ;

	frustum[FRUSTUM_TOP_PLANE].vNormal = QVector3D::crossProduct( vTL - vPos, vTR - vPos );
	frustum[FRUSTUM_TOP_PLANE].vDist = QVector3D::dotProduct( frustum[FRUSTUM_TOP_PLANE].vNormal, vPos );

	frustum[FRUSTUM_LEFT_PLANE].vNormal = QVector3D::crossProduct( vBL - vPos, vTL - vPos );
	frustum[FRUSTUM_LEFT_PLANE].vDist = QVector3D::dotProduct( frustum[FRUSTUM_LEFT_PLANE].vNormal, vPos );

	frustum[FRUSTUM_BOTTOM_PLANE].vNormal = QVector3D::crossProduct( vBR - vPos, vBL - vPos );
	frustum[FRUSTUM_BOTTOM_PLANE].vDist = QVector3D::dotProduct( frustum[FRUSTUM_BOTTOM_PLANE].vNormal, vPos );

	frustum[FRUSTUM_RIGHT_PLANE].vNormal = QVector3D::crossProduct( vTR - vPos, vBR - vPos );
	frustum[FRUSTUM_RIGHT_PLANE].vDist = QVector3D::dotProduct( frustum[FRUSTUM_RIGHT_PLANE].vNormal, vPos );
}

//-----------------------------------------------------------------------------
// Purpose: Update camera parameters and recompute view matrix and frustum
//-----------------------------------------------------------------------------
void Camera_t::Update( const QVector3D &pivot, float zoom, float inclination, float azimuth, float fovX, float fovY, float nearZ, float farZ, int w, int h )
{
	vPivot = pivot;
	flZoom = zoom;
	flInclination = inclination;
	flAzimuth = azimuth;
	flFovX = fovX;
	flFovY = fovY;
	flNearZ = nearZ;
	flFarZ = farZ;
	width = w;
	height = h;
	Update();
}

//-----------------------------------------------------------------------------
// Purpose: Draw wireframe debug visualization of a camera frustum
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawCameraFrustum( Camera_t *pCamera, float flNearZ, float flFarZ, const QColor &colour )
{
	pCamera->Update();

	QVector3D vViewX = pCamera->vRight * tanf( DEG2RAD( pCamera->flFovX * 0.5f ) );
	QVector3D vViewY = pCamera->vUp * tanf( DEG2RAD( pCamera->flFovY * 0.5f ) );

	QVector3D vCorners[8];
	vCorners[0] = pCamera->vPos + ( pCamera->vForward + vViewX + vViewY ) * flNearZ;
	vCorners[1] = pCamera->vPos + ( pCamera->vForward - vViewX + vViewY ) * flNearZ;
	vCorners[2] = pCamera->vPos + ( pCamera->vForward - vViewX - vViewY ) * flNearZ;
	vCorners[3] = pCamera->vPos + ( pCamera->vForward + vViewX - vViewY ) * flNearZ;
	vCorners[4] = pCamera->vPos + ( pCamera->vForward + vViewX + vViewY ) * flFarZ;
	vCorners[5] = pCamera->vPos + ( pCamera->vForward - vViewX + vViewY ) * flFarZ;
	vCorners[6] = pCamera->vPos + ( pCamera->vForward - vViewX - vViewY ) * flFarZ;
	vCorners[7] = pCamera->vPos + ( pCamera->vForward + vViewX - vViewY ) * flFarZ;

	glBeginLines( 12, 2 );
	glDepthFunc( GL_ALWAYS );
	for ( int i = 0; i < 4; ++i )
	{
		int next = ( i + 1 ) % 4;
		DrawLine( vCorners[i], vCorners[next], colour );
		DrawLine( vCorners[i + 4], vCorners[next + 4], colour );
		DrawLine( vCorners[i], vCorners[i + 4], colour );
	}
	glDepthFunc( GL_LESS );
	glEnd();
}

//-----------------------------------------------------------------------------
// Purpose: Update main camera clip planes/FOV and load OpenGL projection & view matrices
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ApplyMainCameraMatrix( void )
{
	QVector3D vChamberSize = g_TestChamber.GetChamberSize().ToQVector3D();
	QVector3D vChamberCentre = vChamberSize * 0.5f;
	float flWorldRadius = vChamberSize.length() * 0.5f;
	float flCamDist = ( m_MainCamera.vPos - vChamberCentre ).length();

	float flNearZ = qMin( ( m_glfZoomFactor * m_glfZoomScale ) / 12.0f, flCamDist - flWorldRadius );
	flNearZ = qMax( flNearZ, 1.0f );
	float flFarZ = ( flCamDist + flWorldRadius ) * 1.5f;

	float flFovX = CalcFovXFromFovY( 20.0f, (float)width() / (float)height() );
	m_MainCamera.Update(
		m_MainCamera.vPivot,
		m_glfZoomFactor * m_glfZoomScale,
		m_glfOrbitInclination,
		m_glfOrbitAzimuth,
		flFovX,
		20.0f,
		flNearZ,
		flFarZ,
		width(),
		height() );

	glMatrixMode( GL_PROJECTION );
	gluPerspective(
		m_MainCamera.flFovY,
		(float)m_MainCamera.width / (float)m_MainCamera.height,
		m_MainCamera.flNearZ,
		m_MainCamera.flFarZ );

	glMatrixMode( GL_VIEW );
	glLoadMatrixd( m_MainCamera.viewMatrix.constData() );
}

//-----------------------------------------------------------------------------
// Purpose: Compute shadow camera parameters and basis for depth shadow map / flashlight
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::GetShadowMapParams( QMatrix4x4 &viewMatrix, QVector3D &vLightOrigin, QVector3D &vRight, QVector3D &vUp, QVector3D &vForward, float &flFOVDegrees, float &flNearZ, float &flFarZ, QColor &colour )
{
	float flZoom = ( m_glfZoomScale * m_glfZoomFactor ) * ShadowTweaks::flZoomScale + ShadowTweaks::flZoomBias;
	float flInclination = m_glfOrbitInclination * ShadowTweaks::flInclScale + ShadowTweaks::flInclBias;
	float flAzimuth = m_glfOrbitAzimuth * ShadowTweaks::flAzScale + ShadowTweaks::flAzBias;

	flNearZ = ShadowTweaks::flNearZoomScale * flZoom;
	flFarZ = ShadowTweaks::flFarZoomScale * flZoom;
	flFOVDegrees = ShadowTweaks::flFov;

	int nShadowMapRes = m_ShadowCamera.width;
	m_ShadowCamera.Update(
		m_MainCamera.vPivot,
		flZoom,
		flInclination,
		flAzimuth,
		flFOVDegrees,
		flFOVDegrees,
		flNearZ,
		flFarZ,
		nShadowMapRes,
		nShadowMapRes );

	viewMatrix = m_ShadowCamera.viewMatrix;
	vLightOrigin = m_ShadowCamera.vPos;
	vRight = m_ShadowCamera.vRight;
	vUp = m_ShadowCamera.vUp;
	vForward = m_ShadowCamera.vForward;
	colour = QColor( 255, 255, 255, 255 );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Load shadow camera projection and view matrices
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ApplyShadowCameraMatrix( void )
{
	QMatrix4x4 viewMatrix;
	QVector3D vShadowOrigin, vShadowRight, vShadowUp, vShadowForward;
	float flFOVDegrees, flNearZ, flFarZ;
	QColor colour;

	GetShadowMapParams( viewMatrix, vShadowOrigin, vShadowRight, vShadowUp, vShadowForward, flFOVDegrees, flNearZ, flFarZ, colour );

	glMatrixMode( GL_PROJECTION );
	gluPerspective(
		m_ShadowCamera.flFovY,
		(float)m_ShadowCamera.width / (float)m_ShadowCamera.height,
		m_ShadowCamera.flNearZ,
		m_ShadowCamera.flFarZ );

	glMatrixMode( GL_VIEW );
	glLoadMatrixd( m_ShadowCamera.viewMatrix.constData() );
}

//-----------------------------------------------------------------------------
// Purpose: Enable or disable shadow map rendering and set its square resolution
//-----------------------------------------------------------------------------
void CQP2EditorViewport::EnableShadowMap( bool bEnable, int nShadowMapRes )
{
	int nRes = bEnable ? nShadowMapRes : 0;
	m_ShadowCamera.width = nRes;
	m_ShadowCamera.height = nRes;
}

//-----------------------------------------------------------------------------
// Purpose: Draw picking sectors for 4-way item rotation handles
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawHandleSelection4Way( const QVector3D &vPos, const IntVector3D &ivAngles )
{
	glPushMatrix();
	glTranslatef( vPos.x(), vPos.y(), vPos.z() );
	glRotateEulerAngles( ivAngles );

	glLoadName( RENDER_NAME_ITEM_HANDLE );
	DrawHandleSelectionQuad( 0.1f, 20.0f, 15.0f, 0.25f, -0.4f, false, 0.0f );

	glPopMatrix();
}


//-----------------------------------------------------------------------------
// Purpose: Draw picking sectors for 5-way item handles
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawHandleSelection5Way( const QVector3D &vPos, const IntVector3D &ivAngles )
{
	glPushMatrix();
	glTranslatef( vPos.x(), vPos.y(), vPos.z() );
	glRotateEulerAngles( ivAngles );

	glLoadName( RENDER_NAME_ITEM_HANDLE );
	DrawHandleSelectionQuad( 0.29f, 20.0f, 15.0f, 0.25f, -0.25f, false, 0.0f );

	glLoadName( RENDER_NAME_DEADZONE );
	DrawHandleSelectionQuad( 0.25f, 0.313f, 0.0f, 0.0f, -0.25f, true, 0.0f );

	glLoadName( RENDER_NAME_CENTER );
	DrawHandleSelectionQuad( 0.0f, 0.25f, 0.0f, 0.0f, -0.25f, false, 0.0f );

	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Draw picking sectors for 6-way item handles
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawHandleSelection6Way( const QVector3D &vPos, const IntVector3D &ivAngles )
{
	glPushMatrix();
	glTranslatef( vPos.x(), vPos.y(), vPos.z() );
	glRotateEulerAngles( ivAngles );

	glLoadName( RENDER_NAME_ITEM_HANDLE );
	DrawHandleSelectionQuad( 0.49f, 20.0f, 5.0f, 0.25f, -0.25f, false, 0.0f );
	DrawHandleSelectionQuad( 0.1f, 0.5f, 5.0f, 1.0f, -0.25f, false, 4.0f );

	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Draw 4-quadrant annular picking geometry for item handles
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawHandleSelectionQuad( const float radiusInner, const float radiusOuter, const float gapinside, const float gapoutside, const float depth, bool dead, const float offset )
{
	float angOutStart = gapoutside - 135.0f;
	float angOutEnd = -135.0f - gapoutside;
	float angInStart = gapinside - 135.0f;
	float angInEnd = -135.0f - gapinside;

	int nIdx = 0;
	int nAngleDeg = 0;
	for ( int a = 0; a < 36; a += 9, ++nIdx, nAngleDeg += 90 )
	{
		if ( dead )
		{
			qglColor( QColor( 128, 0, 0, 255 ) );
		}
		else
		{
			qglColor( QColor( 60 * nIdx, 60 * nIdx, 255 - 60 * nIdx, 255 ) );
			glPushName( (unsigned int)( (double)a + offset ) );
		}

		glBegin( GL_QUADS, 1 );
		float angle = (float)( ( (float)nAngleDeg + angOutStart ) * ( M_PI / 180.0 ) );
		glVertex3f( sinf( angle ) * radiusOuter, cosf( angle ) * radiusOuter, depth );
		angle = (float)( ( (float)nAngleDeg + angInStart ) * ( M_PI / 180.0 ) );
		glVertex3f( sinf( angle ) * radiusInner, cosf( angle ) * radiusInner, depth );
		angle = (float)( ( (float)( nAngleDeg + 90 ) + angInEnd ) * ( M_PI / 180.0 ) );
		glVertex3f( sinf( angle ) * radiusInner, cosf( angle ) * radiusInner, depth );
		angle = (float)( ( (float)( nAngleDeg + 90 ) + angOutEnd ) * ( M_PI / 180.0 ) );
		glVertex3f( sinf( angle ) * radiusOuter, cosf( angle ) * radiusOuter, depth );
		glEnd();

		if ( !dead )
		{
			glPopName();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Draw picking sectors for 36-way (72-step / 8-step shifted) rotation handles
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawHandleSelection36Way( const QVector3D &vPos, const IntVector3D &ivAngles )
{
	glPushMatrix();
	glTranslatef( vPos.x(), vPos.y(), vPos.z() );
	glRotateEulerAngles( ivAngles );

	float fArc = 1.0f;
	int sides = 72;
	glLoadName( RENDER_NAME_ITEM_HANDLE );
	if ( m_bShift )
	{
		sides = 8;
		fArc = 9.0f;
	}

	for ( int a = 0; a < sides; ++a )
	{
		glPushName( (unsigned int)( (int)( (float)a * fArc ) % 72 ) );

		float flStartRad = DEG2RAD( ( (float)a - 0.5f ) * fArc * 5.0f - 90.0f );
		float flEndRad = DEG2RAD( ( (float)a + 0.5f ) * fArc * 5.0f - 90.0f );

		glBegin( GL_TRIANGLES, 1 );
		glVertex3f( sinf( flStartRad ) * 20.0f, cosf( flStartRad ) * 20.0f, -0.25f );
		glVertex3f( 0.0f, 0.0f, -0.25f );
		glVertex3f( sinf( flEndRad ) * 20.0f, cosf( flEndRad ) * 20.0f, -0.25f );
		glEnd();

		glPopName();
	}

	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Draw animated directional extrusion guide rays and ripples for one face
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawExtrusionHintSide( Orientation_t side, IntVector3D ivMins, IntVector3D ivMaxs, const QColor &color )
{
	static float LENGTH = 3.0f;

	const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[side];
	int minDot = IntVector3D::dotProduct( ivMins, ivSurfaceNormal );
	int maxDot = IntVector3D::dotProduct( ivMaxs, ivSurfaceNormal );

	if ( maxDot <= minDot )
	{
		ivMaxs += ivSurfaceNormal * ( minDot - maxDot );
	}
	else
	{
		ivMins += ivSurfaceNormal * ( maxDot - minDot );
	}

	IntVector3D ivecX;
	IntVector3D ivecY;
	IntVector3D ivDiagonal = ivMaxs - ivMins;
	GetXYonPlane( side, ivecX, ivecY );

	QVector3D vHalfX = QVector3D( (float)ivecX.x(), (float)ivecX.y(), (float)ivecX.z() ) * 0.5f * (float)IntVector3D::dotProduct( ivecX, ivDiagonal );
	QVector3D vHalfY = QVector3D( (float)ivecY.x(), (float)ivecY.y(), (float)ivecY.z() ) * 0.5f * (float)IntVector3D::dotProduct( ivecY, ivDiagonal );

	IntVector3D ivSum = ivMins + ivMaxs;
	QVector3D vCentre = QVector3D( (float)ivSum.x(), (float)ivSum.y(), (float)ivSum.z() ) * 0.5f;

	QVector3D vOffsets[4];
	vOffsets[0] = vHalfX + vHalfY;
	vOffsets[1] = ( vHalfX * -1.0f ) + vHalfY;
	vOffsets[2] = ( vHalfX * -1.0f ) + ( vHalfY * -1.0f );
	vOffsets[3] = vHalfX + ( vHalfY * -1.0f );

	float flMinFade = 1.0f;
	float flMaxFade = 0.0f;
	float flFades[4];
	for ( int i = 0; i < 4; ++i )
	{
		QVector3D vDir = vOffsets[i].normalized();
		flFades[i] = ( 1.0f - QVector3D::dotProduct( vDir, m_MainCamera.vForward ) ) * 0.5f;
		flMinFade = qMin( flMinFade, flFades[i] );
		flMaxFade = qMax( flMaxFade, flFades[i] );
	}

	float flFadeRange = flMaxFade - flMinFade;
	for ( int i = 0; i < 4; ++i )
	{
		flFades[i] = qMin( 1.0f, ( ( flFades[i] - flMinFade ) / flFadeRange ) * 2.0f );
	}

	QColor color1 = color;
	QColor color2 = color;
	for ( int i = 0; i < 4; ++i )
	{
		color1.setAlphaF( color.alphaF() * flFades[i] );
		color2.setAlpha( 0 );

		QVector3D vStart = vCentre + vOffsets[i];
		QVector3D vEnd = vStart + g_vSurfaceNormals[side] * LENGTH;
		DrawDottedLine( vStart, vEnd, color1, color2, 3, 10 );
	}

	glBeginLines( 32, 2 );
	float flTime = (float)fmod( g_flCurTime + g_flCurTime, 1.0 );
	for ( int i = 0; i < 8; ++i )
	{
		float flStep = (float)i + flTime;
		float flOffset = flStep * 0.14f;
		float flFade = ( 1.0f - flStep * 0.125f ) * 0.5f;

		for ( int j = 0; j < 4; ++j )
		{
			int nNext = ( j + 1 ) % 4;
			color1.setAlphaF( flFade * flFades[j] * color.alphaF() );
			color2.setAlphaF( flFade * flFades[nNext] * color.alphaF() );

			QVector3D vStart = vCentre + vOffsets[j] + g_vSurfaceNormals[side] * flOffset;
			QVector3D vEnd = vCentre + vOffsets[nNext] + g_vSurfaceNormals[side] * flOffset;
			DrawLine( vStart, vEnd, color1, color2, true );
		}
	}
	glEnd();
}

//-----------------------------------------------------------------------------
// Purpose: Draw dashed bounding trail showing extrusion depth behind moving face
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawExtrusionHintTrail( Orientation_t side, IntVector3D ivMins, IntVector3D ivMaxs, const QColor &color, int nTrails )
{
	const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[side];
	int minDot = IntVector3D::dotProduct( ivMins, ivSurfaceNormal );
	int maxDot = IntVector3D::dotProduct( ivMaxs, ivSurfaceNormal );

	if ( maxDot <= minDot )
	{
		ivMaxs += ivSurfaceNormal * ( minDot - maxDot );
	}
	else
	{
		ivMins += ivSurfaceNormal * ( maxDot - minDot );
	}

	if ( IsPositiveNormal( ivSurfaceNormal ) )
	{
		ivMaxs += ivSurfaceNormal * nTrails;
	}
	else
	{
		ivMins += ivSurfaceNormal * nTrails;
	}

	QVector3D vMins( (float)ivMins.x(), (float)ivMins.y(), (float)ivMins.z() );
	QVector3D vMaxs( (float)ivMaxs.x(), (float)ivMaxs.y(), (float)ivMaxs.z() );
	DrawLineAABB( vMins, vMaxs, color, 0.0f, 3, 10 );
}

//-----------------------------------------------------------------------------
// Purpose: Draw extrusion guides and trails for the active selection
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawExtrusionHint( void )
{
	if ( !IsGeometryEnabled( GEOMETRY_DECORATOR ) || g_nOpState != VWPT_EXTRUDING )
	{
		return;
	}

	glDepthMask( false );

	IntVector3D ivMins = g_TestChamber.m_carat.GetMins();
	IntVector3D ivMaxs = g_TestChamber.m_carat.GetMaxs() + IntVector3D( 1, 1, 1 );
	QColor color( 255, 255, 0, 255 );

	if ( g_TestChamber.m_carat.IsSurfaceSelection() )
	{
		const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[m_nCurrentDraggingDirection];
		if ( IsPositiveNormal( ivSurfaceNormal ) )
		{
			ivMaxs -= ivSurfaceNormal;
		}
		else
		{
			ivMins -= ivSurfaceNormal;
		}

		if ( m_nCurrentExtrude == 0 )
		{
			DrawExtrusionHintSide( m_nCurrentDraggingDirection, ivMins, ivMaxs, color );
			DrawExtrusionHintSide( GetOppositeSide( m_nCurrentDraggingDirection ), ivMins, ivMaxs, color );
		}
		else
		{
			Orientation_t side = ( m_nCurrentExtrude > 0 ) ? m_nCurrentDraggingDirection : GetOppositeSide( m_nCurrentDraggingDirection );
			DrawExtrusionHintSide( side, ivMins, ivMaxs, color );
			DrawExtrusionHintTrail( GetOppositeSide( side ), ivMins, ivMaxs, color, qAbs( m_nCurrentExtrude ) );
		}
	}
	else if ( !m_bCanChangeExtrusionDirection )
	{
		if ( m_nCurrentExtrude == 0 )
		{
			DrawExtrusionHintSide( m_nCurrentDraggingDirection, ivMins, ivMaxs, color );
			DrawExtrusionHintSide( GetOppositeSide( m_nCurrentDraggingDirection ), ivMins, ivMaxs, color );
		}
		else
		{
			Orientation_t side = ( m_nCurrentExtrude > 0 ) ? m_nCurrentDraggingDirection : GetOppositeSide( m_nCurrentDraggingDirection );
			DrawExtrusionHintSide( side, ivMins, ivMaxs, color );
			DrawExtrusionHintTrail( GetOppositeSide( side ), ivMins, ivMaxs, color, qAbs( m_nCurrentExtrude ) );
		}
	}
	else
	{
		QVector3D vProjectedOrigin = ProjectPointToScreen( m_vStartDraggingPos, true );
		vProjectedOrigin.setZ( 0.0f );

		QVector< QVector3D > projectedAxes;
		int nExcludingIndex = GetProjectedExtrusionAxes( vProjectedOrigin, projectedAxes );
		Orientation_t excludedSide = GetExcludedExtrusionSide( projectedAxes, nExcludingIndex );
		bool bExcluded = ( excludedSide != INVALID_ORIENTATION );

		for ( int i = ORIENTATION_X_POS; i < ORIENTATION_COUNT; ++i )
		{
			if ( !bExcluded || ( i != excludedSide && i != ( excludedSide + 3 ) ) )
			{
				DrawExtrusionHintSide( (Orientation_t)i, ivMins, ivMaxs, color );
			}
		}
	}

	glDepthMask( true );
}

//-----------------------------------------------------------------------------
// Purpose: Highlight anchored item voxels that are blocking extrusion
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawExtrusionCollisionHint( void )
{
	if ( !IsGeometryEnabled( GEOMETRY_DECORATOR ) || m_flItemsBlockingExtrusionTimer <= 0.0f || !g_TestChamber.m_carat.IsValid() )
	{
		return;
	}

	glDepthMask( false );
	glDepthFunc( GL_ALWAYS );

	const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[g_TestChamber.m_carat.GetCurrentCarat().m_planeSide];
	const IntVector3D &ivMins = g_TestChamber.m_carat.GetMins();
	const IntVector3D &ivMaxs = g_TestChamber.m_carat.GetMaxs();

	QVector< IntVector3D > blockingVoxels;
	QColor itemBlockingColor( 255, 0, 0, 255 );

	float flAlphaPercent = ( ( cosf( DEG2RAD( (float)( (double)m_flItemsBlockingExtrusionTimer * 2160.0 ) ) ) + 1.0f ) * 0.5f ) * ( m_flItemsBlockingExtrusionTimer * 0.5f );
	itemBlockingColor.setAlphaF( flAlphaPercent * ( 96.0f / 255.0f ) );

	m_flItemsBlockingExtrusionTimer -= (float)g_flDeltaTime;

	if ( g_TestChamber.m_carat.IsSurfaceSelection() )
	{
		QVector< CEditorItemBase * > items;
		g_ItemManager.GetAnchoredItemsInBound( ivMins, ivMaxs, &items );

		for ( int i = 0; i < items.size(); ++i )
		{
			QVector< IntVector3D > anchoredVoxels;
			bool bBlocked = false;
			const CEditorItemFactory::OccupiedVoxelVector *pOccupiedVoxels = items[i]->GetTransformedCollisionVoxels();
			for ( int o = 0; o < pOccupiedVoxels->size(); ++o )
			{
				const CEditorItemFactory::OccupiedVoxel &occupiedVoxel = ( *pOccupiedVoxels )[o];
				if ( occupiedVoxel.IsAnchorPoint() )
				{
					anchoredVoxels.push_back( occupiedVoxel.m_ivPos );
					if ( g_TestChamber.IsSolid( occupiedVoxel.m_ivPos + ivSurfaceNormal ) )
					{
						bBlocked = true;
					}
				}
			}

			if ( bBlocked )
			{
				for ( int c = 0; c < anchoredVoxels.size(); ++c )
				{
					if ( !blockingVoxels.contains( anchoredVoxels[c] ) )
					{
						blockingVoxels.push_back( anchoredVoxels[c] );
					}
				}
			}
		}
	}
	else if ( !m_ivDraggingDirection.isNull() )
	{
		IntVector3D ivDiagonal = ivMaxs - ivMins;
		for ( int o = ORIENTATION_X_POS; o < ORIENTATION_COUNT; ++o )
		{
			const IntVector3D &ivNormal = g_ivSurfaceNormals[o];
			if ( ivNormal == -m_ivDraggingDirection )
			{
				continue;
			}

			bool bIsPositiveNormal = ( o <= ORIENTATION_Z_POS );
			int nOffset = qAbs( IntVector3D::dotProduct( ivDiagonal, ivNormal ) ) + 1;
			IntVector3D ivSurfaceMins = bIsPositiveNormal ? ( ivMins + ivNormal * nOffset ) : ( ivMins + ivNormal );
			IntVector3D ivSurfaceMaxs = bIsPositiveNormal ? ( ivMaxs + ivNormal ) : ( ivMaxs + ivNormal * nOffset );

			bool bSideSurface = ( ivNormal != m_ivDraggingDirection );
			QVector< CEditorItemBase * > items;
			g_ItemManager.GetAnchoredItemsInBound( ivSurfaceMins, ivSurfaceMaxs, &items );

			for ( int i = 0; i < items.size(); ++i )
			{
				CEditorItemBase *pItem = items[i];
				QVector< IntVector3D > anchoredVoxels;
				bool bBlocked = false;

				if ( bSideSurface )
				{
					if ( pItem->GetUp() != ivNormal )
					{
						continue;
					}

					const CEditorItemFactory::OccupiedVoxelVector *pOccupiedVoxels = pItem->GetTransformedCollisionVoxels();
					for ( int c = 0; c < pOccupiedVoxels->size(); ++c )
					{
						const CEditorItemFactory::OccupiedVoxel &occupiedVoxel = ( *pOccupiedVoxels )[c];
						if ( occupiedVoxel.IsAnchorPoint() )
						{
							anchoredVoxels.push_back( occupiedVoxel.m_ivPos );
							if ( IsPointWithinBounds( occupiedVoxel.m_ivPos, ivMins, ivMaxs ) )
							{
								if ( g_TestChamber.IsSolid( occupiedVoxel.m_ivPos + m_ivDraggingDirection ) )
								{
									bBlocked = true;
								}
							}
						}
					}

					if ( bBlocked )
					{
						for ( int c = 0; c < anchoredVoxels.size(); ++c )
						{
							if ( !blockingVoxels.contains( anchoredVoxels[c] ) )
							{
								blockingVoxels.push_back( anchoredVoxels[c] );
							}
						}
					}
				}
				else if ( pItem->GetUp() != ivNormal )
				{
					const CEditorItemFactory::OccupiedVoxelVector *pOccupiedVoxels = pItem->GetTransformedCollisionVoxels();
					for ( int c = 0; c < pOccupiedVoxels->size(); ++c )
					{
						if ( ( *pOccupiedVoxels )[c].IsAnchorPoint() )
						{
							anchoredVoxels.push_back( ( *pOccupiedVoxels )[c].m_ivPos );
						}
					}

					for ( int c = 0; c < anchoredVoxels.size(); ++c )
					{
						if ( !blockingVoxels.contains( anchoredVoxels[c] ) )
						{
							blockingVoxels.push_back( anchoredVoxels[c] );
						}
					}
				}
			}
		}
	}

	for ( int i = 0; i < blockingVoxels.size(); ++i )
	{
		QVector3D vMins( (float)blockingVoxels[i].x() + 0.05f, (float)blockingVoxels[i].y() + 0.05f, (float)blockingVoxels[i].z() + 0.05f );
		QVector3D vMaxs( (float)blockingVoxels[i].x() + 1.0f - 0.05f, (float)blockingVoxels[i].y() + 1.0f - 0.05f, (float)blockingVoxels[i].z() + 1.0f - 0.05f );
		DrawAABB( vMins, vMaxs, itemBlockingColor, 63 );
	}

	glDepthFunc( GL_LESS );
	glDepthMask( true );
}

//-----------------------------------------------------------------------------
// Purpose: Determine whether the selection carat should be drawn in the current pass
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::ShouldDrawCarat( void )
{
	return !g_PuzzleMaker.IsTakingScreenshotASyncNotAutoSave()
		&& g_TestChamber.m_carat.IsValid()
		&& ( IsGeometryEnabled( GEOMETRY_DECORATOR ) || IsGeometryEnabled( GEOMETRY_SELECTION ) )
		&& g_nOpState != VWPT_ROTATING
		&& g_nOpState != VWPT_PRESS_PIECE
		&& g_nOpState != VWPT_PRESS_PIECE_LOCK
		&& g_nOpState != VWPT_PRESS_CONNECTION
		&& CanDragExtrude()
		&& ( !IsGeometryEnabled( GEOMETRY_SELECTION ) || g_nOpState != VWPT_PRESS_SURFACE );
}

//-----------------------------------------------------------------------------
// Purpose: Draw the selection carat (surface, volume, or picking mesh)
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawCarat( void )
{
	if ( ShouldDrawCarat() )
	{
		if ( IsGeometryEnabled( GEOMETRY_SELECTION ) )
		{
			DrawCaratSelectionMesh();
		}
		else if ( g_TestChamber.m_carat.IsSurfaceSelection() )
		{
			DrawCaratSurface();
		}
		else if ( g_nOpState != VWPT_ROTATING )
		{
			DrawCaratVolume();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Draw a surface-mode selection carat highlight
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawCaratSurface( void )
{
	Orientation_t planeSide = g_TestChamber.m_carat.GetCurrentCarat().m_planeSide;
	const QVector3D &vSurfaceNormal = g_vSurfaceNormals[planeSide];

	const IntVector3D &ivMins = g_TestChamber.m_carat.GetMins();
	QVector3D vMins( (float)ivMins.x(), (float)ivMins.y(), (float)ivMins.z() );
	vMins += vSurfaceNormal * 0.001f;

	const IntVector3D &ivMaxs = g_TestChamber.m_carat.GetMaxs();
	QVector3D vMaxs( (float)ivMaxs.x() + 1.0f, (float)ivMaxs.y() + 1.0f, (float)ivMaxs.z() + 1.0f );
	vMaxs += vSurfaceNormal * 0.001f;

	bool bShouldHighlightCarat = ( m_nInputState == INPT_HOVER && m_nHoverRenderType == RENDER_NAME_HANDLE_EXTRUDE );
	int nFactor = bShouldHighlightCarat ? 150 : 100;

	glDepthFunc( GL_ALWAYS );
	DrawFaceHighlight( vMins, vMaxs, QColor( 46, 34, 4, 15 ).lighter( nFactor ), 0.025f, 3, true );
	DrawFaceHighlight( vMins, vMaxs, QColor( 255, 228, 68, 16 ).lighter( nFactor ), -0.03f, 3, false );
	DrawFaceHighlight( vMins, vMaxs, QColor( 255, 228, 68, 16 ).lighter( nFactor ), 0.07f, 3, false );

	glDepthFunc( GL_LESS );
	int alpha = ( g_nOpState != VWPT_EXTRUDING ) ? 215 : 95;
	int width = ( g_nOpState == VWPT_EXTRUDING ) ? 3 : 2;
	DrawFaceHighlight( vMins, vMaxs, QColor( 255, 228, 68, alpha ).lighter( nFactor ), -0.03f, width, false );
	DrawFaceHighlight( vMins, vMaxs, QColor( 255, 228, 68, alpha ).lighter( nFactor ), 0.025f, width, false );

	if ( g_nOpState != VWPT_EXTRUDING )
	{
		DrawLineAABB( vMins, vMaxs, QColor( 255, 228, 68, 15 ).lighter( nFactor ), -0.02f, 1, 0 );
		DrawLineAABB( vMins, vMaxs, QColor( 255, 228, 68, 15 ).lighter( nFactor ), 0.02f, 1, 0 );
		DrawLineAABB( vMins, vMaxs, QColor( 95, 68, 8, 35 ).lighter( nFactor ), 0.0f, 1, 0 );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Draw a 3D volume-mode selection carat bounding box and solid hint
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawCaratVolume( void )
{
	const IntVector3D &ivMins = g_TestChamber.m_carat.GetMins();
	const IntVector3D &ivMaxs = g_TestChamber.m_carat.GetMaxs();

	QVector3D vMins( (float)ivMins.x(), (float)ivMins.y(), (float)ivMins.z() );
	QVector3D vMaxs( (float)ivMaxs.x() + 1.0f, (float)ivMaxs.y() + 1.0f, (float)ivMaxs.z() + 1.0f );

	bool bShouldHighlightCarat = ( m_nInputState == INPT_HOVER && m_nHoverRenderType == RENDER_NAME_HANDLE_EXTRUDE );
	int nFactor = bShouldHighlightCarat ? 150 : 100;

	glDepthMask( false );
	glDepthFunc( GL_ALWAYS );

	DrawLineAABB( vMins, vMaxs, QColor( 255, 228, 68, 25 ).lighter( nFactor ), 0.02f, 2, 0 );
	DrawLineAABB( vMins, vMaxs, QColor( 255, 228, 68, 25 ).lighter( nFactor ), -0.02f, 2, 0 );

	int nStippleSize = qRound( 8.0f - ( ( m_glfZoomScale * m_glfZoomFactor ) / m_glfZoomFactorMax ) * 5.0f );
	DrawLineAABB( vMins, vMaxs, QColor( 46, 34, 4, 55 ).lighter( nFactor ), 0.0f, 2, nStippleSize );

	glDepthFunc( GL_LESS );
	DrawLineAABB( vMins, vMaxs, QColor( 255, 228, 68, 225 ).lighter( nFactor ), -0.03f, 2, 0 );
	DrawLineAABB( vMins, vMaxs, QColor( 255, 228, 68, 220 ).lighter( nFactor ), 0.03f, 2, 0 );
	DrawLineAABB( vMins, vMaxs, QColor( 95, 68, 8, 225 ).lighter( nFactor ), 0.0f, 2, 0 );

	if ( m_bDrawCaratSolidHint )
	{
		QColor color( 58, 56, 56, 128 );
		QColor colors[5] = { color, color, color, color, color };
		CBatchGeometryQuad batch;

		for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
		{
			for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					IntVector3D ivPos( x, y, z );
					for ( int o = ORIENTATION_X_POS; o < ORIENTATION_COUNT; ++o )
					{
						if ( g_TestChamber.IsSolid( ivPos ) && g_TestChamber.IsInSelectionBoundary( ivPos, (Orientation_t)o ) )
						{
							QVector3D quad[4];
							memset( quad, 0, sizeof( quad ) );
							IntVector3D ivecX;
							IntVector3D ivecY;
							GetXYonPlane( (Orientation_t)o, ivecX, ivecY );
							IntVector3D ivQuadStart = GetQuadStartPosition( ivecX, ivecY, ivPos, (Orientation_t)o );
							InitQuad( ivecX, ivecY, (float)ivQuadStart.x(), (float)ivQuadStart.y() + 1.0f, (float)ivQuadStart.x() + 1.0f, (float)ivQuadStart.y(), (float)ivQuadStart.z(), quad );
							batch->Add( quad, colors );
						}
					}
				}
			}
		}
	}

	glDepthMask( true );
}

//-----------------------------------------------------------------------------
// Purpose: Draw selection picking collision bars along the carat perimeter
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawCaratSelectionMesh( void )
{
	if ( g_TestChamber.IsSelectingEverything() )
	{
		return;
	}

	QColor color( 255, 25, 25, 64 );
	Orientation_t side = g_TestChamber.m_carat.GetCurrentCarat().m_planeSide;
	IntVector3D ivMins = g_TestChamber.m_carat.GetMins();
	IntVector3D ivMaxs = g_TestChamber.m_carat.GetMaxs() + IntVector3D( 1, 1, 1 );
	IntVector3D ivDiagonal = ivMaxs - ivMins;

	float t = qBound( 0.0f, ( m_glfZoomFactor - m_glfZoomFactorMin ) / m_glfZoomFactorMax, 1.0f );
	float flExpandingSize = t * 0.1f + 0.05f;

	glPushMatrix();
	glLoadName( RENDER_NAME_HANDLE_EXTRUDE );

	if ( g_TestChamber.m_carat.IsSurfaceSelection() )
	{
		const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[side];
		if ( IsPositiveNormal( ivSurfaceNormal ) )
		{
			ivMaxs -= ivSurfaceNormal;
		}
		else
		{
			ivMins -= ivSurfaceNormal;
		}

		IntVector3D ivVecX;
		IntVector3D ivVecY;
		GetXYonPlane( side, ivVecX, ivVecY );
		ivVecX = GetPositiveNormal( ivVecX );
		ivVecY = GetPositiveNormal( ivVecY );

		IntVector3D ivCorners[4];
		ivCorners[0] = ivMins;
		ivCorners[1] = ivMins + ivVecX * IntVector3D::dotProduct( ivDiagonal, ivVecX );
		ivCorners[2] = ivMaxs;
		ivCorners[3] = ivMins + ivVecY * IntVector3D::dotProduct( ivDiagonal, ivVecY );

		for ( int i = 0; i < 4; ++i )
		{
			const IntVector3D &ivTest2 = ivCorners[( i + 1 ) % 4];
			IntVector3D ivEdgeMaxs = GetMaxs( ivCorners[i], ivTest2 );
			IntVector3D ivEdgeMins = GetMins( ivCorners[i], ivTest2 );

			QVector3D vMaxs( (float)ivEdgeMaxs.x() + flExpandingSize, (float)ivEdgeMaxs.y() + flExpandingSize, (float)ivEdgeMaxs.z() + flExpandingSize );
			QVector3D vMins( (float)ivEdgeMins.x() - flExpandingSize, (float)ivEdgeMins.y() - flExpandingSize, (float)ivEdgeMins.z() - flExpandingSize );
			DrawAABB( vMins, vMaxs, color, 63 );
		}
	}
	else
	{
		IntVector3D ivBottomCorners[4];
		ivBottomCorners[0] = ivMins;
		ivBottomCorners[1] = ivMins + g_ivSurfaceNormals[ORIENTATION_X_POS] * IntVector3D::dotProduct( ivDiagonal, g_ivSurfaceNormals[ORIENTATION_X_POS] );
		ivBottomCorners[2] = ivMaxs - g_ivSurfaceNormals[ORIENTATION_Z_POS] * IntVector3D::dotProduct( ivDiagonal, g_ivSurfaceNormals[ORIENTATION_Z_POS] );
		ivBottomCorners[3] = ivMins + g_ivSurfaceNormals[ORIENTATION_Y_POS] * IntVector3D::dotProduct( ivDiagonal, g_ivSurfaceNormals[ORIENTATION_Y_POS] );

		IntVector3D ivTopCorners[4];
		ivTopCorners[0] = ivMins + g_ivSurfaceNormals[ORIENTATION_Z_POS] * IntVector3D::dotProduct( ivDiagonal, g_ivSurfaceNormals[ORIENTATION_Z_POS] );
		ivTopCorners[1] = ivMaxs - g_ivSurfaceNormals[ORIENTATION_Y_POS] * IntVector3D::dotProduct( ivDiagonal, g_ivSurfaceNormals[ORIENTATION_Y_POS] );
		ivTopCorners[2] = ivMaxs;
		ivTopCorners[3] = ivMaxs - g_ivSurfaceNormals[ORIENTATION_X_POS] * IntVector3D::dotProduct( ivDiagonal, g_ivSurfaceNormals[ORIENTATION_X_POS] );

		for ( int i = 0; i < 4; ++i )
		{
			int nNext = ( i + 1 ) % 4;
			const IntVector3D &ivBottom2 = ivBottomCorners[nNext];
			IntVector3D ivBottomMaxs = GetMaxs( ivBottomCorners[i], ivBottom2 );
			IntVector3D ivBottomMins = GetMins( ivBottomCorners[i], ivBottom2 );
			QVector3D vBottomMaxs( (float)ivBottomMaxs.x() + flExpandingSize, (float)ivBottomMaxs.y() + flExpandingSize, (float)ivBottomMaxs.z() + flExpandingSize );
			QVector3D vBottomMins( (float)ivBottomMins.x() - flExpandingSize, (float)ivBottomMins.y() - flExpandingSize, (float)ivBottomMins.z() - flExpandingSize );
			DrawAABB( vBottomMins, vBottomMaxs, color, 63 );

			const IntVector3D &ivTop2 = ivTopCorners[nNext];
			IntVector3D ivTopMaxs = GetMaxs( ivTopCorners[i], ivTop2 );
			IntVector3D ivTopMins = GetMins( ivTopCorners[i], ivTop2 );
			QVector3D vTopMaxs( (float)ivTopMaxs.x() + flExpandingSize, (float)ivTopMaxs.y() + flExpandingSize, (float)ivTopMaxs.z() + flExpandingSize );
			QVector3D vTopMins( (float)ivTopMins.x() - flExpandingSize, (float)ivTopMins.y() - flExpandingSize, (float)ivTopMins.z() - flExpandingSize );
			DrawAABB( vTopMins, vTopMaxs, color, 63 );

			IntVector3D ivSideMaxs = GetMaxs( ivTopCorners[i], ivBottomCorners[i] );
			IntVector3D ivSideMins = GetMins( ivTopCorners[i], ivBottomCorners[i] );
			QVector3D vSideMaxs( (float)ivSideMaxs.x() + flExpandingSize, (float)ivSideMaxs.y() + flExpandingSize, (float)ivSideMaxs.z() + flExpandingSize );
			QVector3D vSideMins( (float)ivSideMins.x() - flExpandingSize, (float)ivSideMins.y() - flExpandingSize, (float)ivSideMins.z() - flExpandingSize );
			DrawAABB( vSideMins, vSideMaxs, color, 63 );
		}
	}

	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Base Qt event hook
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::event( QEvent *event )
{
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Handle mouse entering the viewport
//-----------------------------------------------------------------------------
void CQP2EditorViewport::enterEvent( QEvent *event )
{
	if ( g_nOpState != VWPT_PLACEITEM_CLICKLOCKED )
	{
		m_hDraggedModel = NullModelHandle;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle mouse leaving the viewport
//-----------------------------------------------------------------------------
void CQP2EditorViewport::leaveEvent( QEvent *event )
{
	m_hDraggedModel = NullModelHandle;
	m_nViewState = VIEW_READY;
}

//-----------------------------------------------------------------------------
// Purpose: Begin dragging a new item from the palette into the chamber
//-----------------------------------------------------------------------------
void CQP2EditorViewport::StartItemDragCreation( int nMouseX, int nMouseY, int nItemDataIndex, int nItemSubType )
{
	m_nCurrentDragItemIndex = nItemDataIndex;
	m_nItemSubTypeBeingPlaced = nItemSubType;
	g_nOpState = VWPT_DRAG_CREATING;
	UpdateItemDragCreation( nMouseX, nMouseY );
	m_bUIHasFocus = false;
}

//-----------------------------------------------------------------------------
// Purpose: Update an active palette item drag
//-----------------------------------------------------------------------------
void CQP2EditorViewport::UpdateItemDragCreation( int nMouseX, int nMouseY )
{
	QPoint mousePos( nMouseX, nMouseY );
	RenderName_t iFace = GetFaceIDAtPositionUpdateCarat( mousePos, true, true );
	UpdateDragSpeed( mousePos );

	if ( iFace == RENDER_NAME_BACKGROUND )
	{
		if ( g_nOpState != VWPT_PRESS_PIECE && g_nOpState != VWPT_PRESS_PIECE_LOCK )
		{
			m_hDraggedModel = g_ItemManager.GetModelHandleFromIndex( m_nCurrentDragItemIndex, m_nItemSubTypeBeingPlaced );
		}
	}
	else if ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK )
	{
		if ( iFace == RENDER_NAME_SURFACE )
		{
			CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
			if ( pSelectedItem )
			{
				const IntVector3D &ivNormal = g_ivSurfaceNormals[g_TestChamber.m_carat.GetCurrentCarat().m_planeSide];
				CMoveObject *pMoveAction = new CMoveObject( pSelectedItem, true );
				QVector3D vLocalPos;
				if ( pSelectedItem->m_pItemData->m_bCanAnchorOnBarriers )
				{
					vLocalPos = QVector3D( (float)ivNormal.x(), (float)ivNormal.y(), (float)ivNormal.z() ) * m_flSurfaceOffset;
				}
				else
				{
					vLocalPos = pSelectedItem->GetLocalPos();
				}

				g_TestChamber.MovePiece( pSelectedItem, g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos, vLocalPos, ivNormal );
				pMoveAction->SetEndData();
				CActionFactory::Get()->AddAction( pMoveAction );
			}
		}
	}
	else
	{
		const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[g_TestChamber.m_carat.GetCurrentCarat().m_planeSide];
		const IntVector3D &ivCurrentCarat = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;
		if ( g_ItemManager.GetFirstItemAt( ivCurrentCarat, ivSurfaceNormal ) == NULL )
		{
			m_hDraggedModel = NullModelHandle;
			CEditorItemBase *pItem = g_ItemManager.CreateItemFromPalette( m_nCurrentDragItemIndex, m_nItemSubTypeBeingPlaced, ivCurrentCarat );
			pItem->SetGroupValidPos( ivCurrentCarat, ivSurfaceNormal );
			CAddObject *pAddObject = new CAddObject( true, pItem );
			g_ItemManager.SetSelectedItem( pItem );
			CActionFactory::Get()->AddAction( pAddObject );
			g_nOpState = VWPT_PRESS_PIECE;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Finalize an item drag creation operation
//-----------------------------------------------------------------------------
void CQP2EditorViewport::CommitItemDragCreation( void )
{
	m_hDraggedModel = NullModelHandle;
	m_nCurrentDragItemIndex = -1;
	m_nItemSubTypeBeingPlaced = -1;

	if ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK )
	{
		g_nOpState = OPRT_READY;
		CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
		if ( pSelectedItem )
		{
			pSelectedItem->OnMoveEnd();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Intersect a mouse screen ray with an arbitrary plane in model space
//-----------------------------------------------------------------------------
QVector3D CQP2EditorViewport::GetMouseOnPlaneModelSpace( const QPoint &vMousePos, const QVector3D &vPointOnPlane, const QVector3D &vPlaneNormal ) const
{
	float aspect = (float)width() / (float)height();
	float flFovX = CalcFovXFromFovY( DEG2RAD( 20.0f ), aspect );
	float dX = ( ( (float)vMousePos.x() * 2.0f ) / (float)width() - 1.0f ) * (float)tan( flFovX * 0.5 );
	float dY = ( ( (float)vMousePos.y() * 2.0f ) / (float)height() - 1.0f ) * (float)tan( DEG2RAD( 20.0f ) * 0.5 );

	QVector3D vRay = m_MainCamera.vForward + m_MainCamera.vRight * dX - m_MainCamera.vUp * dY;
	vRay.normalize();

	QVector3D vDist = vPointOnPlane - m_MainCamera.vPos;
	float flNormalDotMouseVector = QVector3D::dotProduct( vPlaneNormal, vRay );

	QVector3D vResult( 0.0f, 0.0f, 0.0f );
	if ( flNormalDotMouseVector != 0.0f )
	{
		float flT = QVector3D::dotProduct( vPlaneNormal, vDist ) / flNormalDotMouseVector;
		vResult = m_MainCamera.vPos + vRay * flT;
	}

	return vResult;
}

//-----------------------------------------------------------------------------
// Purpose: Find the axis-aligned surface normal most directly facing the camera
//-----------------------------------------------------------------------------
IntVector3D CQP2EditorViewport::GetMostFacingPlaneNormal( void ) const
{
	IntVector3D ivResult;
	float flMin = 1.0f;

	for ( int i = ORIENTATION_X_POS; i < ORIENTATION_COUNT; ++i )
	{
		float flTest = QVector3D::dotProduct( m_MainCamera.vForward, QVector3D( (float)g_ivSurfaceNormals[i].x(), (float)g_ivSurfaceNormals[i].y(), (float)g_ivSurfaceNormals[i].z() ) );
		if ( flTest < flMin )
		{
			flMin = flTest;
			ivResult = g_ivSurfaceNormals[i];
		}
	}

	return ivResult;
}

//-----------------------------------------------------------------------------
// Purpose: Check if an extrusion axis is not too closely aligned with the camera forward vector
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::IsExtrudableDirection( const QVector3D &vDirection ) const
{
	float flDot = qAbs( QVector3D::dotProduct( m_MainCamera.vForward, vDirection ) );
	return flDot < 0.97f;
}

//-----------------------------------------------------------------------------
// Purpose: Project mouse onto a camera-facing plane containing the dragging axis
//-----------------------------------------------------------------------------
QVector3D CQP2EditorViewport::GetDraggingPosition( const QPoint &pos, const QVector3D &vPointOnPlane, const IntVector3D &ivDraggingAxis )
{
	QVector3D vCamera = m_MainCamera.vPos;
	QVector3D vAxis( (float)ivDraggingAxis.x(), (float)ivDraggingAxis.y(), (float)ivDraggingAxis.z() );
	QVector3D v1 = QVector3D::crossProduct( vCamera - vPointOnPlane, vAxis ).normalized();
	QVector3D vPlaneNormal = QVector3D::crossProduct( vAxis, v1 );
	return GetMouseOnPlaneModelSpace( pos, vPointOnPlane, vPlaneNormal );
}

//-----------------------------------------------------------------------------
// Purpose: Sync cached keyboard modifier flags from a Qt input event
//-----------------------------------------------------------------------------
void CQP2EditorViewport::UpdateModifiers( QInputEvent *event )
{
	m_bCtrl = ( event->modifiers() & Qt::ControlModifier ) != 0;
	m_bShift = ( event->modifiers() & Qt::ShiftModifier ) != 0;
	m_bAlt = ( event->modifiers() & Qt::AltModifier ) != 0;
	event->setModifiers( (Qt::KeyboardModifiers)( event->modifiers() | ( m_bMeta ? Qt::MetaModifier : Qt::NoModifier ) ) );
}

//-----------------------------------------------------------------------------
// Purpose: Sync cached keyboard modifier flags including spacebar meta state
//-----------------------------------------------------------------------------
void CQP2EditorViewport::UpdateModifiers_KeyEvent( QKeyEvent *event, bool bKeyPressed )
{
	if ( event->key() == Qt::Key_Space )
	{
		m_bMeta = bKeyPressed;
	}

	UpdateModifiers( event );
}

//-----------------------------------------------------------------------------
// Purpose: Dispatch mouse button press events
//-----------------------------------------------------------------------------
void CQP2EditorViewport::mousePressEvent( QMouseEvent *event )
{
	UpdateModifiers( event );
	m_bUIHasFocus = false;

	if ( ( event->buttons() & Qt::LeftButton ) && g_nOpState != VWPT_PRESS_PIECE_LOCK )
	{
		CActionFactory::Get()->MarkUndoPointNow();
	}

	if ( m_bIsUIShown )
	{
		UI_MouseState_t mouseState;
		GetMouseState( mouseState, event );
		m_bUIHasFocus = m_UI.MousePressEvent( mouseState );
	}

	if ( m_bUIHasFocus )
	{
		m_iSurfacePressed = RENDER_NAME_UI;
	}
	else
	{
		m_clickPressPoint = event->pos();
		m_pDragElapsedTimer->start();
		ZeroKineticMotion();

		if ( event->buttons() & Qt::MidButton )
		{
			MousePressMMB( event );
		}
		else if ( event->buttons() & Qt::RightButton )
		{
			MousePressRMB( event );
		}
		else if ( event->buttons() & Qt::LeftButton )
		{
			MousePressLMB( event );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Dispatch mouse move events
//-----------------------------------------------------------------------------
void CQP2EditorViewport::mouseMoveEvent( QMouseEvent *event )
{
	UpdateModifiers( event );

	if ( m_bDoubleClickedLMB )
	{
		return;
	}

	const QPoint &movePoint = event->pos();

	if ( g_nOpState == VWPT_DRAG_CREATING )
	{
		UpdateItemDragCreation( movePoint.x(), movePoint.y() );
	}

	if ( m_bIsUIShown )
	{
		UI_MouseState_t mouseState;
		GetMouseState( mouseState, event );
		if ( !AnyButtonDown( mouseState ) || m_bUIHasFocus )
		{
			m_UI.MouseMoveEvent( mouseState );
		}
		else
		{
			m_UI.UpdateMousePos( mouseState.m_nX, mouseState.m_nY );
		}
	}

	if ( m_bUIHasFocus )
	{
		return;
	}

	if ( g_nOpState == VWPT_PRESS_SURFACE || g_nOpState == VWPT_PRESS_RMB )
	{
		if ( m_pDragElapsedTimer->elapsed() >= 15 )
		{
			m_pDragElapsedTimer->start();
			GetFaceIDAtPositionUpdateCarat( movePoint, false, true );
		}
		return;
	}

	switch ( g_nOpState )
	{
	case VWPT_PRESS_PIECE:
	case VWPT_PRESS_PIECE_LOCK:
		{
			RenderName_t iFace = GetFaceIDAtPositionUpdateCarat( movePoint, true, true );
			if ( iFace == RENDER_NAME_NONE )
			{
				return;
			}

			CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
			if ( !pSelectedItem )
			{
				return;
			}

			const IntVector3D &ivNormal = g_ivSurfaceNormals[g_TestChamber.m_carat.GetCurrentCarat().m_planeSide];
			CMoveObject *pMoveAction = new CMoveObject( pSelectedItem, true );
			QVector3D vLocalPos;
			if ( pSelectedItem->m_pItemData->m_bCanAnchorOnBarriers )
			{
				vLocalPos = QVector3D( (float)ivNormal.x(), (float)ivNormal.y(), (float)ivNormal.z() ) * m_flSurfaceOffset;
			}
			else
			{
				vLocalPos = pSelectedItem->GetLocalPos();
			}

			g_TestChamber.MovePiece( pSelectedItem, g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos, vLocalPos, ivNormal );
			pMoveAction->SetEndData();
			CActionFactory::Get()->AddAction( pMoveAction );
			return;
		}

	case VWPT_PLACEITEM_CLICKLOCKED:
		{
			RenderName_t d = GetFaceIDAtPositionUpdateCarat( movePoint, true, true );
			if ( d == RENDER_NAME_BACKGROUND || !PlaceItemLandOnSurface() )
			{
				UpdateDragSpeed( movePoint );
			}
			return;
		}

	case VWPT_CREATECONNECTIONPICKTARGET:
		{
			GetFaceIDAtPosition( movePoint );
			m_UI.UpdateConnectionView( m_pPickedItem );
			return;
		}

	case VWPT_ROTATING:
		{
			RenderName_t d = GetFaceIDAtPositionUpdateCarat( movePoint, false, false );
			if ( d == RENDER_NAME_DEADZONE )
			{
				return;
			}

			CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
			if ( !pSelectedItem )
			{
				return;
			}

			if ( pSelectedItem->GetHandleType() == HANDLE_CATAPULT )
			{
				DragCatapultHandle( movePoint );
				return;
			}

			QVector3D vecOldLocalPos = pSelectedItem->GetLocalPos();
			IntVector3D ivOldAngles = pSelectedItem->GetAngles();
			QVector3D vecOldFacingOffset = pSelectedItem->GetFacingOffset();
			CEditorItemFactory::ItemData *pOldItemData = pSelectedItem->m_pItemData;

			CMoveObject *pMoveAction = new CMoveObject( pSelectedItem, true );
			if ( d == RENDER_NAME_CENTER )
			{
				g_TestChamber.SetPieceConfigValue( pSelectedItem, RENDER_NAME_CENTER );
			}
			else
			{
				g_TestChamber.SetPieceConfigValue( pSelectedItem, m_iPieceBeingDraggedRotation );
			}

			QVector3D vecNewLocalPos = pSelectedItem->GetLocalPos();
			IntVector3D ivNewAngles = pSelectedItem->GetAngles();
			QVector3D vecNewFacingOffset = pSelectedItem->GetFacingOffset();
			CEditorItemFactory::ItemData *pNewItemData = pSelectedItem->m_pItemData;

			if ( vecNewLocalPos != vecOldLocalPos
				|| ivNewAngles != ivOldAngles
				|| pNewItemData != pOldItemData
				|| vecNewFacingOffset != vecOldFacingOffset )
			{
				switch ( pSelectedItem->GetHandleType() )
				{
				case HANDLE_4_DIRECTIONS:
					g_ItemManager.EmitSound( SOUND_CONFIG_4_WAY_CHANGED );
					break;
				case HANDLE_36_DIRECTIONS:
					g_ItemManager.EmitSound( SOUND_CONFIG_36_WAY_CHANGED );
					break;
				case HANDLE_8_POSITIONS:
				case HANDLE_6_POSITIONS:
					g_ItemManager.EmitSound( SOUND_CONFIG_8_WAY_CHANGED );
					break;
				case HANDLE_5_POSITIONS:
					g_ItemManager.EmitSound( SOUND_CONFIG_5_WAY_CHANGED );
					break;
				default:
					break;
				}
			}

			pMoveAction->SetEndData();
			CActionFactory::Get()->AddAction( pMoveAction );
			return;
		}

	case VWPT_EXTRUDING:
		{
			if ( CanDragExtrude() )
			{
				DragExtrudeHandle( movePoint );
				if ( !m_ivDraggingDirection.isNull() )
				{
					SetDirectionalCursor( m_ivDraggingDirection );
				}
				return;
			}
			break;
		}

	default:
		break;
	}

	if ( g_nOpState == VWPT_RESIZING_SELECTION )
	{
		DragResizeHandle( movePoint );
	}
	else if ( event->buttons() != Qt::NoButton )
	{
		UpdateDragSpeed( movePoint );
		switch ( g_nOpState )
		{
		case VWPT_PRESS_PAN:
			DragPanUpdate( m_vecLastDragDelta );
			break;

		case VWPT_PRESS_ORBIT:
			if ( m_bPossibleClickBackground )
			{
				QPoint delta = m_clickPressPoint - movePoint;
				if ( qSqrt( qPow( (float)delta.x(), 2.0f ) + qPow( (float)delta.y(), 2.0f ) ) > 3.0f )
				{
					m_bPossibleClickBackground = false;
				}
			}
			DragOrbitUpdate( m_vecLastDragDelta );
			break;

		case VWPT_PRESS_ZOOM:
			DragZoomUpdate( m_vecLastDragDelta );
			break;

		default:
			break;
		}
	}
	else
	{
		UpdateDragSpeed( movePoint );
		m_lastHoverPoint = movePoint;
		Hover( (float)movePoint.x(), (float)movePoint.y(), m_bCtrl );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle mouse double-click events
//-----------------------------------------------------------------------------
void CQP2EditorViewport::mouseDoubleClickEvent( QMouseEvent *event )
{
	UpdateModifiers( event );

	if ( m_bIsUIShown )
	{
		UI_MouseState_t mouseState;
		GetMouseState( mouseState, event );
		m_bUIHasFocus = m_UI.MousePressEvent( mouseState );
	}

	if ( !m_bUIHasFocus && ( event->buttons() & Qt::LeftButton ) )
	{
		m_bDoubleClickedLMB = true;
		if ( m_iSurfacePressed != RENDER_NAME_NONE && m_iSurfacePressed != RENDER_NAME_UI && m_iSurfacePressed != RENDER_NAME_BACKGROUND )
		{
			setCursor( m_vCursors[CURS_ARROW] );
			g_nOpState = VWPT_PRESS_SURFACE;
			m_nInputState = INPT_PRESSING;
			g_TestChamber.OnDoubleClicked();
			g_ItemManager.EmitSound( SOUND_SELECTION_DOUBLE_CLICKED );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Dispatch mouse button release events
//-----------------------------------------------------------------------------
void CQP2EditorViewport::mouseReleaseEvent( QMouseEvent *event )
{
	UpdateModifiers( event );
	m_bUIHasFocus = false;

	if ( m_bIsUIShown )
	{
		UI_MouseState_t mouseState;
		GetMouseState( mouseState, event );
		m_UI.MouseReleaseEvent( mouseState );
	}

	if ( event->button() & Qt::MidButton )
	{
		MouseReleaseMMB( event );
	}
	else if ( event->button() & Qt::RightButton )
	{
		MouseReleaseRMB( event );
	}
	else if ( event->button() & Qt::LeftButton )
	{
		MouseReleaseLMB( event );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Populate a UI_MouseState_t struct from a QMouseEvent
//-----------------------------------------------------------------------------
void CQP2EditorViewport::GetMouseState( UI_MouseState_t &mouseState, QMouseEvent *event )
{
	mouseState.m_nX = event->pos().x();
	mouseState.m_nY = event->pos().y();
	mouseState.m_Buttons[UI_MOUSE_LEFT] = ( event->buttons() & Qt::LeftButton ) != 0;
	mouseState.m_Buttons[UI_MOUSE_RIGHT] = ( event->buttons() & Qt::RightButton ) != 0;
	mouseState.m_Buttons[UI_MOUSE_MID] = ( event->buttons() & Qt::MidButton ) != 0;
}

//-----------------------------------------------------------------------------
// Purpose: Begin panning (if Shift held) or background orbiting
//-----------------------------------------------------------------------------
void CQP2EditorViewport::BeginDragOrOrbit( void )
{
	setCursor( m_vCursors[CURS_ARROW_ORBIT_PRESS] );
	if ( m_bShift )
	{
		DragPanStart();
	}
	else
	{
		DragOrbitStart( true );
		m_bPossibleClickBackground = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle left mouse button press
//-----------------------------------------------------------------------------
void CQP2EditorViewport::MousePressLMB( QMouseEvent *event )
{
	m_bDoubleClickedLMB = false;

	ViewportBorderControls_t bord = m_UI.GetActiveBorderControl( m_clickPressPoint.x(), m_clickPressPoint.y() );
	switch ( bord )
	{
	case BORD_ORBIT:
		DragOrbitStart( false );
		return;

	case BORD_PAN:
		DragPanStart();
		return;

	case BORD_ZOOM:
		DragZoomStart();
		return;

	default:
		break;
	}

	if ( g_nOpState == VWPT_CREATECONNECTIONPICKTARGET )
	{
		CreateConnectionPickTargetEnd( event->pos() );
		return;
	}

	if ( g_nOpState == VWPT_PRESS_PIECE_LOCK )
	{
		return;
	}

	bool bCopy = m_bCtrl;
	RenderName_t iPressedFace = GetFaceIDAtPosition( event->pos() );

	if ( m_bMeta && CanDragExtrude() )
	{
		DragExtrudeHandleStart( event->pos() );
		m_iSurfacePressed = iPressedFace;
		return;
	}

	if ( iPressedFace == RENDER_NAME_NO_MOVE_MODEL )
	{
		iPressedFace = GetFaceIDAtPositionUpdateCarat( event->pos(), true, true );
		g_ItemManager.SetSelectedItem( m_pPickedItem );
		g_nOpState = OPRT_READY;
		m_iSurfacePressed = iPressedFace;
		return;
	}

	if ( !m_bShift && ( iPressedFace == RENDER_NAME_MODEL || iPressedFace == RENDER_NAME_GHOST_MODEL ) )
	{
		iPressedFace = GetFaceIDAtPositionUpdateCarat( event->pos(), true, true );
		g_ItemManager.SetSelectedItem( m_pPickedItem );
		m_pPickedItem->GetVoxelPos();
		if ( bCopy && m_pPickedItem->m_pItemData->m_bCopyable )
		{
			CEditorItemBase *pCopy = g_ItemManager.CopyItem( m_pPickedItem );
			g_ItemManager.SetSelectedItem( pCopy );
			pCopy->OnMoveStart();
			m_bMoveRevisedToCopy = true;
		}
		setCursor( m_vCursors[CURS_ARROW_MOVE_PRESS] );
		m_pPickedItem->OnMoveStart();
		g_nOpState = VWPT_PRESS_PIECE;
		m_iSurfacePressed = iPressedFace;
		return;
	}

	switch ( iPressedFace )
	{
	case RENDER_NAME_BACKGROUND:
		BeginDragOrOrbit();
		break;

	case RENDER_NAME_HANDLE_EXTRUDE:
		if ( CanDragExtrude() )
		{
			DragExtrudeHandleStart( event->pos() );
			break;
		}
		// Fall through if extrusion is not allowed

	default:
		if ( g_nOpState == VWPT_PLACEITEM_CLICKLOCKED )
		{
			BeginDragOrOrbit();
		}
		else if ( iPressedFace != RENDER_NAME_UI )
		{
			iPressedFace = GetFaceIDAtPositionUpdateCarat( event->pos(), !m_bShift, true );
			g_ItemManager.SelectItemsInCarat();
			g_nOpState = VWPT_PRESS_SURFACE;
			setCursor( m_vCursors[CURS_ARROW_SELECTING] );
			if ( !m_bShift )
			{
				m_viSelectedFaces.clear();
			}
			m_viSelectedFaces.push_back( iPressedFace );
			g_ItemManager.EmitSound( SOUND_SELECTION_PICKED );
		}
		break;

	case RENDER_NAME_HANDLE_CARAT_MINS:
	case RENDER_NAME_HANDLE_CARAT_MAXS:
		DragResizeHandleStart( iPressedFace );
		break;

	case RENDER_NAME_ITEM_HANDLE:
	case RENDER_NAME_HANDLE_DIR:
		{
			m_nInputState = INPT_PRESSING;
			g_nOpState = VWPT_ROTATING;
			m_viSelectedFaces.clear();
			m_viSelectedFaces.push_back( iPressedFace );

			CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
			if ( pItem )
			{
				if ( !g_TestChamber.IsSolid( pItem->GetVoxelPos() - pItem->GetUp() ) )
				{
					ClearCarat();
				}
				pItem->OnMoveStart();

				CEditorItemBase *pSender = NULL;
				if ( GetConnectionTypeItems( pItem, &pSender, NULL, CONNECTION_CATAPULT_TARGET ) )
				{
					m_vStartDraggingPos = static_cast< CItemCatapult * >( pSender )->GetCatapultHandlePosition();
				}
			}
		}
		break;
	}

	m_iSurfacePressed = iPressedFace;
}


//-----------------------------------------------------------------------------
// Purpose: Handle left mouse button release
//-----------------------------------------------------------------------------
void CQP2EditorViewport::MouseReleaseLMB( QMouseEvent *event )
{
	CActionFactory::Get()->MarkUndoPointAtFrameEnd();

	if ( g_nOpState == OPRT_READY )
	{
		return;
	}

	if ( g_nOpState == VWPT_PRESS_SURFACE )
	{
		g_ItemManager.SelectItemsInCarat();
		if ( !m_bDoubleClickedLMB )
		{
			if ( !g_TestChamber.m_carat.IsSurfaceSelection() || g_TestChamber.m_carat.GetMins() != g_TestChamber.m_carat.GetMaxs() )
			{
				g_ItemManager.EmitSound( SOUND_SELECTION_PICKED );
			}
		}
		g_nOpState = OPRT_READY;
	}
	else if ( g_nOpState == VWPT_EXTRUDING )
	{
		m_ivDraggingDirection = IntVector3D( 0, 0, 0 );
		g_nOpState = OPRT_READY;
	}
	else if ( g_nOpState == VWPT_RESIZING_SELECTION )
	{
		if ( ( m_iSurfacePressed == RENDER_NAME_HANDLE_CARAT_MINS && g_TestChamber.m_carat.GetMins() == m_previousCaratState.GetMins() )
			|| ( m_iSurfacePressed == RENDER_NAME_HANDLE_CARAT_MAXS && g_TestChamber.m_carat.GetMaxs() == m_previousCaratState.GetMaxs() ) )
		{
			g_TestChamber.m_carat = m_previousCaratState;
			g_nOpState = OPRT_READY;
		}
		else
		{
			CaratData_t startCarat = g_TestChamber.m_carat.GetStartCarat();
			CaratData_t currentCarat = g_TestChamber.m_carat.GetCurrentCarat();
			g_TestChamber.m_carat = m_previousCaratState;
			g_TestChamber.MoveCarat( startCarat.m_ivVoxelPos, startCarat.m_planeSide, currentCarat.m_ivVoxelPos, currentCarat.m_planeSide );
			g_ItemManager.SelectItemsInCarat();
			g_nOpState = OPRT_READY;
		}
	}
	else
	{
		if ( g_nOpState == VWPT_DRAG_CREATING )
		{
			g_nOpState = OPRT_READY;
			CommitItemDragCreation();
		}

		if ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK || g_nOpState == VWPT_ROTATING )
		{
			g_nOpState = OPRT_READY;
			m_bMoveRevisedToCopy = false;
			CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
			if ( pSelectedItem )
			{
				pSelectedItem->OnMoveEnd();
			}
			g_ItemManager.ItemsNeedUpdating();
			m_bItemDuplication = false;
		}
	}

	if ( !InitKineticFlick() && !m_bDoubleClickedLMB )
	{
		QVector2D vecDelta( (float)( m_clickPressPoint.x() - event->pos().x() ), (float)( m_clickPressPoint.y() - event->pos().y() ) );
		if ( vecDelta.length() < 7.0f
			&& GetFaceIDAtPosition( event->pos() ) == RENDER_NAME_BACKGROUND
			&& m_bPossibleClickBackground )
		{
			m_bPossibleClickBackground = false;
			ClearSelection();
		}
	}

	Hover( (float)event->pos().x(), (float)event->pos().y(), m_bCtrl );
	ClearSelectionIfFloatingItem();
	m_bDoubleClickedLMB = false;
}

//-----------------------------------------------------------------------------
// Purpose: Clear the surface carat if the selected item is floating off a wall
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ClearSelectionIfFloatingItem( void )
{
	CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
	if ( g_TestChamber.m_carat.IsSurfaceSelection() && pSelectedItem )
	{
		if ( !g_TestChamber.IsSolid( pSelectedItem->GetVoxelPos() - pSelectedItem->GetUp() ) )
		{
			const CaratData_t &cur = g_TestChamber.m_carat.GetCurrentCarat();
			const CaratData_t &start = g_TestChamber.m_carat.GetStartCarat();
			if ( !g_TestChamber.IsSolid( cur.m_ivVoxelPos - g_ivSurfaceNormals[cur.m_planeSide] )
				|| !g_TestChamber.IsSolid( start.m_ivVoxelPos - g_ivSurfaceNormals[start.m_planeSide] ) )
			{
				ClearCarat();
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Invalidate the selection carat by moving it out of bounds
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ClearCarat( void )
{
	IntVector3D ivNewPos( -INT_MAX, -INT_MAX, -INT_MAX );
	Orientation_t newPlaneSide = g_TestChamber.m_carat.GetCurrentCarat().m_planeSide;
	g_TestChamber.MoveCarat( ivNewPos, newPlaneSide, ivNewPos, newPlaneSide );
}

//-----------------------------------------------------------------------------
// Purpose: Clear carat and item selection; returns whether carat was in bounds
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::ClearSelection( void )
{
	bool bCaratWasInBounds = g_TestChamber.IsPositionInBound( g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos );
	ClearCarat();
	g_ItemManager.SelectItemsInCarat();
	return bCaratWasInBounds;
}

//-----------------------------------------------------------------------------
// Purpose: Dismiss any open context/UI menus
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::CloseMenus( void )
{
	m_bShouldShowContextMenu = false;
	return g_pUIManager->DisableMenus();
}

//-----------------------------------------------------------------------------
// Purpose: Cancel pending operations, close menus, and clear selection
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::CancelCurrentAction( void )
{
	bool bCanceledAction = CancelPendingActions();
	bCanceledAction = CloseMenus() || bCanceledAction;
	bCanceledAction |= ClearSelection();
	return bCanceledAction;
}

//-----------------------------------------------------------------------------
// Purpose: Abort pending undoable actions and reset transient operation states
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::CancelPendingActions( void )
{
	bool bCanceledAction = false;
	if ( CActionFactory::Get()->AbortPending() )
	{
		bCanceledAction = true;
		g_ItemManager.ItemsNeedUpdating();
	}

	if ( g_nOpState == VWPT_CREATECONNECTIONPICKTARGET )
	{
		g_ItemManager.EndConnectingItems( m_pGamePieceConnectStart, NULL );
		m_UI.EndConnectionView();
		bCanceledAction = true;
	}

	if ( g_nOpState == VWPT_PLACEITEM_CLICKLOCKED || g_nOpState == VWPT_DRAG_CREATING )
	{
		m_hDraggedModel = NullModelHandle;
		g_nOpState = OPRT_READY;
		return true;
	}

	g_nOpState = OPRT_READY;
	return bCanceledAction;
}

//-----------------------------------------------------------------------------
// Purpose: Handle middle mouse button press (cancel active op or orbit/pan)
//-----------------------------------------------------------------------------
void CQP2EditorViewport::MousePressMMB( QMouseEvent *__formal )
{
	switch ( g_nOpState )
	{
	case VWPT_CREATECONNECTIONPICKSOURCE:
	case VWPT_CREATECONNECTIONPICKTARGET:
	case VWPT_ROTATING:
	case VWPT_EXTRUDING:
	case VWPT_PRESS_PIECE:
	case VWPT_PRESS_PIECE_LOCK:
	case VWPT_PRESS_CONNECTOR:
	case VWPT_PRESS_CONNECTION:
		CancelCurrentAction();
		break;

	default:
		if ( m_bShift )
		{
			DragPanStart();
		}
		else
		{
			DragOrbitStart( true );
		}
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle middle mouse button release
//-----------------------------------------------------------------------------
void CQP2EditorViewport::MouseReleaseMMB( QMouseEvent *event )
{
	if ( g_nOpState != OPRT_READY )
	{
		InitKineticFlick();
		Hover( (float)event->pos().x(), (float)event->pos().y(), m_bCtrl );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle right mouse button press (cancel active op or start pan)
//-----------------------------------------------------------------------------
void CQP2EditorViewport::MousePressRMB( QMouseEvent *event )
{
	switch ( g_nOpState )
	{
	case VWPT_CREATECONNECTIONPICKSOURCE:
	case VWPT_CREATECONNECTIONPICKTARGET:
	case VWPT_ROTATING:
	case VWPT_EXTRUDING:
	case VWPT_PRESS_PIECE:
	case VWPT_PRESS_PIECE_LOCK:
	case VWPT_PRESS_CONNECTOR:
	case VWPT_PRESS_CONNECTION:
		CancelCurrentAction();
		break;

	default:
		CActionFactory::Get()->MarkUndoPointNow();
		m_clickPressPoint = event->pos();
		DragPanStart();
		m_bPossibleClickBackground = true;
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle right mouse button release (context menu or end pan)
//-----------------------------------------------------------------------------
void CQP2EditorViewport::MouseReleaseRMB( QMouseEvent *event )
{
	if ( g_nOpState == OPRT_READY )
	{
		return;
	}

	RenderName_t iPressedElement = GetFaceIDAtPosition( event->pos() );
	IntVector3D ivOldCurrentCarat = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;
	IntVector3D ivOldStartCarat = g_TestChamber.m_carat.GetStartCarat().m_ivVoxelPos;
	IntVector3D ivOldMins = g_TestChamber.m_carat.GetMins();
	IntVector3D ivOldMaxs = g_TestChamber.m_carat.GetMaxs();
	Orientation_t oldCurrentSide = g_TestChamber.m_carat.GetCurrentCarat().m_planeSide;
	Orientation_t oldStartSide = g_TestChamber.m_carat.GetStartCarat().m_planeSide;
	bool bOldCaratWasSurfaceSelection = g_TestChamber.m_carat.IsSurfaceSelection();

	QVector2D clickDelta( (float)( m_clickPressPoint.x() - event->pos().x() ), (float)( m_clickPressPoint.y() - event->pos().y() ) );
	if ( InitKineticFlick() || clickDelta.length() > 7.0f )
	{
		m_bShouldShowContextMenu = false;
		return;
	}

	m_bShouldShowContextMenu = true;
	if ( g_nOpState == VWPT_PLACEITEM_CLICKLOCKED || g_nOpState == VWPT_DRAG_CREATING )
	{
		CancelCurrentAction();
	}

	if ( iPressedElement == RENDER_NAME_BACKGROUND && m_bPossibleClickBackground )
	{
		m_bPossibleClickBackground = false;
		m_bShowBackgroundContextMenu = true;
		ClearSelectionIfFloatingItem();
		return;
	}

	m_bShowBackgroundContextMenu = false;
	bool bClickInsideSelection = false;
	RenderName_t iPickedFace = GetFaceIDAtPositionUpdateCarat( event->pos(), true, true );
	IntVector3D ivNewCurrentCarat = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;

	if ( IsPointWithinBounds( ivNewCurrentCarat, ivOldMins, ivOldMaxs ) )
	{
		bClickInsideSelection = true;
	}
	else if ( !bOldCaratWasSurfaceSelection
		&& IsPointWithinBounds( ivNewCurrentCarat, ivOldMins - IntVector3D( 1, 1, 1 ), ivOldMaxs + IntVector3D( 1, 1, 1 ) ) )
	{
		Orientation_t Pickedside = g_TestChamber.m_carat.GetCurrentCarat().m_planeSide;
		IntVector3D ivTestCaratpos = ivNewCurrentCarat - g_ivSurfaceNormals[Pickedside];
		if ( IsPointWithinBounds( ivTestCaratpos, ivOldMins, ivOldMaxs ) )
		{
			bClickInsideSelection = true;
		}
	}

	switch ( iPickedFace )
	{
	case RENDER_NAME_MODEL:
	case RENDER_NAME_NO_MOVE_MODEL:
		g_ItemManager.SetSelectedItem( m_pPickedItem );
		break;

	case RENDER_NAME_SURFACE:
		if ( !g_TestChamber.IsAtCurrentCarat( g_TestChamber.m_carat.GetStartCarat().m_ivVoxelPos ) )
		{
			break;
		}
		// Fall through to select items in carat

	case RENDER_NAME_HANDLE_EXTRUDE:
		g_ItemManager.SelectItemsInCarat();
		break;

	default:
		break;
	}

	if ( bClickInsideSelection )
	{
		g_TestChamber.MoveCarat( ivOldStartCarat, oldStartSide, ivOldCurrentCarat, oldCurrentSide );
		g_nOpState = OPRT_READY;
	}
	else
	{
		ClearSelectionIfFloatingItem();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle Qt context menu event
//-----------------------------------------------------------------------------
void CQP2EditorViewport::contextMenuEvent( QContextMenuEvent *event )
{
	KeyAction_OpenContextMenu();
}

//-----------------------------------------------------------------------------
// Purpose: Open context menu for hovered/selected item or background
//-----------------------------------------------------------------------------
void CQP2EditorViewport::KeyAction_OpenContextMenu( void )
{
	if ( m_bShouldShowContextMenu && m_bIsUIShown )
	{
		if ( g_nOpState == VWPT_PLACEITEM_CLICKLOCKED || g_nOpState == VWPT_PRESS_PIECE_LOCK )
		{
			CancelCurrentAction();
		}

		CEditorItemBase *pContextItem = m_pPickedItem;
		if ( !pContextItem )
		{
			pContextItem = g_ItemManager.GetSelectedItem();
		}

		g_pUIManager->ShowContextMenu( pContextItem, m_bShowBackgroundContextMenu );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle mouse wheel zooming with optional zoom-to-mouse panning
//-----------------------------------------------------------------------------
void CQP2EditorViewport::wheelEvent( QWheelEvent *event )
{
	UpdateModifiers( event );

	if ( g_nOpState == VWPT_PRESS_ORBIT || g_nOpState == VWPT_PRESS_PAN )
	{
		return;
	}

	float flIncrement = qBound( -1.0f, (float)event->delta() * ( 1.0f / 120.0f ), 1.0f );
	float flOldZoomFactor = m_glfZoomFactor;

	static float flZoomScale = 0.85f;
	float flNewZoomFactor = powf( flZoomScale, flIncrement ) * flOldZoomFactor;
	m_glfZoomFactor = flNewZoomFactor;
	ConstrainZoom();

	m_UI.GetBorderControls()->SetZoomed();

	static QPoint m_LastZoomPos( 0, 0 );
	static bool s_bShouldZoomToMouse = false;
	static float flCursorMoveThreshold = 20.0f;

	if ( m_nZoomToMouseMode == 1 )
	{
		float flDXCursor = (float)( event->pos().x() - m_LastZoomPos.x() );
		float flDYCursor = (float)( event->pos().y() - m_LastZoomPos.y() );
		if ( qSqrt( flDYCursor * flDYCursor + flDXCursor * flDXCursor ) >= flCursorMoveThreshold )
		{
			s_bShouldZoomToMouse = ( flIncrement > 0.0f );
		}
		m_LastZoomPos = event->pos();
	}
	else
	{
		s_bShouldZoomToMouse = ( m_nZoomToMouseMode != 0 );
	}

	if ( s_bShouldZoomToMouse != m_bCtrl )
	{
		float flZoomDelta = flNewZoomFactor - flOldZoomFactor;
		float flTruncation = qAbs( ( m_glfZoomFactor - flOldZoomFactor ) / flZoomDelta );
		float flDX = ( (float)event->pos().x() - (float)width() * 0.5f ) * ( flTruncation * flZoomDelta ) * m_MainCamera.flViewplanePixelScale;
		float flDY = ( (float)event->pos().y() - (float)height() * 0.5f ) * ( flTruncation * flZoomDelta ) * m_MainCamera.flViewplanePixelScale;
		Pan( flDX, flDY );
	}

	ConstrainPan();
}

//-----------------------------------------------------------------------------
// Purpose: Handle keyboard press events
//-----------------------------------------------------------------------------
void CQP2EditorViewport::keyPressEvent( QKeyEvent *event )
{
	bool m_bCtrlPrevious = m_bCtrl;
	bool bCopyCursor = false;

	UpdateModifiers_KeyEvent( event, true );

	if ( ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK )
		&& !m_bCtrlPrevious
		&& m_bCtrl
		&& !m_bShift
		&& !m_bAlt )
	{
		if ( m_bMoveRevisedToCopy )
		{
			if ( !m_bItemStamped )
			{
				ReviseItemCopyInProgressToStampCopy();
				bCopyCursor = true;
			}
		}
		else
		{
			ReviseItemMoveInProgressToCopy();
			bCopyCursor = true;
		}
	}

	KeyAction_t keyAction = KeyBindings_GetKeyActionForKey( event->key(), event->modifiers() );
	if ( keyAction != KEYACTION_NONE )
	{
		ExecuteKeyAction( keyAction );
	}
	else
	{
		Hover( (float)m_lastHoverPoint.x(), (float)m_lastHoverPoint.y(), m_bCtrl );
	}

	if ( bCopyCursor )
	{
		setCursor( m_vCursors[CURS_ARROW_PLUS] );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Dispatch a bound KeyAction_t command
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ExecuteKeyAction( KeyAction_t action )
{
	CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
	if ( !pSelectedItem || pSelectedItem->IsDroppedIn() )
	{
		CActionFactory::Get()->MarkUndoPointNow();
		CActionFactory::Get()->MarkUndoPointAtFrameEnd();
	}

	switch ( action )
	{
	case KEYACTION_FILE_SAVE:
		KeyAction_FileSave();
		break;

	case KEYACTION_FILE_SAVE_AS:
		KeyAction_FileSaveAs();
		break;

	case KEYACTION_FILE_OPEN:
		KeyAction_FileOpen();
		break;

	case KEYACTION_FILE_NEW:
		KeyAction_FileNew();
		break;

	case KEYACTION_PREVIEW:
		KeyAction_FilePreview();
		break;

	case KEYACTION_EXPORT_AGAIN:
		KeyAction_FileExport();
		break;

	case KEYACTION_QUIT:
		KeyAction_Quit( PUZZLEMAKER_QUIT_TO_MAINMENU );
		break;

	case KEYACTION_UNDO:
		UndoActions();
		break;

	case KEYACTION_REDO:
		RedoActions();
		break;

	case KEYACTION_SELECT_ALL:
		g_TestChamber.SetSelectionAllVolume();
		break;

	case KEYACTION_CANCEL_CURRENT_ACTION:
		CancelCurrentAction();
		break;

	case KEYACTION_GAME_VIEW:
		KeyAction_GameView();
		break;

	case KEYACTION_CONTEXT_MENU:
		KeyAction_OpenContextMenu();
		break;

	case KEYACTION_MAKE_SOLID:
		SelectionSolid();
		break;

	case KEYACTION_MAKE_VOID:
		SelectionVoid();
		break;

	case KEYACTION_PORTALABLE_TOGGLE:
		SetSelectionPortalableToggle( m_bAlt );
		break;

	case KEYACTION_PORTALABLE_INVERT:
		SetSelectionPortalableToggle( true );
		break;

	case KEYACTION_PORTALABLE_TRUE:
		SetSelectionPortalable( true );
		break;

	case KEYACTION_PORTALABLE_FALSE:
		SetSelectionPortalable( false );
		break;

	case KEYACTION_DELETE_SELECTED_ITEMS:
		DeleteItemsInSelection();
		break;

	case KEYACTION_CONNECT_SELECTED_TO:
		ConnectSelectedTo();
		break;

	case KEYACTION_CURSOR_LEFT:
		NudgeCaratLeft( m_bShift, m_bAlt );
		break;

	case KEYACTION_CURSOR_RIGHT:
		NudgeCaratRight( m_bShift, m_bAlt );
		break;

	case KEYACTION_CURSOR_UP:
		if ( m_bNudgeScreenspaceEnabled )
		{
			NudgeCaratTop( m_bShift, m_bAlt );
		}
		else
		{
			NudgeCursorUpAlongFloor( m_bShift );
		}
		break;

	case KEYACTION_CURSOR_DOWN:
		if ( m_bNudgeScreenspaceEnabled )
		{
			NudgeCaratBottom( m_bShift, m_bAlt );
		}
		else
		{
			NudgeCursorDownAlongFloor( m_bShift );
		}
		break;

	case KEYACTION_CURSOR_IN:
		if ( m_bNudgeScreenspaceEnabled )
		{
			NudgeCursorIn( m_bShift );
		}
		else
		{
			NudgeCursorZPos( m_bShift );
		}
		break;

	case KEYACTION_CURSOR_OUT:
		if ( m_bNudgeScreenspaceEnabled )
		{
			NudgeCursorOut( m_bShift );
		}
		else
		{
			NudgeCursorZNeg( m_bShift );
		}
		break;

	case KEYACTION_VIEW_RESET:
		ViewReset();
		break;

	case KEYACTION_VIEW_UP:
		if ( m_bShift )
		{
			NudgeViewUp();
		}
		else
		{
			NudgeViewIn();
		}
		break;

	case KEYACTION_VIEW_DOWN:
		if ( m_bShift )
		{
			NudgeViewDown();
		}
		else
		{
			NudgeViewOut();
		}
		break;

	case KEYACTION_VIEW_LEFT:
		if ( m_bShift )
		{
			NudgeViewOrbitLeft();
		}
		else
		{
			NudgeViewLeft();
		}
		break;

	case KEYACTION_VIEW_RIGHT:
		if ( m_bShift )
		{
			NudgeViewOrbitRight();
		}
		else
		{
			NudgeViewRight();
		}
		break;

	case KEYACTION_VIEW_ORBIT_UP:
		NudgeViewOrbitUp();
		break;

	case KEYACTION_VIEW_ORBIT_DOWN:
		NudgeViewOrbitDown();
		break;

	case KEYACTION_VIEW_ORBIT_LEFT:
		NudgeViewOrbitLeft();
		break;

	case KEYACTION_VIEW_ORBIT_RIGHT:
		NudgeViewOrbitRight();
		break;

	case KEYACTION_ITEM_DUPLICATE:
		PlaceItemDuplicateSelected();
		break;

	case KEYACTION_TOGGLE_VERTICAL_CUE:
		ToggleVerticalCue();
		break;

	case KEYACTION_TOGGLE_DROP_SHADOWS:
		ToggleDropShadows();
		break;

	case KEYACTION_TOGGLE_PROFILE_LINES:
		ToggleProfileLines();
		break;

	case KEYACTION_TOGGLE_AMBIENT_FLOOR:
		ToggleAmbientShadingFloor();
		break;

	case KEYACTION_TOGGLE_AMBIENT_WALLS:
		ToggleAmbientShadingWalls();
		break;

	case KEYACTION_TOGGLE_FOG:
		if ( m_bCtrl )
		{
			ToggleItemFog();
		}
		else
		{
			ToggleFog();
		}
		break;

	case KEYACTION_TOGGLE_DEBUG_INFO:
		ToggleDrawItemsDebugInfo();
		break;

	case KEYACTION_TOGGLE_VISIBLE_SELECTION:
		ToggleVisibleSelection();
		break;

	default:
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle keyboard release events
//-----------------------------------------------------------------------------
void CQP2EditorViewport::keyReleaseEvent( QKeyEvent *event )
{
	UpdateModifiers_KeyEvent( event, false );

	if ( m_bItemStamped && !m_bCtrl )
	{
		m_bItemStamped = false;
	}

	Hover( (float)m_lastHoverPoint.x(), (float)m_lastHoverPoint.y(), m_bCtrl );
}

//-----------------------------------------------------------------------------
// Purpose: Save current puzzle
//-----------------------------------------------------------------------------
void CQP2EditorViewport::KeyAction_FileSave( void )
{
	CancelCurrentAction();
	g_PuzzleMaker.SavePuzzle( false );
}

//-----------------------------------------------------------------------------
// Purpose: Trigger Save As dialog via client command
//-----------------------------------------------------------------------------
void CQP2EditorViewport::KeyAction_FileSaveAs( void )
{
	CancelCurrentAction();
	g_PuzzleMaker.ClientCmd( "puzzlemaker_save_chamber" );
}

//-----------------------------------------------------------------------------
// Purpose: Trigger Open Chamber dialog via client command
//-----------------------------------------------------------------------------
void CQP2EditorViewport::KeyAction_FileOpen( void )
{
	CancelCurrentAction();
	g_PuzzleMaker.ClientCmd( "puzzlemaker_open_chamber" );
}

//-----------------------------------------------------------------------------
// Purpose: Trigger New Chamber dialog via client command
//-----------------------------------------------------------------------------
void CQP2EditorViewport::KeyAction_FileNew( void )
{
	CancelCurrentAction();
	g_PuzzleMaker.ClientCmd( "puzzlemaker_new_chamber" );
}

//-----------------------------------------------------------------------------
// Purpose: Compile and preview the current chamber
//-----------------------------------------------------------------------------
void CQP2EditorViewport::KeyAction_FilePreview( void )
{
	CancelCurrentAction();
	g_PuzzleMaker.ClientCmd( "puzzlemaker_compile_and_preview" );
}

//-----------------------------------------------------------------------------
// Purpose: Compile and publish the current chamber
//-----------------------------------------------------------------------------
void CQP2EditorViewport::FilePublish( void )
{
	CancelCurrentAction();
	g_PuzzleMaker.ClientCmd( "puzzlemaker_compile_and_publish" );
}

//-----------------------------------------------------------------------------
// Purpose: Export puzzle key action
//-----------------------------------------------------------------------------
void CQP2EditorViewport::KeyAction_FileExport( void )
{
	CancelCurrentAction();
	Warning( "TODO-WIP: UI (need to launch the appropriate VGui screen)\n" );
}

//-----------------------------------------------------------------------------
// Purpose: Switch out of editor to in-game view
//-----------------------------------------------------------------------------
void CQP2EditorViewport::KeyAction_GameView( void )
{
	CancelCurrentAction();
	g_PuzzleMaker.ClientCmd( "puzzlemaker_show 0" );
	m_UI.SetBorderAlphaScale( 0.0f );
}

//-----------------------------------------------------------------------------
// Purpose: Quit the Puzzle Maker with the given reason
//-----------------------------------------------------------------------------
void CQP2EditorViewport::KeyAction_Quit( PuzzleMakerQuitReason_t reason )
{
	CancelCurrentAction();
	GetMainWindow()->ClearAutoSaveFlag();
	char szCommand[260];
	V_snprintf( szCommand, sizeof( szCommand ), "%s %d", "puzzlemaker_quit", reason );
	g_PuzzleMaker.ClientCmd( szCommand );
}

//-----------------------------------------------------------------------------
// Purpose: Load all 31 custom editor cursors
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::InitializeCursors( void )
{
	struct CursorInit
	{
		int id;
		int x;
		int y;
		const char *name;
	};

	CursorInit cursors[CURS_TOTAL] =
	{
		{ CURS_ARROW,					4,	2,	"cursor_arrow.png" },
		{ CURS_ARROW_MOVE,				12,	12,	"cursor_arrow_move.png" },
		{ CURS_ARROW_MOVE_PRESS,		12,	12,	"cursor_arrow_move_press.png" },
		{ CURS_ARROW_PLUS,				12,	18,	"cursor_move_copy_press.png" },
		{ CURS_ARROW_SELECTING,			12,	10,	"cursor_arrow_cross.png" },
		{ CURS_ARROWHEAD_POINT_EMPTY,	4,	2,	"cursor_arrowhead_pointempty.png" },
		{ CURS_MAGNIFY,					13,	12,	"cursor_magnify.png" },
		{ CURS_HAND_OPEN,				20,	19,	"cursor_hand_open.png" },
		{ CURS_HAND_CLOSED,				20,	19,	"cursor_hand_closed.png" },
		{ CURS_ARROW_ORBIT,				4,	2,	"cursor_arrow_orbit.png" },
		{ CURS_ARROW_ORBIT_PRESS,		4,	2,	"cursor_arrow_orbit_press.png" },
		{ CURS_DIR_000,					15,	15,	"cursor_dir0000.png" },
		{ CURS_DIR_009,					15,	15,	"cursor_dir0001.png" },
		{ CURS_DIR_018,					15,	15,	"cursor_dir0002.png" },
		{ CURS_DIR_027,					15,	15,	"cursor_dir0003.png" },
		{ CURS_DIR_036,					15,	15,	"cursor_dir0004.png" },
		{ CURS_DIR_045,					15,	15,	"cursor_dir0005.png" },
		{ CURS_DIR_054,					15,	15,	"cursor_dir0006.png" },
		{ CURS_DIR_063,					15,	15,	"cursor_dir0007.png" },
		{ CURS_DIR_072,					15,	15,	"cursor_dir0008.png" },
		{ CURS_DIR_081,					15,	15,	"cursor_dir0009.png" },
		{ CURS_DIR_090,					15,	15,	"cursor_dir0010.png" },
		{ CURS_DIR_099,					15,	15,	"cursor_dir0011.png" },
		{ CURS_DIR_108,					15,	15,	"cursor_dir0012.png" },
		{ CURS_DIR_117,					15,	15,	"cursor_dir0013.png" },
		{ CURS_DIR_126,					15,	15,	"cursor_dir0014.png" },
		{ CURS_DIR_135,					15,	15,	"cursor_dir0015.png" },
		{ CURS_DIR_144,					15,	15,	"cursor_dir0016.png" },
		{ CURS_DIR_153,					15,	15,	"cursor_dir0017.png" },
		{ CURS_DIR_162,					15,	15,	"cursor_dir0018.png" },
		{ CURS_DIR_171,					15,	15,	"cursor_dir0019.png" },
	};

	m_vCursors.clear();
	for ( int i = 0; i < CURS_TOTAL; ++i )
	{
		QPixmap pixmap( texturepath + "cursors/" + cursors[i].name );
		QCursor cursor( pixmap, cursors[i].x, cursors[i].y );
		m_vCursors.push_back( cursor );
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Select the appropriate directional or move cursor for extrusion
//-----------------------------------------------------------------------------
void CQP2EditorViewport::SetExtrudeCursor( void )
{
	if ( g_TestChamber.m_carat.IsSurfaceSelection() )
	{
		const IntVector3D &ivUp = g_ivSurfaceNormals[g_TestChamber.m_carat.GetCurrentCarat().m_planeSide];
		SetDirectionalCursor( ivUp );
	}
	else if ( m_ivDraggingDirection.isNull() )
	{
		setCursor( m_vCursors[CURS_ARROW_MOVE] );
	}
	else
	{
		SetDirectionalCursor( m_ivDraggingDirection );
	}

	m_nHoverRenderType = RENDER_NAME_HANDLE_EXTRUDE;
	m_nViewState = VIEW_READY;
}

//-----------------------------------------------------------------------------
// Purpose: Update hover state, view state, and cursor for pointer position
//-----------------------------------------------------------------------------
void CQP2EditorViewport::Hover( float x, float y, bool copy )
{
	if ( m_bIsUIShown && m_UI.IsMouseOverUI() )
	{
		setCursor( m_vCursors[CURS_ARROW] );
		return;
	}

	if ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK )
	{
		setCursor( m_vCursors[CURS_ARROW_MOVE] );
		return;
	}

	m_nInputState = INPT_HOVER;
	m_nHoverRenderType = RENDER_NAME_NONE;

	ViewportBorderControls_t bord = m_UI.GetActiveBorderControl( (int)x, (int)y );
	switch ( bord )
	{
	case BORD_ORBIT:
		m_nViewState = VIEW_ORBIT;
		setCursor( m_vCursors[CURS_ARROW_ORBIT] );
		return;

	case BORD_PAN:
		m_nViewState = VIEW_PAN;
		setCursor( m_vCursors[CURS_HAND_OPEN] );
		return;

	case BORD_ZOOM:
		m_nViewState = VIEW_ZOOM;
		setCursor( m_vCursors[CURS_MAGNIFY] );
		return;

	case BORD_TOOLBAR:
		m_nViewState = VIEW_TOOLBAR;
		setCursor( m_vCursors[CURS_ARROW] );
		return;

	case BORD_ITEM_PALETTE:
		m_nViewState = VIEW_ITEM_PALETTE;
		return;

	case BORD_MENU:
		m_nViewState = VIEW_MENU;
		setCursor( m_vCursors[CURS_ARROW] );
		return;

	default:
		break;
	}

	QPoint pos( (int)x, (int)y );
	RenderName_t iElementIDatPos = GetFaceIDAtPosition( pos );
	m_nHoverRenderType = iElementIDatPos;

	IntVector3D ivNewPos( -1, -1, -1 );
	if ( g_TestChamber.m_carat.GetStartCarat().m_ivVoxelPos != ivNewPos
		|| g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos != ivNewPos )
	{
		if ( m_bMeta && CanDragExtrude() )
		{
			if ( g_nOpState != VWPT_EXTRUDING )
			{
				SetExtrudeCursor();
			}
			return;
		}
	}

	if ( iElementIDatPos == RENDER_NAME_MODEL || iElementIDatPos == RENDER_NAME_GHOST_MODEL )
	{
		if ( m_bAlt )
		{
			if ( copy && m_pPickedItem->m_pItemData->m_bCopyable )
			{
				setCursor( m_vCursors[CURS_ARROW_PLUS] );
			}
			else
			{
				setCursor( m_vCursors[CURS_ARROW_MOVE_PRESS] );
			}
		}
		else if ( m_bShift )
		{
			setCursor( m_vCursors[CURS_ARROW_SELECTING] );
		}
		else if ( copy && m_pPickedItem->m_pItemData->m_bCopyable && !m_bMoveRevisedToCopy && !m_bItemStamped )
		{
			setCursor( m_vCursors[CURS_ARROW_PLUS] );
		}
		else
		{
			setCursor( m_vCursors[CURS_ARROW_MOVE] );
		}
		m_nViewState = VIEW_READY;
		return;
	}

	if ( iElementIDatPos == RENDER_NAME_HANDLE_EXTRUDE && CanDragExtrude() )
	{
		SetExtrudeCursor();
		return;
	}

	// Original binary literally tests against -1 here
	if ( iElementIDatPos == (RenderName_t)-1 )
	{
		if ( m_bShift )
		{
			setCursor( m_vCursors[CURS_HAND_OPEN] );
		}
		else
		{
			setCursor( m_vCursors[CURS_ARROW_ORBIT] );
		}
		m_nViewState = VIEW_ORBIT_BACKGROUND;
		return;
	}

	switch ( iElementIDatPos )
	{
	case RENDER_NAME_HANDLE_CARAT_MINS:
	case RENDER_NAME_HANDLE_CARAT_MAXS:
		setCursor( m_vCursors[CURS_ARROW_MOVE] );
		break;

	case RENDER_NAME_ITEM_HANDLE:
		setCursor( m_vCursors[CURS_ARROWHEAD_POINT_EMPTY] );
		break;

	case RENDER_NAME_HANDLE_DIR:
		setCursor( m_vCursors[CURS_DIR_000] );
		break;

	default:
		if ( m_bShift )
		{
			setCursor( m_vCursors[CURS_ARROW_SELECTING] );
		}
		else if ( !g_TestChamber.IsAtCurrentCarat( g_TestChamber.m_carat.GetStartCarat().m_ivVoxelPos ) )
		{
			setCursor( m_vCursors[CURS_ARROW] );
		}
		else if ( g_ItemManager.GetFirstItemAt( g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos, IntVector3D( 0, 0, 0 ) ) == NULL )
		{
			setCursor( m_vCursors[CURS_ARROW] );
		}
		else if ( copy && m_pPickedItem && m_pPickedItem->m_pItemData->m_bCopyable )
		{
			setCursor( m_vCursors[CURS_ARROW_PLUS] );
		}
		else
		{
			setCursor( m_vCursors[CURS_ARROW] );
		}
		break;
	}

	m_nViewState = VIEW_READY;
}

//-----------------------------------------------------------------------------
// Purpose: Choose one of the 20 directional cursors aligned to a world axis
//-----------------------------------------------------------------------------
void CQP2EditorViewport::SetDirectionalCursor( const IntVector3D &ivWorldSpaceDir )
{
	QVector3D vDir( (float)ivWorldSpaceDir.x(), (float)ivWorldSpaceDir.y(), (float)ivWorldSpaceDir.z() );
	float flDot = QVector3D::dotProduct( m_MainCamera.vForward, vDir );
	QVector3D vDir2D = vDir - m_MainCamera.vForward * flDot;
	vDir2D.normalize();

	float flAng = (float)atan2( (double)QVector3D::dotProduct( vDir2D, m_MainCamera.vRight ), (double)QVector3D::dotProduct( vDir2D, m_MainCamera.vUp ) ) * ( 180.0f / (float)M_PI );
	if ( flAng < 0.0f )
	{
		flAng += 180.0f;
	}
	flAng += 4.5f;
	if ( flAng > 180.0f )
	{
		flAng -= 180.0f;
	}

	int nCursorIndex = (int)floorf( flAng / 9.0f ) % 20 + CURS_DIR_000;
	setCursor( m_vCursors[nCursorIndex] );
}

//-----------------------------------------------------------------------------
// Purpose: Project mouse onto a plane and measure signed distance along an axis
//-----------------------------------------------------------------------------
float CQP2EditorViewport::GetMouseDistanceRelativeToPoint( const QPoint &pos, const QVector3D &vPointOnPlane, const QVector3D &vPlaneNormal, const IntVector3D &ivDistanceAxis )
{
	QVector3D vIntersectionPos = GetMouseOnPlaneModelSpace( pos, vPointOnPlane, vPlaneNormal );
	QVector3D vOffset = vIntersectionPos - vPointOnPlane;
	return vOffset.x() * (float)ivDistanceAxis.x() + vOffset.y() * (float)ivDistanceAxis.y() + vOffset.z() * (float)ivDistanceAxis.z();
}

//-----------------------------------------------------------------------------
// Purpose: Adjust catapult trajectory apex height while dragging its handle
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragCatapultHandle( const QPoint &pos )
{
	CEditorItemBase *pSender = NULL;
	CEditorItemBase *pTarget = NULL;
	GetConnectionTypeItems( g_ItemManager.GetSelectedItem(), &pSender, &pTarget, CONNECTION_CATAPULT_TARGET );
	if ( pSender && pTarget )
	{
		QVector3D vCatapultPos = GetCenterOnPlane( pSender->GetVoxelPos(), pSender->GetUp() );
		QVector3D vTargetPos = GetCenterOnPlane( pTarget->GetVoxelPos(), pTarget->GetUp() );
		QVector3D vDraggingPos = GetDraggingPosition( pos, m_vStartDraggingPos, g_ivSurfaceNormals[ORIENTATION_Z_POS] );

		float flOffset = QVector3D::dotProduct( g_vSurfaceNormals[ORIENTATION_Z_POS], vDraggingPos - m_vStartDraggingPos );
		vDraggingPos = m_vStartDraggingPos + QVector3D( (float)g_ivSurfaceNormals[ORIENTATION_Z_POS].x(), (float)g_ivSurfaceNormals[ORIENTATION_Z_POS].y(), (float)g_ivSurfaceNormals[ORIENTATION_Z_POS].z() ) * flOffset;

		CItemCatapult *pCatapult = static_cast< CItemCatapult * >( pSender );
		float flHeight = pCatapult->ComputeCatapultApexHeightFromHandle( vDraggingPos );
		pCatapult->AdjustCatapultWithHeight( &flHeight );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Determine whether current selection & state allow drag extrusion
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::CanDragExtrude( void )
{
	if ( g_TestChamber.m_carat.IsSurfaceSelection() )
	{
		const QVector3D &vNormal = g_vSurfaceNormals[g_TestChamber.m_carat.GetCurrentCarat().m_planeSide];
		if ( !IsExtrudableDirection( vNormal ) )
		{
			return false;
		}
	}

	return g_TestChamber.m_carat.IsValid()
		&& g_nOpState != VWPT_PLACEITEM_CLICKLOCKED
		&& g_nOpState != VWPT_CREATECONNECTIONPICKTARGET
		&& g_nOpState != VWPT_PRESS_PIECE_LOCK
		&& g_nOpState != VWPT_PRESS_PIECE
		&& g_nOpState != VWPT_ORBIT_CLICKLOCKED
		&& g_nOpState != VWPT_PAN_CLICKLOCKED;
}

//-----------------------------------------------------------------------------
// Purpose: Begin dragging the extrusion handle on the active carat selection
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragExtrudeHandleStart( const QPoint &pos )
{
	if ( !g_TestChamber.m_carat.IsSurfaceSelection() )
	{
		setCursor( m_vCursors[CURS_ARROW_MOVE_PRESS] );
	}

	m_nInputState = INPT_PRESSING;
	g_nOpState = VWPT_EXTRUDING;

	if ( m_bMeta )
	{
		IntVector3D ivNormal = GetMostFacingPlaneNormal();
		QVector3D vPlaneNormal( (float)ivNormal.x(), (float)ivNormal.y(), (float)ivNormal.z() );
		const IntVector3D &ivCarat = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;
		QVector3D vPointOnPlane( (float)ivCarat.x(), (float)ivCarat.y(), (float)ivCarat.z() );
		m_vStartDraggingPos = GetMouseOnPlaneModelSpace( pos, vPointOnPlane, vPlaneNormal );
	}
	else
	{
		m_vStartDraggingPos = ProjectMousePointToWorld( pos, 0.0f, false );
	}

	m_nCurrentExtrude = 0;
	m_nCurrentDraggingDirection = g_TestChamber.m_carat.GetCurrentCarat().m_planeSide;
	m_ivDraggingDirection = IntVector3D( 0, 0, 0 );
	m_flItemsBlockingExtrusionTimer = 0.0f;
	m_bCanChangeExtrusionDirection = true;
}

//-----------------------------------------------------------------------------
// Purpose: Update active extrusion drag based on mouse position
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragExtrudeHandle( const QPoint &pos )
{
	bool bSurfaceSelection = g_TestChamber.m_carat.IsSurfaceSelection();
	if ( !bSurfaceSelection && m_bCanChangeExtrusionDirection )
	{
		m_nCurrentDraggingDirection = GetExtrusionSideFromProjectedAxes( pos );
	}

	IntVector3D ivDirection = g_ivSurfaceNormals[m_nCurrentDraggingDirection];
	QVector3D vDraggingPos = GetDraggingPosition( pos, m_vStartDraggingPos, ivDirection );
	float flDist = QVector3D::dotProduct( vDraggingPos - m_vStartDraggingPos, QVector3D( (float)ivDirection.x(), (float)ivDirection.y(), (float)ivDirection.z() ) );
	int nCurrentHeight = qRound( flDist );

	QVector3D vOldCameraPivot = m_MainCamera.vPivot;
	int nSteps = 0;

	while ( nCurrentHeight != m_nCurrentExtrude )
	{
		m_flItemsBlockingExtrusionTimer = 2.0f;
		if ( nCurrentHeight > m_nCurrentExtrude )
		{
			if ( m_nCurrentExtrude >= 0 )
			{
				m_ivDraggingDirection = bSurfaceSelection ? g_ivSurfaceNormals[m_nCurrentDraggingDirection] : ivDirection;
				bool bSuccess = bSurfaceSelection ? g_TestChamber.ExtrudeSolid() : g_TestChamber.ExtrudeVolume( ivDirection );
				if ( !bSuccess )
				{
					break;
				}
				++m_nCurrentExtrude;
				++nSteps;
			}
			else
			{
				CActionFactory::Get()->Undo_Extrusion();
				++m_nCurrentExtrude;
				g_ItemManager.WorldChanged();
				g_ItemManager.ItemsNeedUpdating();
				++nSteps;
			}
		}
		else if ( nCurrentHeight < m_nCurrentExtrude )
		{
			if ( m_nCurrentExtrude <= 0 )
			{
				m_ivDraggingDirection = bSurfaceSelection ? g_ivSurfaceNormals[m_nCurrentDraggingDirection] : -ivDirection;
				bool bSuccess = bSurfaceSelection ? g_TestChamber.ExtrudeVoid() : g_TestChamber.ExtrudeVolume( -ivDirection );
				if ( !bSuccess )
				{
					break;
				}
				--m_nCurrentExtrude;
				--nSteps;
			}
			else
			{
				CActionFactory::Get()->Undo_Extrusion();
				--m_nCurrentExtrude;
				g_ItemManager.WorldChanged();
				g_ItemManager.ItemsNeedUpdating();
				--nSteps;
			}
		}
		m_flItemsBlockingExtrusionTimer = 0.0f;
	}

	if ( nSteps != 0 )
	{
		g_ItemManager.EmitSound( ( nSteps > 0 ) ? SOUND_EXTRUDE : SOUND_CARVE );
		m_bCanChangeExtrusionDirection = false;
	}

	m_vStartDraggingPos += ( m_MainCamera.vPivot - vOldCameraPivot );
}

//-----------------------------------------------------------------------------
// Purpose: Project the 3 cardinal world axes onto screen space and find shortest
//-----------------------------------------------------------------------------
int CQP2EditorViewport::GetProjectedExtrusionAxes( const QVector3D &vProjectedOrigin, QVector< QVector3D > &projectedAxes ) const
{
	projectedAxes.resize( 3 );
	float flShortestAxisLengthSquare = FLT_MAX;
	int nExcludingIndex = 0;

	for ( int i = ORIENTATION_X_POS; i < ORIENTATION_X_NEG; ++i )
	{
		QVector3D vProjectedAxis = ProjectPointToScreen( m_vStartDraggingPos + g_vSurfaceNormals[i], true );
		vProjectedAxis.setZ( 0.0f );

		QVector3D vOffset = vProjectedAxis - vProjectedOrigin;
		float flLengthSquare = vOffset.lengthSquared();
		if ( flLengthSquare < flShortestAxisLengthSquare )
		{
			flShortestAxisLengthSquare = flLengthSquare;
			nExcludingIndex = i;
		}

		projectedAxes[i] = vOffset.normalized();
	}

	return nExcludingIndex;
}

//-----------------------------------------------------------------------------
// Purpose: Determine if the shortest projected axis should be excluded from dragging
//-----------------------------------------------------------------------------
Orientation_t CQP2EditorViewport::GetExcludedExtrusionSide( const QVector< QVector3D > &projectedAxes, int nExcludingIndex ) const
{
	if ( !IsExtrudableDirection( g_vSurfaceNormals[nExcludingIndex] ) )
	{
		return (Orientation_t)nExcludingIndex;
	}

	const QVector3D &vExclude = projectedAxes[nExcludingIndex];
	Orientation_t excludingSide = INVALID_ORIENTATION;

	for ( int i = 0; i < projectedAxes.size(); ++i )
	{
		if ( i == nExcludingIndex )
		{
			continue;
		}

		const QVector3D &vTest = projectedAxes[i];
		if ( qAbs( AngleBetween( vTest, vExclude ) ) < 10.0f
			|| qAbs( AngleBetween( vTest, -vExclude ) ) < 10.0f
			|| qAbs( AngleBetween( -vTest, vExclude ) ) < 10.0f
			|| qAbs( AngleBetween( -vTest, -vExclude ) ) < 10.0f )
		{
			return (Orientation_t)nExcludingIndex;
		}
	}

	return excludingSide;
}

//-----------------------------------------------------------------------------
// Purpose: Pick the closest cardinal extrusion direction matching mouse motion
//-----------------------------------------------------------------------------
Orientation_t CQP2EditorViewport::GetExtrusionSideFromProjectedAxes( const QPoint &pos ) const
{
	QVector3D vProjectedOrigin = ProjectPointToScreen( m_vStartDraggingPos, true );
	vProjectedOrigin.setZ( 0.0f );

	QVector< QVector3D > projectedAxes;
	int nExcludingIndex = GetProjectedExtrusionAxes( vProjectedOrigin, projectedAxes );
	Orientation_t excludedSide = GetExcludedExtrusionSide( projectedAxes, nExcludingIndex );
	bool bExcluded = ( excludedSide != INVALID_ORIENTATION );

	QVector3D vMouseDir = QVector3D( (float)pos.x(), (float)pos.y(), 0.0f ) - vProjectedOrigin;
	vMouseDir.normalize();

	float flMaxDot = -1.0f;
	Orientation_t currentSide = INVALID_ORIENTATION;

	for ( int i = 0; i < projectedAxes.size(); ++i )
	{
		if ( bExcluded && i == nExcludingIndex )
		{
			continue;
		}

		float flDot1 = QVector3D::dotProduct( projectedAxes[i], vMouseDir );
		if ( flDot1 > flMaxDot )
		{
			flMaxDot = flDot1;
			currentSide = (Orientation_t)i;
		}

		float flDot2 = QVector3D::dotProduct( -projectedAxes[i], vMouseDir );
		if ( flDot2 > flMaxDot )
		{
			flMaxDot = flDot2;
			currentSide = (Orientation_t)( i + 3 );
		}
	}

	return currentSide;
}

//-----------------------------------------------------------------------------
// Purpose: Start dragging a selection box corner resize handle
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragResizeHandleStart( int iPressFace )
{
	setCursor( m_vCursors[CURS_ARROW_MOVE_PRESS] );
	m_nInputState = INPT_PRESSING;
	g_nOpState = VWPT_RESIZING_SELECTION;

	if ( iPressFace == RENDER_NAME_HANDLE_CARAT_MINS )
	{
		const IntVector3D &ivMins = g_TestChamber.m_carat.GetMins();
		m_vStartDraggingPos = QVector3D( (float)ivMins.x(), (float)ivMins.y(), (float)ivMins.z() );
	}
	else
	{
		const IntVector3D &ivMaxs = g_TestChamber.m_carat.GetMaxs();
		m_vStartDraggingPos = QVector3D( (float)ivMaxs.x() + 1.0f, (float)ivMaxs.y() + 1.0f, (float)ivMaxs.z() + 1.0f );
	}

	m_nCurrentDraggingDirection = INVALID_ORIENTATION;
	m_flItemsBlockingExtrusionTimer = 0.0f;
	m_previousCaratState = g_TestChamber.m_carat;
}

//-----------------------------------------------------------------------------
// Purpose: Resize the selection box along the dragged axis
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DragResizeHandle( const QPoint &pos )
{
	if ( g_TestChamber.m_carat.GetMins() == m_previousCaratState.GetMins()
		&& g_TestChamber.m_carat.GetMaxs() == m_previousCaratState.GetMaxs() )
	{
		m_nCurrentDraggingDirection = INVALID_ORIENTATION;
	}

	if ( m_nCurrentDraggingDirection == INVALID_ORIENTATION )
	{
		m_nCurrentDraggingDirection = GetExtrusionSideFromProjectedAxes( pos );
	}

	IntVector3D ivDirection = g_ivSurfaceNormals[m_nCurrentDraggingDirection];
	QVector3D vDraggingPos = GetDraggingPosition( pos, m_vStartDraggingPos, ivDirection );
	float flDist = QVector3D::dotProduct( g_vSurfaceNormals[m_nCurrentDraggingDirection], vDraggingPos - m_vStartDraggingPos );
	int nUnit = qRound( flDist );

	IntVector3D ivNewMins;
	IntVector3D ivNewMaxs;
	if ( m_iSurfacePressed == RENDER_NAME_HANDLE_CARAT_MINS )
	{
		ivNewMins = m_previousCaratState.GetMins() + ivDirection * nUnit;
		ivNewMaxs = m_previousCaratState.GetMaxs();
		ClampIntVector3D( IntVector3D( 0, 0, 0 ), ivNewMins, ivNewMaxs );
	}
	else
	{
		ivNewMins = m_previousCaratState.GetMins();
		ivNewMaxs = m_previousCaratState.GetMaxs() + ivDirection * nUnit;
		ClampIntVector3D( ivNewMins, ivNewMaxs, g_TestChamber.GetChamberSize() - IntVector3D( 1, 1, 1 ) );
	}

	CaratData_t newStartCarat;
	newStartCarat.m_ivVoxelPos = ivNewMins;
	newStartCarat.m_planeSide = ORIENTATION_Z_POS;
	g_TestChamber.m_carat.SetStartCarat( newStartCarat );

	CaratData_t newCurrentCarat;
	newCurrentCarat.m_ivVoxelPos = ivNewMaxs;
	newCurrentCarat.m_planeSide = ORIENTATION_Z_NEG;
	g_TestChamber.m_carat.SetCurrentCarat( newCurrentCarat );
}

//-----------------------------------------------------------------------------
// Purpose: Clamp camera pan pivot within the chamber bounds envelope
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ConstrainPan( void )
{
	QVector3D vWorldCenter(
		(float)g_TestChamber.GetChamberSize().x() * 0.5f,
		(float)g_TestChamber.GetChamberSize().y() * 0.5f,
		(float)g_TestChamber.GetChamberSize().z() * 0.5f );
	QVector3D vLookAtWorld = vWorldCenter - m_MainCamera.vPos;

	float dx = QVector3D::dotProduct( m_MainCamera.vRight, vLookAtWorld );
	float dy = QVector3D::dotProduct( m_MainCamera.vUp, vLookAtWorld );

	float maxX, maxY;
	GetMaxPanningDistance( maxX, maxY );

	float absDx = qAbs( dx );
	float absDy = qAbs( dy );
	float diagonality = ( absDx + absDy ) / qSqrt( absDy * absDy + absDx * absDx );
	float flInvDiag = 1.0f / diagonality;
	float flScaledMaxX = flInvDiag * maxX;
	float flScaledMaxY = flInvDiag * maxY;

	float xOffset = ( absDx - flScaledMaxX > 0.0f ) ? ( ( dx / absDx ) * ( absDx - flScaledMaxX ) ) : 0.0f;
	float yOffset = ( absDy - flScaledMaxY > 0.0f ) ? ( ( dy / absDy ) * ( absDy - flScaledMaxY ) ) : 0.0f;

	if ( xOffset != 0.0f || yOffset != 0.0f )
	{
		Pan( -xOffset, yOffset );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Clamp zoom factor to [m_glfZoomFactorMin, m_glfZoomFactorMax]
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ConstrainZoom( void )
{
	if ( m_glfZoomFactor > m_glfZoomFactorMax )
	{
		m_glfZoomFactor = m_glfZoomFactorMax;
	}
	if ( m_glfZoomFactor < m_glfZoomFactorMin )
	{
		m_glfZoomFactor = m_glfZoomFactorMin;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set zoom multiplier scale
//-----------------------------------------------------------------------------
void CQP2EditorViewport::SetZoomScale( float flZoomScale )
{
	m_glfZoomScale = flZoomScale;
}

//-----------------------------------------------------------------------------
// Purpose: Get effective camera zoom factor
//-----------------------------------------------------------------------------
float CQP2EditorViewport::GetZoomFactor( void )
{
	return m_glfZoomScale * m_glfZoomFactor;
}

//-----------------------------------------------------------------------------
// Purpose: Compute maximum allowed horizontal/vertical camera panning distances
//-----------------------------------------------------------------------------
void CQP2EditorViewport::GetMaxPanningDistance( float &x, float &y )
{
	QVector3D vWorldCenter(
		(float)g_TestChamber.GetChamberSize().x() * 0.5f,
		(float)g_TestChamber.GetChamberSize().y() * 0.5f,
		(float)g_TestChamber.GetChamberSize().z() * 0.5f );
	QVector3D vLookAtWorld = vWorldCenter - m_MainCamera.vPos;

	float worldWidth = qAbs( QVector3D::dotProduct( m_MainCamera.vRight, vWorldCenter ) );
	float worldHeight = qAbs( QVector3D::dotProduct( m_MainCamera.vUp, vWorldCenter ) );

	float flAspectRatio = (float)width() / (float)height();
	float flHalfFovX = CalcFovXFromFovY( 20.0f, flAspectRatio ) * 0.5f;
	float dz = QVector3D::dotProduct( m_MainCamera.vForward, vLookAtWorld ) * 0.7f;

	x = qAbs( tanf( DEG2RAD( flHalfFovX ) ) * dz ) + worldWidth;
	y = qAbs( (float)tan( DEG2RAD( 20.0 * 0.5 ) ) * dz ) + worldHeight;
}

//-----------------------------------------------------------------------------
// Purpose: Shift main camera pivot horizontally and vertically in camera space
//-----------------------------------------------------------------------------
void CQP2EditorViewport::Pan( float flHorizontal, float flVertical )
{
	m_MainCamera.vPivot = m_MainCamera.vPivot - m_MainCamera.vRight * flHorizontal + m_MainCamera.vUp * flVertical;
	m_MainCamera.Update();
}

//-----------------------------------------------------------------------------
// Purpose: Instantiate a click-locked item on the hovered surface
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::PlaceItemLandOnSurface( void )
{
	const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[g_TestChamber.m_carat.GetCurrentCarat().m_planeSide];
	const IntVector3D &ivCurrentCarat = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;
	if ( g_ItemManager.GetFirstItemAt( ivCurrentCarat, ivSurfaceNormal ) != NULL )
	{
		return false;
	}

	m_hDraggedModel = NullModelHandle;
	CEditorItemBase *pItem = g_ItemManager.CreateItemFromPalette( m_iItemTypeBeingPlaced, m_nItemSubTypeBeingPlaced, ivCurrentCarat );
	pItem->SetGroupValidPos( ivCurrentCarat, ivSurfaceNormal );
	pItem->OnMoved( pItem->GetVoxelPos(), pItem->GetLocalPos(), pItem->GetAngles(), pItem->GetVoxelPos(), pItem->GetLocalPos(), pItem->GetAngles() );

	CAddObject *pAddObject = new CAddObject( true, pItem );
	g_ItemManager.SetSelectedItem( pItem );
	CActionFactory::Get()->AddAction( pAddObject );
	g_nOpState = VWPT_PRESS_PIECE_LOCK;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Return whether the currently selected item has not yet been dropped in
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::IsItemBeingCreated( void ) const
{
	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	return ( pItem != NULL && !pItem->IsDroppedIn() );
}

//-----------------------------------------------------------------------------
// Purpose: Finish picking the target item for a standard connection
//-----------------------------------------------------------------------------
void CQP2EditorViewport::CreateConnectionPickTargetEnd( const QPoint &p )
{
	m_UI.EndConnectionView();
	setCursor( m_vCursors[CURS_ARROW] );
	g_nOpState = OPRT_READY;

	RenderName_t iPressedFace = GetFaceIDAtPositionUpdateCarat( p, true, true );
	// Original binary literally tests against -1 here
	if ( iPressedFace == (RenderName_t)-1 )
	{
		g_ItemManager.EndConnectingItems( m_pGamePieceConnectStart, NULL );
		return;
	}

	CEditorItemBase *pSelectedItem = m_pPickedItem;
	g_ItemManager.SetSelectedItem( pSelectedItem );
	if ( pSelectedItem && UTIL_CanConnectItems( m_pGamePieceConnectStart, pSelectedItem, false ) )
	{
		g_ItemManager.EndConnectingItems( m_pGamePieceConnectStart, pSelectedItem );
		g_TestChamber.AddConnection( m_pGamePieceConnectStart, pSelectedItem, CONNECTION_STANDARD );
	}
	else
	{
		g_ItemManager.EndConnectingItems( m_pGamePieceConnectStart, NULL );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Reset viewport camera and clear selection
//-----------------------------------------------------------------------------
void CQP2EditorViewport::Reset( void )
{
	ViewReset();
	ClearSelection();
}

//-----------------------------------------------------------------------------
// Purpose: Nudge carat start and/or current voxel coordinates by an offset
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeCarat( const IntVector3D &ivOffset, bool current, bool start )
{
	if ( !g_TestChamber.m_carat.IsValid() )
	{
		return;
	}

	IntVector3D ivNewCurrent = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos + ivOffset;
	IntVector3D ivNewStart = g_TestChamber.m_carat.GetStartCarat().m_ivVoxelPos + ivOffset;

	if ( start && current )
	{
		if ( !g_TestChamber.IsPositionInBound( ivNewCurrent ) || !g_TestChamber.IsPositionInBound( ivNewStart ) )
		{
			return;
		}
	}
	else
	{
		IntVector3D ivBounds = g_TestChamber.GetChamberSize();
		ivNewCurrent.setX( clamp( ivNewCurrent.x(), 0, ivBounds.x() - 1 ) );
		ivNewCurrent.setY( clamp( ivNewCurrent.y(), 0, ivBounds.y() - 1 ) );
		ivNewCurrent.setZ( clamp( ivNewCurrent.z(), 0, ivBounds.z() - 1 ) );

		ivNewStart.setX( clamp( ivNewStart.x(), 0, ivBounds.x() - 1 ) );
		ivNewStart.setY( clamp( ivNewStart.y(), 0, ivBounds.y() - 1 ) );
		ivNewStart.setZ( clamp( ivNewStart.z(), 0, ivBounds.z() - 1 ) );

		if ( current && !start )
		{
			ivNewStart = g_TestChamber.m_carat.GetStartCarat().m_ivVoxelPos;
		}
		else if ( !current && start )
		{
			ivNewCurrent = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;
		}
		else
		{
			ivNewStart = ivNewCurrent;
		}
	}

	g_TestChamber.MoveCarat(
		ivNewStart,
		g_TestChamber.m_carat.GetStartCarat().m_planeSide,
		ivNewCurrent,
		g_TestChamber.m_carat.GetCurrentCarat().m_planeSide );
}


//-----------------------------------------------------------------------------
// Purpose: Nudge selection carat left relative to camera azimuth
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeCaratLeft( bool current, bool start )
{
	int x = 0;
	int y = 0;

	if ( m_bDiagonalNudgingEnabled )
	{
		if ( m_glfOrbitAzimuth > 40.0f && m_glfOrbitAzimuth < 50.0f )
		{
			x = -1;
			y = 1;
		}
		else if ( m_glfOrbitAzimuth > 130.0f && m_glfOrbitAzimuth < 140.0f )
		{
			x = 1;
			y = 1;
		}
		else if ( m_glfOrbitAzimuth > 220.0f && m_glfOrbitAzimuth < 230.0f )
		{
			x = 1;
			y = -1;
		}
		else if ( m_glfOrbitAzimuth > 310.0f && m_glfOrbitAzimuth < 320.0f )
		{
			x = -1;
			y = -1;
		}
	}

	if ( x == 0 && y == 0 )
	{
		if ( m_glfOrbitAzimuth > 315.0f || m_glfOrbitAzimuth < 45.0f )
		{
			x = -1;
		}
		else if ( m_glfOrbitAzimuth < 135.0f )
		{
			y = 1;
		}
		else if ( m_glfOrbitAzimuth < 225.0f )
		{
			x = 1;
		}
		else if ( m_glfOrbitAzimuth < 315.0f )
		{
			y = -1;
		}
	}

	NudgeCarat( IntVector3D( x, y, 0 ), current, start );
}

//-----------------------------------------------------------------------------
// Purpose: Nudge selection carat right relative to camera azimuth
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeCaratRight( bool current, bool start )
{
	int x = 0;
	int y = 0;

	if ( m_bDiagonalNudgingEnabled )
	{
		if ( m_glfOrbitAzimuth > 40.0f && m_glfOrbitAzimuth < 50.0f )
		{
			x = 1;
			y = -1;
		}
		else if ( m_glfOrbitAzimuth > 130.0f && m_glfOrbitAzimuth < 140.0f )
		{
			x = -1;
			y = -1;
		}
		else if ( m_glfOrbitAzimuth > 220.0f && m_glfOrbitAzimuth < 230.0f )
		{
			x = -1;
			y = 1;
		}
		else if ( m_glfOrbitAzimuth > 310.0f && m_glfOrbitAzimuth < 320.0f )
		{
			x = 1;
			y = 1;
		}
	}

	if ( x == 0 && y == 0 )
	{
		if ( m_glfOrbitAzimuth > 315.0f || m_glfOrbitAzimuth < 45.0f )
		{
			x = 1;
		}
		else if ( m_glfOrbitAzimuth < 135.0f )
		{
			y = -1;
		}
		else if ( m_glfOrbitAzimuth < 225.0f )
		{
			x = -1;
		}
		else if ( m_glfOrbitAzimuth < 315.0f )
		{
			y = 1;
		}
	}

	NudgeCarat( IntVector3D( x, y, 0 ), current, start );
}

//-----------------------------------------------------------------------------
// Purpose: Nudge selection carat upward in screen space
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeCaratTop( bool current, bool start )
{
	int x = 0;
	int y = 0;
	int z = 0;

	if ( m_glfOrbitInclination > 45.0f )
	{
		if ( m_bDiagonalNudgingEnabled )
		{
			if ( m_glfOrbitAzimuth > 40.0f && m_glfOrbitAzimuth < 50.0f )
			{
				x = 1;
				y = 1;
			}
			else if ( m_glfOrbitAzimuth > 130.0f && m_glfOrbitAzimuth < 140.0f )
			{
				x = 1;
				y = -1;
			}
			else if ( m_glfOrbitAzimuth > 220.0f && m_glfOrbitAzimuth < 230.0f )
			{
				x = -1;
				y = -1;
			}
			else if ( m_glfOrbitAzimuth > 310.0f && m_glfOrbitAzimuth < 320.0f )
			{
				x = -1;
				y = 1;
			}
		}

		if ( x == 0 && y == 0 )
		{
			if ( m_glfOrbitAzimuth > 315.0f || m_glfOrbitAzimuth < 45.0f )
			{
				y = 1;
			}
			else if ( m_glfOrbitAzimuth < 135.0f )
			{
				x = 1;
			}
			else if ( m_glfOrbitAzimuth < 225.0f )
			{
				y = -1;
			}
			else if ( m_glfOrbitAzimuth >= 225.0f && m_glfOrbitAzimuth < 315.0f )
			{
				x = -1;
			}
		}
	}
	else if ( m_glfOrbitInclination < -45.0f )
	{
		if ( m_bDiagonalNudgingEnabled )
		{
			if ( ( m_glfOrbitAzimuth > 40.0f && m_glfOrbitAzimuth < 50.0f )
				|| ( m_glfOrbitAzimuth > 130.0f && m_glfOrbitAzimuth < 140.0f ) )
			{
				x = -1;
				y = -1;
			}
			else if ( m_glfOrbitAzimuth > 220.0f && m_glfOrbitAzimuth < 230.0f )
			{
				x = 1;
				y = 1;
			}
			else if ( m_glfOrbitAzimuth > 310.0f && m_glfOrbitAzimuth < 320.0f )
			{
				x = 1;
				y = -1;
			}
		}

		if ( x == 0 && y == 0 )
		{
			if ( m_glfOrbitAzimuth > 315.0f || m_glfOrbitAzimuth < 45.0f )
			{
				y = 1;
			}
			else if ( m_glfOrbitAzimuth < 135.0f )
			{
				x = 1;
			}
			else if ( m_glfOrbitAzimuth < 225.0f )
			{
				y = -1;
			}
			else if ( m_glfOrbitAzimuth >= 225.0f && m_glfOrbitAzimuth < 315.0f )
			{
				x = -1;
			}
		}
	}
	else
	{
		z = 1;
	}

	NudgeCarat( IntVector3D( x, y, z ), current, start );
}

//-----------------------------------------------------------------------------
// Purpose: Nudge selection carat downward in screen space
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeCaratBottom( bool current, bool start )
{
	int x = 0;
	int y = 0;
	int z = 0;

	if ( m_glfOrbitInclination > 45.0f )
	{
		if ( m_bDiagonalNudgingEnabled )
		{
			if ( m_glfOrbitAzimuth > 40.0f && m_glfOrbitAzimuth < 50.0f )
			{
				x = -1;
				y = -1;
			}
			else if ( m_glfOrbitAzimuth > 130.0f && m_glfOrbitAzimuth < 140.0f )
			{
				x = -1;
				y = 1;
			}
			else if ( m_glfOrbitAzimuth > 220.0f && m_glfOrbitAzimuth < 230.0f )
			{
				x = 1;
				y = 1;
			}
			else if ( m_glfOrbitAzimuth > 310.0f && m_glfOrbitAzimuth < 320.0f )
			{
				x = 1;
				y = -1;
			}
		}

		if ( x == 0 && y == 0 )
		{
			if ( m_glfOrbitAzimuth > 315.0f || m_glfOrbitAzimuth < 45.0f )
			{
				y = -1;
			}
			else if ( m_glfOrbitAzimuth < 135.0f )
			{
				x = -1;
			}
			else if ( m_glfOrbitAzimuth < 225.0f )
			{
				y = 1;
			}
			else if ( m_glfOrbitAzimuth >= 225.0f && m_glfOrbitAzimuth < 315.0f )
			{
				x = 1;
			}
		}
	}
	else if ( m_glfOrbitInclination < -45.0f )
	{
		if ( m_bDiagonalNudgingEnabled )
		{
			if ( ( m_glfOrbitAzimuth > 40.0f && m_glfOrbitAzimuth < 50.0f )
				|| ( m_glfOrbitAzimuth > 130.0f && m_glfOrbitAzimuth < 140.0f ) )
			{
				x = 1;
				y = 1;
			}
			else if ( m_glfOrbitAzimuth > 220.0f && m_glfOrbitAzimuth < 230.0f )
			{
				x = -1;
				y = -1;
			}
			else if ( m_glfOrbitAzimuth > 310.0f && m_glfOrbitAzimuth < 320.0f )
			{
				x = -1;
				y = 1;
			}
		}

		if ( x == 0 && y == 0 )
		{
			if ( m_glfOrbitAzimuth > 315.0f || m_glfOrbitAzimuth < 45.0f )
			{
				y = -1;
			}
			else if ( m_glfOrbitAzimuth < 135.0f )
			{
				x = -1;
			}
			else if ( m_glfOrbitAzimuth < 225.0f )
			{
				y = 1;
			}
			else if ( m_glfOrbitAzimuth >= 225.0f && m_glfOrbitAzimuth < 315.0f )
			{
				x = 1;
			}
		}
	}
	else
	{
		z = -1;
	}

	NudgeCarat( IntVector3D( x, y, z ), current, start );
}

//-----------------------------------------------------------------------------
// Purpose: Move carat to a new voxel coordinate, optionally extending selection
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeCursor( const IntVector3D &ivCurrentCarat, bool block )
{
	if ( g_TestChamber.m_carat.IsValid() )
	{
		IntVector3D ivStart = block ? g_TestChamber.m_carat.GetStartCarat().m_ivVoxelPos : ivCurrentCarat;
		g_TestChamber.MoveCarat(
			ivStart,
			g_TestChamber.m_carat.GetStartCarat().m_planeSide,
			ivCurrentCarat,
			g_TestChamber.m_carat.GetCurrentCarat().m_planeSide );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Move cursor inward along the view direction
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeCursorIn( bool block )
{
	IntVector3D ivCurrentCarat = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;

	if ( m_glfOrbitInclination > 45.0f )
	{
		if ( ivCurrentCarat.z() > 0 )
		{
			ivCurrentCarat.setZ( ivCurrentCarat.z() - 1 );
		}
	}
	else if ( m_glfOrbitInclination < -45.0f )
	{
		if ( ivCurrentCarat.z() < g_TestChamber.GetChamberSize().z() - 1 )
		{
			ivCurrentCarat.setZ( ivCurrentCarat.z() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 315.0f || m_glfOrbitAzimuth < 45.0f )
	{
		if ( ivCurrentCarat.y() < g_TestChamber.GetChamberSize().y() - 1 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 45.0f )
	{
		if ( ivCurrentCarat.y() < g_TestChamber.GetChamberSize().y() - 1 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() + 1 );
		}
		if ( ivCurrentCarat.x() < g_TestChamber.GetChamberSize().x() - 1 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 45.0f && m_glfOrbitAzimuth < 135.0f )
	{
		if ( ivCurrentCarat.x() < g_TestChamber.GetChamberSize().x() - 1 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 135.0f )
	{
		if ( ivCurrentCarat.x() < g_TestChamber.GetChamberSize().x() - 1 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() + 1 );
		}
		if ( ivCurrentCarat.y() > 0 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 135.0f && m_glfOrbitAzimuth < 225.0f )
	{
		if ( ivCurrentCarat.y() > 0 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 225.0f )
	{
		if ( ivCurrentCarat.y() > 0 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() - 1 );
		}
		if ( ivCurrentCarat.x() > 0 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 225.0f && m_glfOrbitAzimuth < 315.0f )
	{
		if ( ivCurrentCarat.x() > 0 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 315.0f )
	{
		if ( ivCurrentCarat.x() > 0 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() - 1 );
		}
		if ( ivCurrentCarat.y() < g_TestChamber.GetChamberSize().y() - 1 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() + 1 );
		}
	}

	NudgeCursor( ivCurrentCarat, block );
}

//-----------------------------------------------------------------------------
// Purpose: Move cursor outward along the view direction
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeCursorOut( bool block )
{
	IntVector3D ivCurrentCarat = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;

	if ( m_glfOrbitInclination > 45.0f )
	{
		if ( ivCurrentCarat.z() < g_TestChamber.GetChamberSize().z() - 1 )
		{
			ivCurrentCarat.setZ( ivCurrentCarat.z() + 1 );
		}
	}
	else if ( m_glfOrbitInclination < -45.0f )
	{
		if ( ivCurrentCarat.z() > 0 )
		{
			ivCurrentCarat.setZ( ivCurrentCarat.z() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 315.0f || m_glfOrbitAzimuth < 45.0f )
	{
		if ( ivCurrentCarat.y() > 0 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 45.0f )
	{
		if ( ivCurrentCarat.y() > 0 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() - 1 );
		}
		if ( ivCurrentCarat.x() > 0 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 45.0f && m_glfOrbitAzimuth < 135.0f )
	{
		if ( ivCurrentCarat.x() > 0 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 135.0f )
	{
		if ( ivCurrentCarat.x() > 0 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() - 1 );
		}
		if ( ivCurrentCarat.y() < g_TestChamber.GetChamberSize().y() - 1 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 135.0f && m_glfOrbitAzimuth < 225.0f )
	{
		if ( ivCurrentCarat.y() < g_TestChamber.GetChamberSize().y() - 1 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 225.0f )
	{
		if ( ivCurrentCarat.y() < g_TestChamber.GetChamberSize().y() - 1 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() + 1 );
		}
		if ( ivCurrentCarat.x() < g_TestChamber.GetChamberSize().x() - 1 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 225.0f && m_glfOrbitAzimuth < 315.0f )
	{
		if ( ivCurrentCarat.x() < g_TestChamber.GetChamberSize().x() - 1 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 315.0f )
	{
		if ( ivCurrentCarat.x() < g_TestChamber.GetChamberSize().x() - 1 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() + 1 );
		}
		if ( ivCurrentCarat.y() > 0 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() - 1 );
		}
	}

	NudgeCursor( ivCurrentCarat, block );
}

//-----------------------------------------------------------------------------
// Purpose: Move cursor forward along the horizontal floor plane
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeCursorUpAlongFloor( bool block )
{
	IntVector3D ivCurrentCarat = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;

	if ( m_glfOrbitAzimuth > 315.0f || m_glfOrbitAzimuth < 45.0f )
	{
		if ( ivCurrentCarat.y() < g_TestChamber.GetChamberSize().y() - 1 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 45.0f )
	{
		if ( ivCurrentCarat.y() < g_TestChamber.GetChamberSize().y() - 1 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() + 1 );
		}
		if ( ivCurrentCarat.x() < g_TestChamber.GetChamberSize().x() - 1 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 45.0f && m_glfOrbitAzimuth < 135.0f )
	{
		if ( ivCurrentCarat.x() < g_TestChamber.GetChamberSize().x() - 1 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 135.0f )
	{
		if ( ivCurrentCarat.x() < g_TestChamber.GetChamberSize().x() - 1 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() + 1 );
		}
		if ( ivCurrentCarat.y() > 0 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 135.0f && m_glfOrbitAzimuth < 225.0f )
	{
		if ( ivCurrentCarat.y() > 0 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 225.0f )
	{
		if ( ivCurrentCarat.y() > 0 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() - 1 );
		}
		if ( ivCurrentCarat.x() > 0 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 225.0f && m_glfOrbitAzimuth < 315.0f )
	{
		if ( ivCurrentCarat.x() > 0 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 315.0f )
	{
		if ( ivCurrentCarat.x() > 0 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() - 1 );
		}
		if ( ivCurrentCarat.y() < g_TestChamber.GetChamberSize().y() - 1 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() + 1 );
		}
	}

	NudgeCursor( ivCurrentCarat, block );
}

//-----------------------------------------------------------------------------
// Purpose: Move cursor backward along the horizontal floor plane
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeCursorDownAlongFloor( bool block )
{
	IntVector3D ivCurrentCarat = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;

	if ( m_glfOrbitAzimuth > 315.0f || m_glfOrbitAzimuth < 45.0f )
	{
		if ( ivCurrentCarat.y() > 0 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 45.0f )
	{
		if ( ivCurrentCarat.y() > 0 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() - 1 );
		}
		if ( ivCurrentCarat.x() > 0 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 45.0f && m_glfOrbitAzimuth < 135.0f )
	{
		if ( ivCurrentCarat.x() > 0 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() - 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 135.0f )
	{
		if ( ivCurrentCarat.x() > 0 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() - 1 );
		}
		if ( ivCurrentCarat.y() < g_TestChamber.GetChamberSize().y() - 1 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 135.0f && m_glfOrbitAzimuth < 225.0f )
	{
		if ( ivCurrentCarat.y() < g_TestChamber.GetChamberSize().y() - 1 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 225.0f )
	{
		if ( ivCurrentCarat.y() < g_TestChamber.GetChamberSize().y() - 1 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() + 1 );
		}
		if ( ivCurrentCarat.x() < g_TestChamber.GetChamberSize().x() - 1 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth > 225.0f && m_glfOrbitAzimuth < 315.0f )
	{
		if ( ivCurrentCarat.x() < g_TestChamber.GetChamberSize().x() - 1 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() + 1 );
		}
	}
	else if ( m_glfOrbitAzimuth == 315.0f )
	{
		if ( ivCurrentCarat.x() < g_TestChamber.GetChamberSize().x() - 1 )
		{
			ivCurrentCarat.setX( ivCurrentCarat.x() + 1 );
		}
		if ( ivCurrentCarat.y() > 0 )
		{
			ivCurrentCarat.setY( ivCurrentCarat.y() - 1 );
		}
	}

	NudgeCursor( ivCurrentCarat, block );
}

//-----------------------------------------------------------------------------
// Purpose: Move cursor up by one voxel along +Z
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeCursorZPos( bool block )
{
	IntVector3D ivCurrentCarat = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;
	if ( ivCurrentCarat.z() < g_TestChamber.GetChamberSize().z() - 1 )
	{
		ivCurrentCarat.setZ( ivCurrentCarat.z() + 1 );
		NudgeCursor( ivCurrentCarat, block );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Move cursor down by one voxel along -Z
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeCursorZNeg( bool block )
{
	IntVector3D ivCurrentCarat = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;
	if ( ivCurrentCarat.z() > 0 )
	{
		ivCurrentCarat.setZ( ivCurrentCarat.z() - 1 );
		NudgeCursor( ivCurrentCarat, block );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Apply kinetic view pan/zoom/orbit keyboard impulses
//-----------------------------------------------------------------------------
void CQP2EditorViewport::NudgeViewUp( void )
{
	m_vecKineticFlickPanDelta.setY( m_vecKineticFlickPanDelta.y() + (float)height() * -0.0028f );
}

void CQP2EditorViewport::NudgeViewDown( void )
{
	m_vecKineticFlickPanDelta.setY( m_vecKineticFlickPanDelta.y() + (float)height() * 0.0028f );
}

void CQP2EditorViewport::NudgeViewLeft( void )
{
	m_vecKineticFlickPanDelta.setX( m_vecKineticFlickPanDelta.x() + (float)width() * 0.003f );
}

void CQP2EditorViewport::NudgeViewRight( void )
{
	m_vecKineticFlickPanDelta.setX( m_vecKineticFlickPanDelta.x() + (float)width() * -0.003f );
}

void CQP2EditorViewport::NudgeViewIn( void )
{
	m_vecKineticFlickZoomDelta.setY( m_vecKineticFlickZoomDelta.y() + (float)height() * 0.002f );
}

void CQP2EditorViewport::NudgeViewOut( void )
{
	m_vecKineticFlickZoomDelta.setY( m_vecKineticFlickZoomDelta.y() + (float)height() * -0.002f );
}

void CQP2EditorViewport::NudgeViewOrbitLeft( void )
{
	m_vecKineticFlickOrbitDelta.setX( m_vecKineticFlickOrbitDelta.x() + (float)width() * 0.0025f );
}

void CQP2EditorViewport::NudgeViewOrbitRight( void )
{
	m_vecKineticFlickOrbitDelta.setX( m_vecKineticFlickOrbitDelta.x() + (float)width() * -0.0025f );
}

void CQP2EditorViewport::NudgeViewOrbitUp( void )
{
	m_vecKineticFlickOrbitDelta.setY( m_vecKineticFlickOrbitDelta.y() + (float)height() * 0.0025f );
}

void CQP2EditorViewport::NudgeViewOrbitDown( void )
{
	m_vecKineticFlickOrbitDelta.setY( m_vecKineticFlickOrbitDelta.y() + (float)height() * -0.0025f );
}

//-----------------------------------------------------------------------------
// Purpose: Reset camera angles, zoom, pivot, and operation state to defaults
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ViewReset( void )
{
	m_glfOrbitAzimuth = 22.5f;
	m_glfOrbitInclination = 24.0f;
	m_glfZoomFactor = 39.0f;
	ZeroKineticMotion();
	ResetMainCameraPivot();
	g_nOpState = OPRT_READY;
}

//-----------------------------------------------------------------------------
// Purpose: Select the entire test chamber volume
//-----------------------------------------------------------------------------
void CQP2EditorViewport::SelectAllVolume( void )
{
	g_TestChamber.SetSelectionAllVolume();
}

//-----------------------------------------------------------------------------
// Purpose: Enter target-picking mode to connect the selected item
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ConnectSelectedTo( void )
{
	if ( g_TestChamber.IsAtCurrentCarat( g_TestChamber.m_carat.GetStartCarat().m_ivVoxelPos ) )
	{
		m_pGamePieceConnectStart = g_ItemManager.GetSelectedItem();
		if ( m_pGamePieceConnectStart )
		{
			m_UI.BeginConnectionView();
			g_nOpState = VWPT_CREATECONNECTIONPICKTARGET;
			setCursor( Qt::CrossCursor );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Extrude the selected surface inward into solid geometry
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ExtrudeToSolid( void )
{
	CActionFactory::Get()->BeginExtrusionActions();
	if ( !g_TestChamber.ExtrudeSolid() )
	{
		m_flItemsBlockingExtrusionTimer = 2.0f;
	}
	CActionFactory::Get()->EndExtrusionActions();
}

//-----------------------------------------------------------------------------
// Purpose: Extrude (carve) the selected surface outward into open space
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ExtrudeToVoid( void )
{
	CActionFactory::Get()->BeginExtrusionActions();
	if ( !g_TestChamber.ExtrudeVoid() )
	{
		m_flItemsBlockingExtrusionTimer = 2.0f;
	}
	CActionFactory::Get()->EndExtrusionActions();
}

//-----------------------------------------------------------------------------
// Purpose: Record an undoable camera pivot translation action
//-----------------------------------------------------------------------------
void CQP2EditorViewport::MoveMainCameraPivot( const QVector3D &vDirection )
{
	CMoveCamera *pMoveWorld = new CMoveCamera( m_MainCamera.vPivot, m_MainCamera.vPivot + vDirection );
	CActionFactory::Get()->AddAction( pMoveWorld );
}

//-----------------------------------------------------------------------------
// Purpose: Fill the selected volume with solid voxels and clamp carat bounds
//-----------------------------------------------------------------------------
void CQP2EditorViewport::SetSelectionToSolid( void )
{
	g_TestChamber.SetSelectionTo( g_TestChamber.m_carat.GetMins(), g_TestChamber.m_carat.GetMaxs(), true, true, false );
	g_TestChamber.FixUpWorldSize();
	g_ItemManager.ItemsNeedUpdating();

	IntVector3D ivNewMins = g_TestChamber.m_carat.GetMins();
	IntVector3D ivNewMaxs = g_TestChamber.m_carat.GetMaxs();
	IntVector3D ivMinBound( 0, 0, 0 );
	IntVector3D ivMaxBound = g_TestChamber.GetChamberSize() - IntVector3D( 1, 1, 1 );
	ClampIntVector3D( ivMinBound, ivNewMins, ivMaxBound );
	ClampIntVector3D( ivMinBound, ivNewMaxs, ivMaxBound );
	g_TestChamber.MoveCarat( ivNewMins, ORIENTATION_Z_POS, ivNewMaxs, ORIENTATION_Z_NEG );
}

//-----------------------------------------------------------------------------
// Purpose: Carve the selected volume to void
//-----------------------------------------------------------------------------
void CQP2EditorViewport::SetSelectionToVoid( void )
{
	g_TestChamber.DeleteSelection( false );
}

//-----------------------------------------------------------------------------
// Purpose: Make current selection solid (extrude if surface, fill if volume)
//-----------------------------------------------------------------------------
void CQP2EditorViewport::SelectionSolid( void )
{
	if ( !g_TestChamber.IsSelectingEverything() )
	{
		g_ItemManager.EmitSound( SOUND_EXTRUDE );
		if ( g_TestChamber.m_carat.IsSurfaceSelection() )
		{
			ExtrudeToSolid();
		}
		else
		{
			SetSelectionToSolid();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Make current selection void (carve if surface, delete if volume)
//-----------------------------------------------------------------------------
void CQP2EditorViewport::SelectionVoid( void )
{
	g_ItemManager.EmitSound( SOUND_CARVE );
	if ( g_TestChamber.m_carat.IsSurfaceSelection() )
	{
		ExtrudeToVoid();
	}
	else
	{
		SetSelectionToVoid();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Delete the selected item or all items inside the current carat volume
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DeleteItemsInSelection( void )
{
	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	if ( IsItemBeingCreated() )
	{
		CancelCurrentAction();
	}
	else if ( pItem && pItem->IsDeletable() )
	{
		CAddObject *pRemoveObject = new CAddObject( false, pItem );
		CActionFactory::Get()->AddAction( pRemoveObject );
		pItem->EmitSound( SOUND_DELETED );
		if ( pItem->IsMarkedAsDeleted() )
		{
			pItem->DeleteAllConnectionsOfType( CONNECTION_TYPE_ANY );
		}
		CSelectItem *pSelectItem = new CSelectItem( pItem, SELECT_STATE_UNSELECTED );
		CActionFactory::Get()->AddAction( pSelectItem );
	}
	else
	{
		g_TestChamber.DeleteSelection( true );
	}

	g_ItemManager.ItemsNeedUpdating();
}

//-----------------------------------------------------------------------------
// Purpose: Convert an in-progress item move into a copy-drag operation
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ReviseItemMoveInProgressToCopy( void )
{
	CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
	if ( pSelectedItem && pSelectedItem->IsDroppedIn() && pSelectedItem->m_pItemData->m_bCopyable )
	{
		IntVector3D ivCurrentInProgressMovePos = g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos;
		IntVector3D ivCurrentInProgressNormal = g_ivSurfaceNormals[g_TestChamber.m_carat.GetCurrentCarat().m_planeSide];
		QString sType = pSelectedItem->m_pItemData->m_strType;
		IntVector3D ivVoxelPos = pSelectedItem->GetVoxelPos();
		IntVector3D ivUp = pSelectedItem->GetUp();
		IntVector3D ivAngles = pSelectedItem->GetAngles();

		CActionFactory::Get()->AbortPending();

		CEditorItemBase *pCopy = g_ItemManager.CopyItem( pSelectedItem );
		pCopy->OnMoveStart();

		CMoveObject *pMoveObject = new CMoveObject( pCopy, true );
		pCopy->SetGroupValidPos( ivCurrentInProgressMovePos, ivCurrentInProgressNormal );
		pCopy->SetAngles( ivAngles );
		pMoveObject->SetEndData();
		CActionFactory::Get()->AddAction( pMoveObject );

		Orientation_t side = NormalSurface( ivCurrentInProgressNormal );
		g_TestChamber.MoveCarat( ivCurrentInProgressMovePos, side, ivCurrentInProgressMovePos, side );
		g_ItemManager.SetSelectedItem( pCopy );
		m_bMoveRevisedToCopy = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Stamp a copy of the currently dragged copy item in place
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ReviseItemCopyInProgressToStampCopy( void )
{
	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	if ( pItem )
	{
		CEditorItemBase *pCopy = g_ItemManager.CopyItem( pItem );
		g_ItemManager.SetSelectedItem( pCopy );
		pCopy->OnMoveStart();
		m_bItemStamped = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Toggle or invert portalability on the selected surface or volume
//-----------------------------------------------------------------------------
void CQP2EditorViewport::SetSelectionPortalableToggle( bool invert )
{
	if ( g_TestChamber.m_carat.IsSurfaceSelection() )
	{
		float portalability = g_TestChamber.SelectionPortalabilityFactor( false );
		if ( invert )
		{
			g_TestChamber.SetSelectionSurfacePortalableInvert();
		}
		else if ( portalability == 0.0f )
		{
			g_TestChamber.SetSelectionSurfacePortalable( true );
		}
		else
		{
			g_TestChamber.SetSelectionSurfacePortalable( false );
		}
	}
	else
	{
		float portalability = g_TestChamber.SelectionPortalabilityFactor( true );
		if ( invert )
		{
			g_TestChamber.SetSelectionVolumePortalableInvert();
		}
		else if ( portalability == 0.0f )
		{
			g_TestChamber.SetSelectionVolumePortalable( true );
		}
		else
		{
			g_TestChamber.SetSelectionVolumePortalable( false );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Explicitly set portalability on the selected surface or volume
//-----------------------------------------------------------------------------
void CQP2EditorViewport::SetSelectionPortalable( bool bPortalable )
{
	if ( g_TestChamber.m_carat.IsSurfaceSelection() )
	{
		g_TestChamber.SetSelectionSurfacePortalable( bPortalable );
	}
	else
	{
		g_TestChamber.SetSelectionVolumePortalable( bPortalable );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Close menus and undo the most recent action (or cancel pending action)
//-----------------------------------------------------------------------------
void CQP2EditorViewport::UndoActions( void )
{
	CloseMenus();
	if ( !CancelPendingActions() )
	{
		CActionFactory::Get()->UndoActions();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Close menus and redo the most recently undone action
//-----------------------------------------------------------------------------
void CQP2EditorViewport::RedoActions( void )
{
	CloseMenus();
	CActionFactory::Get()->RedoActions();
}

//-----------------------------------------------------------------------------
// Purpose: Capture a synchronous screenshot of the viewport
//-----------------------------------------------------------------------------
bool CQP2EditorViewport::ScreenCapture( const QString &strImageName )
{
	return g_PuzzleMaker.TakeScreenshotSync( strImageName );
}

//-----------------------------------------------------------------------------
// Purpose: Set auto-saving indicator flag
//-----------------------------------------------------------------------------
void CQP2EditorViewport::SetAutoSaving( bool bIsAutoSaving )
{
	m_bIsAutoSaving = bIsAutoSaving;
}

//-----------------------------------------------------------------------------
// Purpose: Draw auto-save status text overlay (no-op in retail build)
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawAutoSaveText( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Per-frame viewport UI resize, UI update, and camera animation tick
//-----------------------------------------------------------------------------
void CQP2EditorViewport::FrameUpdate( void )
{
	m_nCurWidth = width();
	m_nCurHeight = height();

	if ( m_nCurWidth != m_nPrevWidth || m_nCurHeight != m_nPrevHeight )
	{
		m_UI.Resize( m_nCurWidth, m_nCurHeight );
		m_nPrevWidth = m_nCurWidth;
		m_nPrevHeight = m_nCurHeight;
	}

	if ( m_bIsUIShown )
	{
		m_UI.Update();
	}

	UpdateAnimatedMotion();
}

//-----------------------------------------------------------------------------
// Purpose: Render the 2D orthographic editor UI overlay
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawUI( void )
{
	glMatrixMode( GL_PROJECTION );
	glPushMatrix();
	glLoadIdentity();
	glOrtho( 0.0, (double)m_nCurWidth, 0.0, (double)m_nCurHeight, -1.0, 1.0 );

	glMatrixMode( GL_VIEW );
	glPushMatrix();
	glLoadIdentity();

	glDepthFunc( GL_ALWAYS );
	glEnable( GL_BLEND );
	m_UI.Render();
	glDisable( GL_BLEND );
	glDepthFunc( GL_LESS );

	glPopMatrix();
	glMatrixMode( GL_PROJECTION );
	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Draw a 2D textured screen-space quad in top-left origin coordinates
//-----------------------------------------------------------------------------
void CQP2EditorViewport::Draw2DTexturedQuad( int x, int y, int width, int height, unsigned int uiTextureID, QColor color )
{
	int y1 = m_nCurHeight - y - height;
	int x2 = x + width;
	int y2 = m_nCurHeight - y;

	glEnable( GL_TEXTURE_2D );
	glBindTexture( GL_TEXTURE_2D, uiTextureID );
	qglColor( color );
	glBegin( GL_QUADS, 1 );
	glTexCoord2f( 0.0f, 0.0f );
	glVertex3f( (float)x, (float)y1, 0.0f );
	glTexCoord2f( 1.0f, 0.0f );
	glVertex3f( (float)x2, (float)y1, 0.0f );
	glTexCoord2f( 1.0f, 1.0f );
	glVertex3f( (float)x2, (float)y2, 0.0f );
	glTexCoord2f( 0.0f, 1.0f );
	glVertex3f( (float)x, (float)y2, 0.0f );
	glEnd();
	glDisable( GL_TEXTURE_2D );
}

//-----------------------------------------------------------------------------
// Purpose: Draw a solid-filled 2D screen-space quad
//-----------------------------------------------------------------------------
void CQP2EditorViewport::Draw2DQuadFilled( int x, int y, int width, int height, QColor color )
{
	int y1 = m_nCurHeight - y - height;
	int x2 = x + width;
	int y2 = m_nCurHeight - y;

	qglColor( color );
	glBegin( GL_QUADS, 1 );
	glVertex3f( (float)x, (float)y1, 0.0f );
	glVertex3f( (float)x2, (float)y1, 0.0f );
	glVertex3f( (float)x2, (float)y2, 0.0f );
	glVertex3f( (float)x, (float)y2, 0.0f );
	glEnd();
}

//-----------------------------------------------------------------------------
// Purpose: Draw a 1-pixel 2D screen-space line
//-----------------------------------------------------------------------------
void CQP2EditorViewport::Draw2DLine( int xStart, int yStart, int xEnd, int yEnd, const QColor &color )
{
	int y1 = m_nCurHeight - yStart;
	int y2 = m_nCurHeight - yEnd;

	glPushMatrix();
	glTranslatef( 0.5f, 0.5f, 0.0f );
	glBeginLines( 1, 1 );
	DrawLine( QVector3D( (float)xStart, (float)y1, 0.0f ), QVector3D( (float)xEnd, (float)y2, 0.0f ), color, color, true );
	glEnd();
	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Draw an axis-aligned 2D line with pixel thickness as a filled quad
//-----------------------------------------------------------------------------
void CQP2EditorViewport::Draw2DLineThickAxisAligned( int xStart, int yStart, int xEnd, int yEnd, int nThickness, const QColor &color )
{
	int x1 = qMin( xStart, xEnd ) - nThickness / 2;
	int y1 = qMin( yStart, yEnd ) - nThickness / 2;
	int width = qAbs( xEnd - xStart );
	int height = qAbs( yEnd - yStart );

	if ( width == 0 )
	{
		width = nThickness;
	}
	else if ( height == 0 )
	{
		height = nThickness;
	}

	Draw2DQuadFilled( x1, y1, width, height, color );
}

//-----------------------------------------------------------------------------
// Purpose: Draw a 1-pixel 2D screen-space rectangle outline
//-----------------------------------------------------------------------------
void CQP2EditorViewport::Draw2DBoxOutline( int x, int y, int width, int height, const QColor &color )
{
	int y1 = m_nCurHeight - y - height;
	int x2 = x + width;
	int y2 = m_nCurHeight - y;

	glPushMatrix();
	glTranslatef( 0.5f, 0.5f, 0.0f );
	glBeginLines( 4, 1 );
	DrawLine( QVector3D( (float)x, (float)y1, 0.0f ), QVector3D( (float)x2, (float)y1, 0.0f ), color, color, true );
	DrawLine( QVector3D( (float)x2, (float)y1, 0.0f ), QVector3D( (float)x2, (float)y2, 0.0f ), color, color, true );
	DrawLine( QVector3D( (float)x2, (float)y2, 0.0f ), QVector3D( (float)x, (float)y2, 0.0f ), color, color, true );
	DrawLine( QVector3D( (float)x, (float)y2, 0.0f ), QVector3D( (float)x, (float)y1, 0.0f ), color, color, true );
	glEnd();
	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Draw a solid-filled 2D screen-space triangle
//-----------------------------------------------------------------------------
void CQP2EditorViewport::Draw2DTriangleFilled( int x1, int y1, int x2, int y2, int x3, int y3, const QColor &color )
{
	qglColor( color );
	glBegin( GL_TRIANGLES, 1 );
	glVertex3f( (float)x1, (float)( m_nCurHeight - y1 ), 0.0f );
	glVertex3f( (float)x2, (float)( m_nCurHeight - y2 ), 0.0f );
	glVertex3f( (float)x3, (float)( m_nCurHeight - y3 ), 0.0f );
	glEnd();
}

//-----------------------------------------------------------------------------
// Purpose: Show the in-game editor UI overlay
//-----------------------------------------------------------------------------
void CQP2EditorViewport::ShowInGameUI( void )
{
	m_bIsUIShown = true;
}

//-----------------------------------------------------------------------------
// Purpose: Hide the in-game editor UI overlay
//-----------------------------------------------------------------------------
void CQP2EditorViewport::HideInGameUI( void )
{
	m_bIsUIShown = false;
}

//-----------------------------------------------------------------------------
// Purpose: Draw 2D UI text pass (no-op in retail build)
//-----------------------------------------------------------------------------
void CQP2EditorViewport::DrawUIText( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Get the configured zoom-to-mouse mode
//-----------------------------------------------------------------------------
int CQP2EditorViewport::GetZoomToMouseMode( void )
{
	return m_nZoomToMouseMode;
}
