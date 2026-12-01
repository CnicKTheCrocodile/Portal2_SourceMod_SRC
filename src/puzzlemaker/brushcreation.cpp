//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: VMF brush & trigger solid builders for editor items and goo
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "brushcreation.h"
#include "datamodel.h"
#include "utils.h"

//-----------------------------------------------------------------------------
// Standard texture paths for generated brushes
//-----------------------------------------------------------------------------
static const QString HULL_EDGE_TEXTURE( "ANIM_WP/FRAMEWORK/SQUAREBEAMS" );
static const QString HULL_INWARD_TEXTURE( "ANIM_WP/FRAMEWORK/BACKPANELS_CHEAP" );
static const QString NODRAW_TEXTURE( "TOOLS/TOOLSNODRAW" );
static const QString PEDESTAL_EDGE_TEXTURE( "PLASTIC/PLASTICWALL004A" );
static const QString PEDESTAL_TOP_TEXTURE( "METAL/BLACK_FLOOR_METAL_001C" );
static const QString FIZZLER_EDGE_TEXTURE( "EFFECTS/FIZZLER_CENTER" );
static const QString INVISIBLE_TRIGGER_TEXTURE( "TOOLS/TOOLSTRIGGER" );

//-----------------------------------------------------------------------------
// Purpose: Create a trigger solid spanning a goo volume with a top inset
//-----------------------------------------------------------------------------
void CreateGooTrigger( const IntVector3D &ivVoxelStart, const IntVector3D &ivVoxelEnd, float flTopOffset, ExportLimitData_t &exportLimit, QString *pOutput )
{
	IntVector3D ivMins = GetMins( ivVoxelStart, ivVoxelEnd );
	IntVector3D ivMaxs = GetMaxs( ivVoxelStart, ivVoxelEnd );
	ivMaxs += IntVector3D( 1, 1, 1 );

	IntVector3D ivStart = ivMins * 128;
	IntVector3D ivEnd = ivMaxs * 128;
	ivEnd.setZ( ivEnd.z() + (int)( flTopOffset * -128.0f ) );

	CExportSolid triggerSolid;
	for ( int i = 0; i < 6; ++i )
	{
		triggerSolid.planes[i].SetMaterial( INVISIBLE_TRIGGER_TEXTURE );
	}

	triggerSolid.GenerateRectangularSolid( ivStart.ToQVector3D(), ivEnd.ToQVector3D() );
	triggerSolid.Export( exportLimit, pOutput );
}

//-----------------------------------------------------------------------------
// Purpose: Create a goo brush (exposed water surface or submerged bottom block)
//-----------------------------------------------------------------------------
void CreateGooSolid( const IntVector3D &ivVoxelStart, const IntVector3D &ivVoxelEnd, bool bTopExposed, bool bMultipleGooHeights, ExportLimitData_t &exportLimit, QString *pOutput )
{
	IntVector3D ivMins = GetMins( ivVoxelStart, ivVoxelEnd );
	IntVector3D ivMaxs = GetMaxs( ivVoxelStart, ivVoxelEnd );
	ivMaxs += IntVector3D( 1, 1, 1 );

	IntVector3D ivStart = ivMins * 128;
	IntVector3D ivEnd = ivMaxs * 128;

	if ( bTopExposed )
	{
		ivEnd.setZ( ivEnd.z() - 32 );
	}

	CExportSolid gooSolid;
	for ( int i = 0; i < 6; ++i )
	{
		if ( bTopExposed )
		{
			gooSolid.planes[i].SetMaterial( QString( "TOOLS/TOOLSNODRAW" ) );
		}
		else
		{
			gooSolid.planes[i].SetMaterial( QString( "metal/black_wall_metal_002b" ) );
		}
	}

	if ( bTopExposed )
	{
		QString strMaterial = bMultipleGooHeights ? QString( "nature/toxicslime_puzzlemaker_cheap" ) : QString( "NATURE/TOXICSLIME_A2_BRIDGE_INTRO" );
		gooSolid.planes[0].SetMaterial( strMaterial, ALIGN_GOO );
	}

	gooSolid.GenerateRectangularSolid( ivStart.ToQVector3D(), ivEnd.ToQVector3D() );
	gooSolid.Export( exportLimit, pOutput );
}

//-----------------------------------------------------------------------------
// Purpose: Get canonical forward vector for an embedding hull face normal
//-----------------------------------------------------------------------------
const IntVector3D &GetForwardForEmbeddingHullPlane( const IntVector3D &ivNormal )
{
	Orientation_t planeOrientation = NormalSurface( ivNormal );

	static IntVector3D vForwardForEmbeddingHullPlanes[ORIENTATION_COUNT] =
	{
		IntVector3D( 0,  1,  0 ),
		IntVector3D( 0,  0, -1 ),
		IntVector3D( 0,  1,  0 ),
		IntVector3D( 0,  1,  0 ),
		IntVector3D( 0,  0,  1 ),
		IntVector3D( 0, -1,  0 ),
	};

	return vForwardForEmbeddingHullPlanes[planeOrientation];
}

//-----------------------------------------------------------------------------
// Purpose: Generate beveled embedding hull brushes around an embedded item
//-----------------------------------------------------------------------------
void GenerateEmbeddingHull( CEditorItemBase *pItem, ExportLimitData_t &exportLimit, QString *pOutput )
{
	const CEditorItemFactory::OccupiedVoxelVector *pvEmbeddedVoxels = pItem->GetTransformedCollisionVoxels();
	static const IntVector3D ivDimensions( 128, 128, 4 );

	for ( int i = 0; i < pvEmbeddedVoxels->size(); ++i )
	{
		const CEditorItemFactory::OccupiedVoxel &voxData = pvEmbeddedVoxels->at( i );
		if ( !voxData.IsEmbedded() )
		{
			continue;
		}

		for ( int j = 0; j < ORIENTATION_COUNT; ++j )
		{
			const IntVector3D &ivVoxelPos = voxData.m_ivPos;
			const IntVector3D &ivNormal = g_ivSurfaceNormals[j];

			const QVector< CollisionEntry_t > *pCollisionEntries = g_TestChamber.GetVoxelExtraData( ivVoxelPos + ivNormal ).GetCollisionEntries();
			bool bEmbedFound = false;
			if ( pCollisionEntries )
			{
				for ( int k = 0; k < pCollisionEntries->size(); ++k )
				{
					if ( pCollisionEntries->at( k ).m_pItem == pItem )
					{
						bEmbedFound = true;
						break;
					}
				}
			}

			if ( !bEmbedFound )
			{
				IntVector3D ivCenter = ( ivVoxelPos * 128 ) + ( ivNormal * 64 ) + IntVector3D( 64, 64, 64 );

				bool bIsGoo = g_TestChamber.IsGoo( ivVoxelPos + ivNormal );
				bool bSmallGrid = bIsGoo || g_TestChamber.HasSmallGridItem( ivVoxelPos, (Orientation_t)j );
				bool bIsPortalable = !bIsGoo && g_TestChamber.IsPortalableSide( ivVoxelPos + ivNormal, (Orientation_t)j );
				MaterialGridType_t gridType = bSmallGrid ? GRID_4x4 : GRID_DEFAULT;

				QString strMaterial = g_TestChamber.GetSurfaceMaterial( (Orientation_t)j, bIsPortalable, gridType );
				const IntVector3D &ivForward = GetForwardForEmbeddingHullPlane( ivNormal );

				CExportSolid hullSolid;
				GenerateEmbeddingHullSolid( ivCenter, ivNormal, ivForward, ivDimensions, strMaterial, ivVoxelPos, hullSolid );
				hullSolid.Export( exportLimit, pOutput );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Build a single beveled embedding hull face solid
//-----------------------------------------------------------------------------
void GenerateEmbeddingHullSolid( const IntVector3D &ivCenter, const IntVector3D &ivNormal, const IntVector3D &ivForward, const IntVector3D &ivDimensions, const QString &strMaterial, const IntVector3D &ivVoxelPos, CExportSolid &solid )
{
	Orientation_t side = NormalSurface( ivNormal );

	solid.planes[0].SetMaterial( strMaterial, ALIGN_TOP_LEFT );
	solid.planes[0].m_nSmoothingGroup = 0;

	solid.planes[1].SetMaterial( HULL_INWARD_TEXTURE, ALIGN_FIT );
	solid.planes[1].m_nSmoothingGroup = 2;

	for ( int i = 2; i < 6; ++i )
	{
		solid.planes[i].SetMaterial( HULL_EDGE_TEXTURE, ALIGN_BEVELED_EDGE );
		solid.planes[i].m_nSmoothingGroup = 2;
	}

	solid.GenerateRectangularSolid( ivCenter.ToQVector3D(), ivNormal.ToQVector3D(), ivForward.ToQVector3D(), ivDimensions.ToQVector3D(), true );

	if ( ivDimensions.x() == 128 && ivDimensions.y() == 128 )
	{
		solid.planes[0].m_uiFaceID = g_TestChamber.GetExportIDForVoxelSurface( ivVoxelPos.x(), ivVoxelPos.y(), ivVoxelPos.z(), side );
	}
	else
	{
		solid.planes[0].m_uiFaceID = g_TestChamber.AddAdditionalFace( ivVoxelPos, side );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Build a flip panel brush (portalable front, non-portalable back)
//-----------------------------------------------------------------------------
void GenerateFlipPanelBrush( const IntVector3D &ivCenter, const IntVector3D &ivNormal, const IntVector3D &ivForward, const IntVector3D &ivDimensions, const IntVector3D &ivVoxelPos, CExportSolid &solid )
{
	Orientation_t side = NormalSurface( ivNormal );

	solid.planes[0].SetMaterial( g_TestChamber.GetSurfaceMaterial( NormalSurface( ivNormal ), true, GRID_DEFAULT ), ALIGN_FIT );
	solid.planes[0].m_nSmoothingGroup = 0;

	solid.planes[1].SetMaterial( g_TestChamber.GetSurfaceMaterial( NormalSurface( ivNormal ), false, GRID_DEFAULT ), ALIGN_FIT );
	solid.planes[1].m_nSmoothingGroup = 0;

	for ( int i = 2; i < 6; ++i )
	{
		solid.planes[i].SetMaterial( HULL_EDGE_TEXTURE, ALIGN_DOOR_EDGE );
		solid.planes[i].m_nSmoothingGroup = 2;
	}

	solid.GenerateRectangularSolid( ivCenter.ToQVector3D(), ivNormal.ToQVector3D(), ivForward.ToQVector3D(), ivDimensions.ToQVector3D(), false );

	solid.planes[0].m_uiFaceID = g_TestChamber.GetExportIDForVoxelSurface( ivVoxelPos.x(), ivVoxelPos.y(), ivVoxelPos.z(), side );
}

//-----------------------------------------------------------------------------
// Purpose: Build a fizzler field solid
//-----------------------------------------------------------------------------
void GenerateFizzlerSolid( const IntVector3D &ivCenter, const IntVector3D &ivNormal, const IntVector3D &ivForward, const IntVector3D &ivDimensions, const QString &strMaterial, CExportSolid &solid )
{
	for ( int i = 0; i < 6; ++i )
	{
		solid.planes[i].m_Texture.width = 1024.0f;
		solid.planes[i].m_Texture.height = 1024.0f;
	}

	solid.planes[0].SetMaterial( strMaterial, ALIGN_FIZZLER );
	solid.planes[1].SetMaterial( strMaterial, ALIGN_FIZZLER );
	solid.planes[2].SetMaterial( FIZZLER_EDGE_TEXTURE, ALIGN_TOP_LEFT );
	solid.planes[3].SetMaterial( FIZZLER_EDGE_TEXTURE, ALIGN_TOP_LEFT );
	solid.planes[4].SetMaterial( NODRAW_TEXTURE, ALIGN_TOP_LEFT );
	solid.planes[5].SetMaterial( NODRAW_TEXTURE, ALIGN_TOP_LEFT );

	solid.GenerateRectangularSolid( ivCenter.ToQVector3D(), ivNormal.ToQVector3D(), ivForward.ToQVector3D(), ivDimensions.ToQVector3D(), false );
}

//-----------------------------------------------------------------------------
// Purpose: Build a glass or grating barrier solid
//-----------------------------------------------------------------------------
void GenerateBarrierSolid( const IntVector3D &ivCenter, const IntVector3D &ivNormal, const IntVector3D &ivForward, const QVector3D &vecDimensions, const QString &strMaterial, CExportSolid &solid, PlaneTextureAlignment_t alignment )
{
	solid.planes[0].SetMaterial( strMaterial, alignment );
	solid.planes[1].SetMaterial( strMaterial, alignment );

	for ( int i = 2; i < 6; ++i )
	{
		solid.planes[i].SetMaterial( NODRAW_TEXTURE, ALIGN_TOP_LEFT );
	}

	solid.GenerateRectangularSolid( ivCenter.ToQVector3D(), ivNormal.ToQVector3D(), ivForward.ToQVector3D(), vecDimensions, false );
}

//-----------------------------------------------------------------------------
// Purpose: Build a pedestal / raised platform solid
//-----------------------------------------------------------------------------
void GeneratePedestalSolid( const IntVector3D &ivCenter, const IntVector3D &ivNormal, const IntVector3D &ivForward, const IntVector3D &ivDimensions, CExportSolid &solid )
{
	solid.planes[0].SetMaterial( PEDESTAL_TOP_TEXTURE, ALIGN_TOP_LEFT );
	solid.planes[1].SetMaterial( NODRAW_TEXTURE, ALIGN_TOP_LEFT );

	for ( int i = 2; i < 6; ++i )
	{
		solid.planes[i].SetMaterial( PEDESTAL_EDGE_TEXTURE, ALIGN_PEDESTAL );
	}

	for ( int i = 0; i < 6; ++i )
	{
		solid.planes[i].m_nSmoothingGroup = 2;
	}

	Orientation_t solidOrientation = NormalSurface( ivNormal );
	switch ( solidOrientation )
	{
	case ORIENTATION_X_POS:
	case ORIENTATION_X_NEG:
		solid.planes[2].m_Texture.rotate = 90.0f;
		solid.planes[3].m_Texture.rotate = 90.0f;
		solid.planes[4].m_Texture.rotate = 90.0f;
		solid.planes[5].m_Texture.rotate = 90.0f;
		break;

	case ORIENTATION_Y_POS:
	case ORIENTATION_Y_NEG:
		if ( qAbs( ivForward.x() ) == 1 )
		{
			solid.planes[2].m_Texture.rotate = 90.0f;
			solid.planes[3].m_Texture.rotate = 90.0f;
		}
		else
		{
			solid.planes[4].m_Texture.rotate = 90.0f;
			solid.planes[5].m_Texture.rotate = 90.0f;
		}
		break;

	default:
		break;
	}

	solid.GenerateRectangularSolid( ivCenter.ToQVector3D(), ivNormal.ToQVector3D(), ivForward.ToQVector3D(), ivDimensions.ToQVector3D(), false );
}

//-----------------------------------------------------------------------------
// Purpose: Build a laser field visual brush or hurt trigger solid
//-----------------------------------------------------------------------------
void GenerateLaserFieldSolid( const IntVector3D &ivCenter, const IntVector3D &ivNormal, const IntVector3D &ivForward, const IntVector3D &ivDimensions, const QString &strMaterial, CExportSolid &solid, bool bTrigger )
{
	if ( bTrigger )
	{
		for ( int i = 0; i < 6; ++i )
		{
			solid.planes[i].SetMaterial( strMaterial, ALIGN_TOP_LEFT );
		}
	}
	else
	{
		solid.planes[0].SetMaterial( strMaterial, ALIGN_LASER_FIELD );
		solid.planes[1].SetMaterial( strMaterial, ALIGN_LASER_FIELD );

		for ( int i = 2; i < 6; ++i )
		{
			solid.planes[i].SetMaterial( NODRAW_TEXTURE, ALIGN_TOP_LEFT );
		}
	}

	solid.GenerateRectangularSolid( ivCenter.ToQVector3D(), ivNormal.ToQVector3D(), ivForward.ToQVector3D(), ivDimensions.ToQVector3D(), false );
}

//-----------------------------------------------------------------------------
// Purpose: Build an invisible trigger solid centered around ivCenter
//-----------------------------------------------------------------------------
void GenerateInvisibleTriggerSolid( const IntVector3D &ivCenter, const IntVector3D &ivNormal, const IntVector3D &ivForward, const IntVector3D &ivDimensions, CExportSolid &solid )
{
	for ( int i = 0; i < 6; ++i )
	{
		solid.planes[i].SetMaterial( INVISIBLE_TRIGGER_TEXTURE, ALIGN_TOP_LEFT );
	}

	QVector3D vFrontPlaneCenter = ivCenter.ToQVector3D() + ( ivNormal.ToQVector3D() * ( (float)ivDimensions.z() * 0.5f ) );
	solid.GenerateRectangularSolid( vFrontPlaneCenter, ivNormal.ToQVector3D(), ivForward.ToQVector3D(), ivDimensions.ToQVector3D(), false );
}
