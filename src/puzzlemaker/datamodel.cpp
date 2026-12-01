//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Voxel test chamber data model, antline graph, and VMF/P2C I/O
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "datamodel.h"
#include "actionfactory.h"
#include "actions.h"
#include "antline_texture_manager.h"
#include "brushcreation.h"
#include "editoritembase.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "editoruimanager.h"
#include "itembarrierhazard.h"
#include "itemvmfexport.h"
#include "keyvalues_qt.h"
#include "mainwindow.h"
#include "render_batch.h"
#include "render_utils.h"
#include "save_versioning.h"
#include "utils.h"
#include "viewport.h"
#include "viewportstate.h"

#define PUZZLE_APP_ID				644
#define CURRENT_SAVE_FILE_VERSION	14
#define MAX_CHAMBER_DIM				( MAX_VOXEL_DIM - 1 )
#define INITIAL_EXPORT_ID			59053

static const float DEFAULT_COMPILE_TIME = 15.0f;

double g_antLineLastUpdateTime = 0.0;
double g_antLineStartUpdateTime = 0.0;

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CVoxelTestChamber::CVoxelTestChamber( void )
	: m_flLastCompileTime( 0.0f )
{
	m_ivChamberSize = IntVector3D( 8, 6, 4 );
	ResetExportID();
}

//-----------------------------------------------------------------------------
// Purpose: Initialize default 8x6x4 starter test chamber with entry, exit,
//          and observation room items
//-----------------------------------------------------------------------------
void CVoxelTestChamber::InitializeDefaultChamber( void )
{
	for ( int x = 0; x < 8; ++x )
	{
		for ( int y = 0; y < 6; ++y )
		{
			for ( int z = 0; z < 4; ++z )
			{
				m_voxels[x][y][z].m_bSolid = false;
			}
		}
	}

	for ( int x = 0; x < MAX_CHAMBER_DIM; ++x )
	{
		for ( int y = 0; y < MAX_CHAMBER_DIM; ++y )
		{
			for ( int z = 0; z < MAX_CHAMBER_DIM; ++z )
			{
				m_voxels[x][y][z].m_bSurfacePortalable[0] = true;
				m_voxels[x][y][z].m_bSurfacePortalable[1] = true;
				m_voxels[x][y][z].m_bSurfacePortalable[2] = true;
			}
		}
	}

	for ( int y = 0; y < 6; ++y )
	{
		for ( int z = 0; z < 4; ++z )
		{
			m_voxels[8][y][z].m_bSurfacePortalable[0] = true;
		}
	}

	for ( int x = 0; x < 8; ++x )
	{
		for ( int z = 0; z < 4; ++z )
		{
			m_voxels[x][6][z].m_bSurfacePortalable[1] = true;
		}
	}

	for ( int x = 0; x < 8; ++x )
	{
		for ( int y = 0; y < 6; ++y )
		{
			m_voxels[x][y][4].m_bSurfacePortalable[2] = true;
		}
	}

	// Non-portalable entry corner
	for ( int x = 0; x < 3; ++x )
	{
		for ( int y = 0; y < 3; ++y )
		{
			for ( int z = 0; z < 3; ++z )
			{
				m_voxels[x][y][z].m_bSurfacePortalable[0] = false;
				m_voxels[x][y][z].m_bSurfacePortalable[1] = false;
				m_voxels[x][y][z].m_bSurfacePortalable[2] = false;
			}
		}
	}

	// Non-portalable exit corner
	for ( int x = 5; x < 9; ++x )
	{
		for ( int y = 5; y < 7; ++y )
		{
			for ( int z = 0; z < 2; ++z )
			{
				m_voxels[x][y][z].m_bSurfacePortalable[0] = false;
				m_voxels[x][y][z].m_bSurfacePortalable[1] = false;
				m_voxels[x][y][z].m_bSurfacePortalable[2] = false;
			}
		}
	}

	// Non-portalable ceiling
	for ( int x = 0; x < 8; ++x )
	{
		for ( int y = 0; y < 6; ++y )
		{
			SetPortalable( IntVector3D( x, y, 3 ), ORIENTATION_Z_NEG, false );
		}
	}

	ResetDirty();

	g_ItemManager.ClearData();
	CActionFactory::Get()->ClearData();

	CEditorItemBase *pItem = g_ItemManager.CreateItem( QString( "ITEM_ENTRY_DOOR" ), IntVector3D( 1, 0, 0 ), IntVector3D( -90, -90, 0 ) );
	pItem->CreateSubItemsBase();

	pItem = g_ItemManager.CreateItem( QString( "ITEM_EXIT_DOOR" ), IntVector3D( m_ivChamberSize.x() - 2, m_ivChamberSize.y() - 1, 0 ), IntVector3D( -90, 90, 0 ) );
	pItem->CreateSubItemsBase();

	pItem = g_ItemManager.CreateItem( QString( "ITEM_OBSERVATION_ROOM" ), IntVector3D( m_ivChamberSize.x() - 1, m_ivChamberSize.y() / 2 - 1, m_ivChamberSize.z() - 1 ), IntVector3D( -90, 0, 0 ) );
	pItem->CreateSubItemsBase();

	g_ItemManager.ItemsNeedUpdating();
}

//-----------------------------------------------------------------------------
// Purpose: Reset chamber to a fresh default state
//-----------------------------------------------------------------------------
void CVoxelTestChamber::NewChamber( void )
{
	InitializeEmpty();
	InitializeDefaultChamber();
	m_flLastCompileTime = DEFAULT_COMPILE_TIME;
	AntLineNeedsUpdate();
}

//-----------------------------------------------------------------------------
// Purpose: Clear all voxel solidity, goo, antline surface pointers, and
//          collision entries
//-----------------------------------------------------------------------------
void CVoxelTestChamber::InitializeEmpty( void )
{
	m_ivChamberSize = IntVector3D( 8, 6, 4 );

	for ( int x = 0; x < MAX_CHAMBER_DIM; ++x )
	{
		for ( int y = 0; y < MAX_CHAMBER_DIM; ++y )
		{
			for ( int z = 0; z < MAX_CHAMBER_DIM; ++z )
			{
				m_voxels[x][y][z].m_bSolid = false;
				m_voxels[x][y][z].m_gooState = GOO_NONE;
				for ( int s = 0; s < ORIENTATION_COUNT; ++s )
				{
					m_voxels[x][y][z].m_surfaces[s] = NULL;
				}
			}
		}
	}

	ClearAllCollisioEntries();
}

//-----------------------------------------------------------------------------
// Purpose: Debug initializer creating solid bars along the X and Y axes
//-----------------------------------------------------------------------------
void CVoxelTestChamber::InitializeAxes( void )
{
	for ( int x = 0; x < m_ivChamberSize.x(); ++x )
	{
		for ( int y = 0; y < m_ivChamberSize.y(); ++y )
		{
			for ( int z = 0; z < m_ivChamberSize.z(); ++z )
			{
				m_voxels[x][y][z].m_bSolid = false;
			}
		}
	}

	for ( int z = 0; z < m_ivChamberSize.z(); z += 3 )
	{
		for ( int x = 1; x < m_ivChamberSize.x(); ++x )
		{
			m_voxels[x][0][z].m_bSolid = true;
		}
		for ( int y = 1; y < m_ivChamberSize.y(); ++y )
		{
			m_voxels[0][y][z].m_bSolid = true;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Debug initializer randomly populating 10% of chamber voxels
//-----------------------------------------------------------------------------
void CVoxelTestChamber::InitializeRandom( void )
{
	unsigned int seed = (unsigned int)( ( __int64 )( Plat_FloatTime() * 1000.0 ) + (unsigned int)(intp)this );
	srand( seed );

	for ( int x = 0; x < m_ivChamberSize.x(); ++x )
	{
		for ( int y = 0; y < m_ivChamberSize.y(); ++y )
		{
			for ( int z = 0; z < m_ivChamberSize.z(); ++z )
			{
				float randVal = (float)rand() / (float)RAND_MAX;
				m_voxels[x][y][z].m_bSolid = ( randVal < 0.1 );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Debug initializer placing test solid boxes inside the chamber
//-----------------------------------------------------------------------------
void CVoxelTestChamber::InitializeBox( void )
{
	qDebug() << "CVoxelTestChamber::InitializeBox()" << m_ivChamberSize.x() << m_ivChamberSize.y() << m_ivChamberSize.z();

	for ( int x = 0; x < m_ivChamberSize.x(); ++x )
	{
		for ( int y = 0; y < m_ivChamberSize.y(); ++y )
		{
			for ( int z = 0; z < m_ivChamberSize.z(); ++z )
			{
				m_voxels[x][y][z].m_bSolid = false;
			}
		}
	}

	for ( int x = 0; x < 4 && x < m_ivChamberSize.x(); ++x )
	{
		for ( int y = 0; y < 4 && y < m_ivChamberSize.y(); ++y )
		{
			for ( int z = 0; z < 2 && z < m_ivChamberSize.z(); ++z )
			{
				m_voxels[x][y][z].m_bSolid = true;
			}
		}
	}

	m_voxels[0][0][2].m_bSolid = true;

	for ( int x = 1; x < 3 && x < m_ivChamberSize.x(); ++x )
	{
		for ( int y = 7; y < 8 && y < m_ivChamberSize.y(); ++y )
		{
			for ( int z = 1; z < 5 && z < m_ivChamberSize.z(); ++z )
			{
				m_voxels[x][y][z].m_bSolid = true;
			}
		}
	}

	for ( int x = 7; x < 10 && x < m_ivChamberSize.x(); ++x )
	{
		for ( int y = 6; y < 12 && y < m_ivChamberSize.y(); ++y )
		{
			for ( int z = 2; z < 6 && z < m_ivChamberSize.z(); ++z )
			{
				m_voxels[x][y][z].m_bSolid = true;
			}
		}
	}

	for ( int x = 6; x < 22; ++x )
	{
		for ( int y = 0; y < 4; ++y )
		{
			for ( int z = 6; z < 7 && z < m_ivChamberSize.z(); ++z )
			{
				m_voxels[x][y][z].m_bSolid = true;
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Recompute cached visible surface flags and packed vertex AO shading
//-----------------------------------------------------------------------------
void CVoxelTestChamber::UpdateVoxelCachedData( void )
{
	CQP2EditorViewport *pViewport = GetViewport();

	for ( int x = 0; x < m_ivChamberSize.x(); ++x )
	{
		for ( int y = 0; y < m_ivChamberSize.y(); ++y )
		{
			for ( int z = 0; z < m_ivChamberSize.z(); ++z )
			{
				IntVector3D ivVoxelPos( x, y, z );
				m_voxels[x][y][z].m_iCachedVisibleSurfaceFlag = 0;
				V_memset( m_voxels[x][y][z].m_iCachedVertexShading, 0, sizeof( m_voxels[x][y][z].m_iCachedVertexShading ) );

				if ( !IsSolid( ivVoxelPos ) )
				{
					for ( int o = 0; o < ORIENTATION_COUNT; ++o )
					{
						if ( IsSolid( ivVoxelPos - g_ivSurfaceNormals[o] ) )
						{
							m_voxels[x][y][z].m_iCachedVisibleSurfaceFlag |= ( 1 << o );

							int sw, se, ne, nw;
							pViewport->VertexShading( ivVoxelPos, (Orientation_t)o, sw, se, ne, nw );
							m_voxels[x][y][z].m_iCachedVertexShading[o] = (char)( sw | ( se << 2 ) | ( ne << 4 ) | ( nw << 6 ) );
						}
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Unpack cached 2-bit-per-corner vertex shading values for a face
//-----------------------------------------------------------------------------
void CVoxelTestChamber::GetCachedVertexShading( const IntVector3D &ivVoxelPos, Orientation_t side, int &sw, int &se, int &ne, int &nw )
{
	char vs = m_voxels[ivVoxelPos.x()][ivVoxelPos.y()][ivVoxelPos.z()].m_iCachedVertexShading[side];
	sw = vs & 3;
	se = ( vs >> 2 ) & 3;
	ne = ( vs >> 4 ) & 3;
	nw = ( (unsigned char)vs ) >> 6;
}

//-----------------------------------------------------------------------------
// Purpose: Check whether a voxel coordinate lies inside the chamber bounds
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsPositionInBound( const IntVector3D &ivPos )
{
	return ( ivPos >= IntVector3D( 0, 0, 0 ) && ivPos < m_ivChamberSize );
}

//-----------------------------------------------------------------------------
// Purpose: Check whether an axis-aligned voxel box lies inside chamber bounds
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsBoxInBound( const IntVector3D &ivMins, const IntVector3D &ivMaxs )
{
	return ( ivMins >= IntVector3D( 0, 0, 0 ) && ivMaxs < m_ivChamberSize );
}

//-----------------------------------------------------------------------------
// Purpose: Return true if voxel is solid (or outside chamber bounds)
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsSolid( const IntVector3D &ivPos )
{
	if ( !IsPositionInBound( ivPos ) )
		return true;

	return m_voxels[ivPos.x()][ivPos.y()][ivPos.z()].m_bSolid;
}

//-----------------------------------------------------------------------------
// Purpose: Return true if voxel contains deadly goo
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsGoo( const IntVector3D &ivPos )
{
	if ( !IsPositionInBound( ivPos ) )
		return false;

	return ( m_voxels[ivPos.x()][ivPos.y()][ivPos.z()].m_gooState != GOO_NONE );
}

//-----------------------------------------------------------------------------
// Purpose: Return true if the cached surface visibility bit is set for a face
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::HasSurface( const IntVector3D &ivVoxelPos, Orientation_t side )
{
	return ( ( m_voxels[ivVoxelPos.x()][ivVoxelPos.y()][ivVoxelPos.z()].m_iCachedVisibleSurfaceFlag & ( 1 << side ) ) != 0 );
}

//-----------------------------------------------------------------------------
// Purpose: Compute fraction of solid voxels inside the current selection
//-----------------------------------------------------------------------------
float CVoxelTestChamber::SelectionSolidity( void )
{
	const IntVector3D &ivMins = m_carat.GetMins();
	const IntVector3D &ivMaxs = m_carat.GetMaxs();

	float solidsCount = (float)( ( ivMaxs.x() - ivMins.x() + 1 ) * ( ivMaxs.y() - ivMins.y() + 1 ) * ( ivMaxs.z() - ivMins.z() + 1 ) );
	float foundSolids = 0.0f;

	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				if ( m_voxels[x][y][z].m_bSolid )
				{
					foundSolids += 1.0f;
				}
			}
		}
	}

	return foundSolids / solidsCount;
}

//-----------------------------------------------------------------------------
// Purpose: Compute portalability fraction for the current selection
//-----------------------------------------------------------------------------
float CVoxelTestChamber::SelectionPortalabilityFactor( bool volume )
{
	const IntVector3D &ivMins = m_carat.GetMins();
	const IntVector3D &ivMaxs = m_carat.GetMaxs();
	return PortalabilityFactor( ivMins, ivMaxs, volume );
}

//-----------------------------------------------------------------------------
// Purpose: Compute fraction of portalable surfaces in a volume or carat plane
//-----------------------------------------------------------------------------
float CVoxelTestChamber::PortalabilityFactor( const IntVector3D &ivMins, const IntVector3D &ivMaxs, bool volume )
{
	float foundPortalableSurfaces = 0.0f;
	float totalSurfaces = 0.0f;

	if ( volume )
	{
		totalSurfaces = (float)( 6 * ( ivMaxs.z() - ivMins.z() + 1 ) * ( ivMaxs.y() - ivMins.y() + 1 ) * ( ivMaxs.x() - ivMins.x() + 1 ) );

		for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
		{
			for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					if ( m_voxels[x][y][z].m_bSurfacePortalable[0] )
						foundPortalableSurfaces += 1.0f;
					if ( m_voxels[x][y][z].m_bSurfacePortalable[1] )
						foundPortalableSurfaces += 1.0f;
					if ( m_voxels[x][y][z].m_bSurfacePortalable[2] )
						foundPortalableSurfaces += 1.0f;
					if ( m_voxels[x + 1][y][z].m_bSurfacePortalable[0] )
						foundPortalableSurfaces += 1.0f;
					if ( m_voxels[x][y + 1][z].m_bSurfacePortalable[1] )
						foundPortalableSurfaces += 1.0f;
					if ( m_voxels[x][y][z + 1].m_bSurfacePortalable[2] )
						foundPortalableSurfaces += 1.0f;
				}
			}
		}

		return foundPortalableSurfaces / totalSurfaces;
	}

	totalSurfaces = (float)( ( ivMaxs.y() - ivMins.y() + 1 ) * ( ivMaxs.x() - ivMins.x() + 1 ) * ( ivMaxs.z() - ivMins.z() + 1 ) );

	switch ( m_carat.GetCurrentCarat().m_planeSide )
	{
	case ORIENTATION_X_POS:
		for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
		{
			for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					if ( m_voxels[x][y][z].m_bSurfacePortalable[0] )
						foundPortalableSurfaces += 1.0f;
				}
			}
		}
		break;

	case ORIENTATION_Y_POS:
		for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
		{
			for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					if ( m_voxels[x][y][z].m_bSurfacePortalable[1] )
						foundPortalableSurfaces += 1.0f;
				}
			}
		}
		break;

	case ORIENTATION_Z_POS:
		for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
		{
			for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					if ( m_voxels[x][y][z].m_bSurfacePortalable[2] )
						foundPortalableSurfaces += 1.0f;
				}
			}
		}
		break;

	case ORIENTATION_X_NEG:
		for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
		{
			for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					if ( m_voxels[x + 1][y][z].m_bSurfacePortalable[0] )
						foundPortalableSurfaces += 1.0f;
				}
			}
		}
		break;

	case ORIENTATION_Y_NEG:
		for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
		{
			for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					if ( m_voxels[x][y + 1][z].m_bSurfacePortalable[1] )
						foundPortalableSurfaces += 1.0f;
				}
			}
		}
		break;

	case ORIENTATION_Z_NEG:
		for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
		{
			for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					if ( m_voxels[x][y][z + 1].m_bSurfacePortalable[2] )
						foundPortalableSurfaces += 1.0f;
				}
			}
		}
		break;

	default:
		break;
	}

	return foundPortalableSurfaces / totalSurfaces;
}

//-----------------------------------------------------------------------------
// Purpose: Check whether an entire boundary slice of the chamber is solid
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsSideAllSolid( Orientation_t orientation )
{
	int maxX = m_ivChamberSize.x();
	int maxY = m_ivChamberSize.y();
	int maxZ = m_ivChamberSize.z();

	switch ( orientation )
	{
	case ORIENTATION_X_POS:
	case ORIENTATION_X_NEG:
		{
			int sideIndex = ( orientation == ORIENTATION_X_POS ) ? 0 : ( maxX - 1 );
			for ( int y = 0; y < maxY; ++y )
			{
				for ( int z = 0; z < maxZ; ++z )
				{
					if ( !IsSolid( IntVector3D( sideIndex, y, z ) ) )
						return false;
				}
			}
		}
		break;

	case ORIENTATION_Y_POS:
	case ORIENTATION_Y_NEG:
		{
			int sideIndex = ( orientation == ORIENTATION_Y_POS ) ? 0 : ( maxY - 1 );
			for ( int x = 0; x < maxX; ++x )
			{
				for ( int z = 0; z < maxZ; ++z )
				{
					if ( !IsSolid( IntVector3D( x, sideIndex, z ) ) )
						return false;
				}
			}
		}
		break;

	case ORIENTATION_Z_POS:
	case ORIENTATION_Z_NEG:
		{
			int sideIndex = ( orientation == ORIENTATION_Z_POS ) ? 0 : ( maxZ - 1 );
			for ( int x = 0; x < maxX; ++x )
			{
				for ( int y = 0; y < maxY; ++y )
				{
					if ( !IsSolid( IntVector3D( x, y, sideIndex ) ) )
						return false;
				}
			}
		}
		break;

	default:
		break;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Query whether a voxel face is portalable
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsPortalableSide( const IntVector3D &ivPos, Orientation_t side )
{
	if ( !IsPositionInBound( ivPos ) )
	{
		IntVector3D ivNeighbourPos = ivPos - g_ivSurfaceNormals[side];
		if ( IsPositionInBound( ivNeighbourPos ) )
		{
			return IsPortalableSide( ivNeighbourPos, GetOppositeSide( side ) );
		}
		return false;
	}

	int x = ivPos.x();
	int y = ivPos.y();
	int z = ivPos.z();
	bool isP = false;

	switch ( side )
	{
	case ORIENTATION_X_POS:
		isP = m_voxels[x][y][z].m_bSurfacePortalable[0];
		break;
	case ORIENTATION_Y_POS:
		isP = m_voxels[x][y][z].m_bSurfacePortalable[1];
		break;
	case ORIENTATION_Z_POS:
		isP = m_voxels[x][y][z].m_bSurfacePortalable[2];
		break;
	case ORIENTATION_X_NEG:
		isP = m_voxels[x + 1][y][z].m_bSurfacePortalable[0];
		break;
	case ORIENTATION_Y_NEG:
		isP = m_voxels[x][y + 1][z].m_bSurfacePortalable[1];
		break;
	case ORIENTATION_Z_NEG:
		isP = m_voxels[x][y][z + 1].m_bSurfacePortalable[2];
		break;
	default:
		break;
	}

	return isP;
}

//-----------------------------------------------------------------------------
// Purpose: Retrieve material variation index and dark-tile flag for a face
//-----------------------------------------------------------------------------
void CVoxelTestChamber::GetMaterial( const IntVector3D &ivPos, Orientation_t side, unsigned int &nMaterial, bool &bDK )
{
	nMaterial = 0;
	bDK = true;

	if ( !IsPositionInBound( ivPos ) )
		return;

	int x = ivPos.x();
	int y = ivPos.y();
	int z = ivPos.z();

	switch ( side )
	{
	case ORIENTATION_X_POS:
		nMaterial = (unsigned int)m_voxels[x][y][z].m_nMaterial[0];
		bDK = m_voxels[x][y][z].m_bDK[0];
		break;
	case ORIENTATION_Y_POS:
		nMaterial = (unsigned int)m_voxels[x][y][z].m_nMaterial[1];
		bDK = m_voxels[x][y][z].m_bDK[1];
		break;
	case ORIENTATION_Z_POS:
		nMaterial = 3;
		bDK = m_voxels[x][y][z].m_bDK[2];
		break;
	case ORIENTATION_X_NEG:
		nMaterial = (unsigned int)m_voxels[x + 1][y][z].m_nMaterial[0];
		bDK = m_voxels[x + 1][y][z].m_bDK[0];
		break;
	case ORIENTATION_Y_NEG:
		nMaterial = (unsigned int)m_voxels[x][y + 1][z].m_nMaterial[1];
		bDK = m_voxels[x][y + 1][z].m_bDK[1];
		break;
	case ORIENTATION_Z_NEG:
		nMaterial = 3;
		bDK = m_voxels[x][y][z + 1].m_bDK[2];
		break;
	default:
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Directly set portalability of a voxel face (or all 6 faces)
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetPortalable( const IntVector3D &ivPos, Orientation_t orient, bool bPortalable )
{
	if ( !IsPositionInBound( ivPos ) )
		return;

	int x = ivPos.x();
	int y = ivPos.y();
	int z = ivPos.z();

	switch ( orient )
	{
	case ORIENTATION_X_POS:
		m_voxels[x][y][z].m_bSurfacePortalable[0] = bPortalable;
		break;
	case ORIENTATION_Y_POS:
		m_voxels[x][y][z].m_bSurfacePortalable[1] = bPortalable;
		break;
	case ORIENTATION_Z_POS:
		m_voxels[x][y][z].m_bSurfacePortalable[2] = bPortalable;
		break;
	case ORIENTATION_X_NEG:
		m_voxels[x + 1][y][z].m_bSurfacePortalable[0] = bPortalable;
		break;
	case ORIENTATION_Y_NEG:
		m_voxels[x][y + 1][z].m_bSurfacePortalable[1] = bPortalable;
		break;
	case ORIENTATION_Z_NEG:
		m_voxels[x][y][z + 1].m_bSurfacePortalable[2] = bPortalable;
		break;
	case ORIENTATION_COUNT:
		m_voxels[x][y][z].m_bSurfacePortalable[0] = bPortalable;
		m_voxels[x][y][z].m_bSurfacePortalable[1] = bPortalable;
		m_voxels[x][y][z].m_bSurfacePortalable[2] = bPortalable;
		m_voxels[x + 1][y][z].m_bSurfacePortalable[0] = bPortalable;
		m_voxels[x][y + 1][z].m_bSurfacePortalable[1] = bPortalable;
		m_voxels[x][y][z + 1].m_bSurfacePortalable[2] = bPortalable;
		break;
	default:
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Queue an undoable action to set a voxel face's portalability
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetPortalableAction( const IntVector3D &ivPos, Orientation_t orient, bool bPortalable )
{
	CSetPortalable *pPortalable = new CSetPortalable( bPortalable, ivPos, orient );
	CActionFactory::Get()->AddAction( pPortalable );
}

//-----------------------------------------------------------------------------
// Purpose: Set chamber dimensions clamped to [1, MAX_CHAMBER_DIM]
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetChamberSize( const IntVector3D &ivChamberSize )
{
	m_ivChamberSize.setX( qBound( 1, ivChamberSize.x(), MAX_CHAMBER_DIM ) );
	m_ivChamberSize.setY( qBound( 1, ivChamberSize.y(), MAX_CHAMBER_DIM ) );
	m_ivChamberSize.setZ( qBound( 1, ivChamberSize.z(), MAX_CHAMBER_DIM ) );
}

//-----------------------------------------------------------------------------
// Purpose: Set solidity of a single voxel and mark cached voxel data dirty
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetSolid( const IntVector3D &ivPos, bool solid )
{
	if ( IsPositionInBound( ivPos ) )
	{
		m_voxels[ivPos.x()][ivPos.y()][ivPos.z()].m_bSolid = solid;
		GetViewport()->MarkVoxelDataDirty();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Trace from a voxel along a normal until hitting a solid, barrier, or goo
//-----------------------------------------------------------------------------
void CVoxelTestChamber::PieceAcrossFrom( const CEditorItemBase *pItem, const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal, IntVector3D *ivAcrossPos, int fBarriers, bool bDetectGooSurface )
{
	IntVector3D ivPos( ivVoxelPos );

	QVector< CEditorItemBase * > items;
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_BARRIER" ), items );
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_LIGHT_BRIDGE" ), items );

	while ( true )
	{
		bool bHitObstacle = IsSolid( ivPos + ivNormal );

		if ( fBarriers != 0 )
		{
			for ( int i = 0; i < items.size() && !bHitObstacle; ++i )
			{
				if ( items[i] != pItem )
				{
					float flOffset = 0.0f;
					bHitObstacle = items[i]->ItemSurfaceBetweenVoxels( ivPos, ivPos + ivNormal, flOffset, fBarriers );
				}
			}
		}

		if ( bDetectGooSurface )
		{
			bHitObstacle |= IsGoo( ivPos + ivNormal );
		}

		if ( bHitObstacle )
		{
			break;
		}

		ivPos += ivNormal;
	}

	if ( ivAcrossPos != NULL )
	{
		*ivAcrossPos = ivPos;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Trace across the chamber from an item's position along its up normal
//-----------------------------------------------------------------------------
void CVoxelTestChamber::PieceAcrossFrom( const CEditorItemBase *pItem, IntVector3D *ivAcrossPos, int fBarriers, bool bDetectGooSurface )
{
	PieceAcrossFrom( pItem, pItem->GetVoxelPos(), pItem->GetUp(), ivAcrossPos, fBarriers, bDetectGooSurface );
}

//-----------------------------------------------------------------------------
// Purpose: Connect two editor items (or open the funnel polarity menu if TBeam)
//-----------------------------------------------------------------------------
void CVoxelTestChamber::AddConnection( CEditorItemBase *pPiece1, CEditorItemBase *pPiece2, ConnectionType_t type )
{
	if ( pPiece1 == pPiece2 )
	{
		return;
	}

	CEditorItemBase *pSender = NULL;
	CEditorItemBase *pReceiver = NULL;
	UTIL_GetSenderReceiver( pPiece1, pPiece2, &pSender, &pReceiver );

	g_ItemManager.EmitSound( SOUND_CREATE_CONNECTION );

	bool bSenderTBeam = ( pSender->m_pItemData->m_strType == "ITEM_TBEAM" );
	bool bReceiverTBeam = ( pReceiver->m_pItemData->m_strType == "ITEM_TBEAM" );
	if ( bSenderTBeam || bReceiverTBeam )
	{
		g_pUIManager->ShowTBeamConnectionMenu( pSender, pReceiver );
	}
	else
	{
		CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( pSender, pReceiver, type, false, true );
		CPlaceConnection *pAddConnection = new CPlaceConnection( pConnection, true );
		CActionFactory::Get()->AddAction( pAddConnection );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Create an item at the start carat position and record an undo action
//-----------------------------------------------------------------------------
CEditorItemBase *CVoxelTestChamber::AddPieceAtCarat( const QString &strItemType )
{
	CEditorItemBase *pItem = g_ItemManager.CreateItem( strItemType, m_carat.GetStartCarat().m_ivVoxelPos, IntVector3D( 0, 0, 0 ) );
	CAddObject *pAddAction = new CAddObject( true, pItem );
	CActionFactory::Get()->AddAction( pAddAction );
	return pItem;
}

//-----------------------------------------------------------------------------
// Purpose: Insert an item by quick-category index at the current carat
//-----------------------------------------------------------------------------
void CVoxelTestChamber::InsertPieceType( int category )
{
	static int s_nCount = 0;
	static int s_nOverride = -1;

	int nItemIndex = category;
	switch ( category )
	{
	case 0:
		if ( s_nOverride >= 0 )
		{
			s_nCount = s_nOverride;
		}
		nItemIndex = s_nCount++ % g_ItemManager.GetItemDataCount();
		break;
	case 1:
		nItemIndex = g_ItemManager.GetItemDataIndexFromType( QString( "ITEM_CUBE_WEIGHTED" ) );
		break;
	case 2:
		nItemIndex = g_ItemManager.GetItemDataIndexFromType( QString( "ITEM_BUTTON_PEDESTAL" ) );
		break;
	case 3:
		nItemIndex = g_ItemManager.GetItemDataIndexFromType( QString( "ITEM_CATAPULT" ) );
		break;
	case 4:
		nItemIndex = g_ItemManager.GetItemDataIndexFromType( QString( "ITEM_GOO" ) );
		break;
	case 5:
		nItemIndex = g_ItemManager.GetItemDataIndexFromType( QString( "ITEM_LASER_EMITTER_CENTER" ) );
		break;
	case 6:
		nItemIndex = g_ItemManager.GetItemDataIndexFromType( QString( "ITEM_FIZZLER" ) );
		break;
	case 7:
		nItemIndex = g_ItemManager.GetItemDataIndexFromType( QString( "ITEM_TBEAM" ) );
		break;
	case 8:
		nItemIndex = g_ItemManager.GetItemDataIndexFromType( QString( "ITEM_BARRIER" ) );
		break;
	case 9:
		nItemIndex = g_ItemManager.GetItemDataIndexFromType( QString( "ITEM_PANEL_STAIRS" ) );
		break;
	default:
		break;
	}

	const CEditorItemFactory::ItemData &itemData = g_ItemManager.GetItemDataFromIndex( nItemIndex );
	CActionFactory::Get()->MarkUndoPointNow();
	CEditorItemBase *pItem = AddPieceAtCarat( itemData.m_strType );
	g_ItemManager.SetSelectedItem( pItem );
	pItem->OnMoveEnd();
}

//-----------------------------------------------------------------------------
// Purpose: Remove an item at the given voxel position if one exists
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::RemovePiece( const IntVector3D &ivPos )
{
	CEditorItemBase *pItem = g_ItemManager.GetFirstItemAt( ivPos, IntVector3D( 0, 0, 0 ) );
	if ( pItem == NULL )
	{
		return false;
	}

	return g_ItemManager.DeleteItemAt( ivPos );
}

//-----------------------------------------------------------------------------
// Purpose: Move an item to a new voxel position, local offset, and surface normal
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::MovePiece( CEditorItemBase *pItem, const IntVector3D &ivPos, const QVector3D &vLocalPos, const IntVector3D &ivNewNormal )
{
	if ( pItem == NULL )
	{
		return false;
	}

	if ( ivPos == pItem->GetVoxelPos() &&
		 ivNewNormal == pItem->GetUp() &&
		 qAbs( vLocalPos.x() - pItem->GetLocalPos().x() ) <= 0.01f &&
		 qAbs( vLocalPos.y() - pItem->GetLocalPos().y() ) <= 0.01f &&
		 qAbs( vLocalPos.z() - pItem->GetLocalPos().z() ) <= 0.01f )
	{
		return false;
	}

	pItem->SetLocalPos( vLocalPos );
	pItem->SetGroupValidPos( ivPos, ivNewNormal );
	g_ItemManager.ItemsNeedUpdating();

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Queue an undoable configuration change action for an item
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetPieceConfigValue( CEditorItemBase *pItem, int rotation )
{
	if ( pItem != NULL )
	{
		CSetConfig *pNewConfig = new CSetConfig( pItem, rotation );
		CActionFactory::Get()->AddAction( pNewConfig );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Count the number of items anchored within the current carat selection
//-----------------------------------------------------------------------------
int CVoxelTestChamber::SelectionItemCount( void )
{
	QVector< CEditorItemBase * > items;
	g_ItemManager.GetAnchoredItemsInBound( m_carat.GetMins(), m_carat.GetMaxs(), &items );
	return items.size();
}

//-----------------------------------------------------------------------------
// Purpose: Return an ASCII debug map of the bottom voxel slice
//-----------------------------------------------------------------------------
QString CVoxelTestChamber::voxelMap( void )
{
	QString str( "\n" );
	for ( int x = 0; x < m_ivChamberSize.x(); ++x )
	{
		for ( int y = 0; y < m_ivChamberSize.y(); ++y )
		{
			str.append( IsSolid( IntVector3D( x, y, 0 ) ) ? "*" : " " );
			for ( int z = 0; z < m_ivChamberSize.z(); ++z )
			{
			}
		}
		str.append( "\n" );
	}
	return str;
}

//-----------------------------------------------------------------------------
// Purpose: Determine whether a voxel should be exported as a world brush
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::ShouldExportVoxel( int x, int y, int z )
{
	IntVector3D ivPos( x, y, z );
	return IsValidSolid( ivPos ) && !g_ItemManager.CheckIfItemEmbeds( x, y, z );
}

//-----------------------------------------------------------------------------
// Purpose: Mark both the chamber and preview dirty and notify the main window
//-----------------------------------------------------------------------------
void CVoxelTestChamber::MarkAllDirty( void )
{
	m_bChamberDirty = true;
	m_bPreviewDirty = true;
	GetMainWindow()->ChamberModified();
}

//-----------------------------------------------------------------------------
// Purpose: Reset dirty flags and mark viewport voxel data for refresh
//-----------------------------------------------------------------------------
void CVoxelTestChamber::ResetDirty( void )
{
	m_bChamberDirty = false;
	m_bPreviewDirty = false;
	m_bHasPreviewed = false;

	if ( GetMainWindow() != NULL && GetViewport() != NULL )
	{
		GetViewport()->MarkVoxelDataDirty();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set whether the chamber has unsaved edits
//-----------------------------------------------------------------------------
void CVoxelTestChamber::MarkChamberDirty( bool bDirty )
{
	m_bChamberDirty = bDirty;
}

//-----------------------------------------------------------------------------
// Purpose: Set whether the compiled preview map is out of date
//-----------------------------------------------------------------------------
void CVoxelTestChamber::MarkPreviewDirty( bool bDirty )
{
	m_bPreviewDirty = bDirty;
}

//-----------------------------------------------------------------------------
// Purpose: Record whether the chamber has been previewed at least once
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetHasPreviewed( bool bPreviewed )
{
	m_bHasPreviewed = bPreviewed;
}

//-----------------------------------------------------------------------------
// Purpose: Query whether the chamber has unsaved edits
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::GetChamberDirty( void ) const
{
	return m_bChamberDirty;
}

//-----------------------------------------------------------------------------
// Purpose: Query whether the compiled preview map is out of date
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::GetPreviewDirty( void ) const
{
	return m_bPreviewDirty;
}

//-----------------------------------------------------------------------------
// Purpose: Query whether the chamber has been previewed
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::GetHasPreviewed( void ) const
{
	return m_bHasPreviewed;
}

//-----------------------------------------------------------------------------
// Purpose: Serialize the current test chamber to a .p2c file
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::WriteP2CFile( const QString &strFileName )
{
	QApplication::setOverrideCursor( Qt::WaitCursor );

	const PuzzleFilesInfo_t &puzzleInfo = GetMainWindow()->GetPuzzleInfo();

	CKeyValues *pKeyValues = new CKeyValues( "portal2_puzzle" );
	pKeyValues->UsesEscapeSequences( true );

	pKeyValues->SetInt( "AppID", PUZZLE_APP_ID );
	pKeyValues->SetInt( "Version", CURRENT_SAVE_FILE_VERSION );
	pKeyValues->SetUint64( "FileID", puzzleInfo.m_uFileID );
	pKeyValues->SetUint64( "Timestamp_Created", puzzleInfo.m_uTimeStamp_Created );
	pKeyValues->SetUint64( "Timestamp_Modified", puzzleInfo.m_uTimeStamp_Modified );
	pKeyValues->SetFloat( "CompileTime", m_flLastCompileTime );
	pKeyValues->SetInt( "Coop", puzzleInfo.m_bIsCoop );
	pKeyValues->SetString( "Title", puzzleInfo.m_strPuzzleTitle );
	pKeyValues->SetString( "Description", puzzleInfo.m_strDescription );
	pKeyValues->SetInt( "PreviewDirty", m_bPreviewDirty );
	pKeyValues->SetIntVector( "ChamberSize", m_ivChamberSize );

	CKeyValues *pVoxelsKey = pKeyValues->CreateKey( "Voxels" );
	CKeyValues *pSolid = pVoxelsKey->CreateKey( "Solid" );
	CKeyValues *pPortal0 = pVoxelsKey->CreateKey( "Portal0" );
	CKeyValues *pPortal1 = pVoxelsKey->CreateKey( "Portal1" );
	CKeyValues *pPortal2 = pVoxelsKey->CreateKey( "Portal2" );

	for ( int z = 0; z <= m_ivChamberSize.z(); ++z )
	{
		QString strKeyNameZ = "Z" + QString::number( z );
		CKeyValues *pSolidZ = pSolid->CreateKey( strKeyNameZ );
		CKeyValues *pPortal0Z = pPortal0->CreateKey( strKeyNameZ );
		CKeyValues *pPortal1Z = pPortal1->CreateKey( strKeyNameZ );
		CKeyValues *pPortal2Z = pPortal2->CreateKey( strKeyNameZ );

		for ( int y = m_ivChamberSize.y(); y >= 0; --y )
		{
			QString strSolid( VOXEL_PREFIX );
			QString strPortal0( VOXEL_PREFIX );
			QString strPortal1( VOXEL_PREFIX );
			QString strPortal2( VOXEL_PREFIX );

			for ( int x = 0; x <= m_ivChamberSize.x(); ++x )
			{
				strSolid += m_voxels[x][y][z].m_bSolid ? "1" : "0";
				strPortal0 += m_voxels[x][y][z].m_bSurfacePortalable[0] ? "1" : "0";
				strPortal1 += m_voxels[x][y][z].m_bSurfacePortalable[1] ? "1" : "0";
				strPortal2 += m_voxels[x][y][z].m_bSurfacePortalable[2] ? "1" : "0";
			}

			QString strKeyNameY = "Y" + QString::number( y );
			pSolidZ->SetString( strKeyNameY, strSolid );
			pPortal0Z->SetString( strKeyNameY, strPortal0 );
			pPortal1Z->SetString( strKeyNameY, strPortal1 );
			pPortal2Z->SetString( strKeyNameY, strPortal2 );
		}
	}

	g_ItemManager.WriteDataToKeyValues( pKeyValues );

	bool bSaved = pKeyValues->SaveToFile( strFileName );
	pKeyValues->deleteThis();

	QApplication::restoreOverrideCursor();
	return bSaved;
}

//-----------------------------------------------------------------------------
// Purpose: Deserialize a test chamber from a .p2c file
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::ReadP2CFile( const QString &strFileName )
{
	bool bValid = false;

	QApplication::setOverrideCursor( Qt::WaitCursor );
	ResetDirty();

	CKeyValues *pKeyValues = new CKeyValues( "portal2_puzzle" );
	pKeyValues->UsesEscapeSequences( true );

	if ( pKeyValues->LoadFromFile( strFileName ) )
	{
		UpdateSaveFileVersionInternal( pKeyValues, strFileName );

		int appID = pKeyValues->GetInt( "AppID", 0 );
		int version = pKeyValues->GetInt( "Version", 0 );

		CQP2EditorMainWindow *pMainWindow = GetMainWindow();
		pMainWindow->SetPuzzleTitle( pKeyValues->GetString( "Title", "" ) );
		pMainWindow->SetPuzzleDescription( pKeyValues->GetString( "Description", "" ) );
		pMainWindow->SetPuzzleFileID( (unsigned int)pKeyValues->GetUint64( "FileID", 0 ) );

		unsigned __int64 timestampCreated = pKeyValues->GetUint64( "Timestamp_Created", 0 );
		if ( timestampCreated == 0 )
		{
			timestampCreated = g_pFullFileSystem->GetFileTime( strFileName, "MOD" );
		}
		pMainWindow->SetTimeStampCreated( timestampCreated );

		unsigned __int64 timestampModified = pKeyValues->GetUint64( "Timestamp_Modified", 0 );
		if ( timestampModified == 0 )
		{
			timestampModified = g_pFullFileSystem->GetFileTime( strFileName, "MOD" );
		}
		pMainWindow->SetTimeStampModified( timestampModified );

		bool bIsCoop = ( pKeyValues->GetInt( "Coop", 0 ) != 0 );
		pMainWindow->SetPuzzleCoopState( bIsCoop );

		m_flLastCompileTime = pKeyValues->GetFloat( "CompileTime", DEFAULT_COMPILE_TIME );
		m_bPreviewDirty = ( pKeyValues->GetInt( "PreviewDirty", 1 ) != 0 );

		if ( appID == PUZZLE_APP_ID && version == CURRENT_SAVE_FILE_VERSION )
		{
			InitializeEmpty();
			bValid = true;

			m_ivChamberSize = pKeyValues->GetIntVector( "ChamberSize" );

			CKeyValues *pVoxelsBaseKey = pKeyValues->FindKey( "Voxels" );
			if ( pVoxelsBaseKey != NULL )
			{
				CKeyValues *pSolidKey = pVoxelsBaseKey->FindKey( "Solid" );
				CKeyValues *pPortal0Key = pVoxelsBaseKey->FindKey( "Portal0" );
				CKeyValues *pPortal1Key = pVoxelsBaseKey->FindKey( "Portal1" );
				CKeyValues *pPortal2Key = pVoxelsBaseKey->FindKey( "Portal2" );

				CKeyValues *pSolidZ = pSolidKey->GetFirstSubKey();
				CKeyValues *pPortal0Z = pPortal0Key->GetFirstSubKey();
				CKeyValues *pPortal1Z = pPortal1Key->GetFirstSubKey();
				CKeyValues *pPortal2Z = pPortal2Key->GetFirstSubKey();

				int nPrefixLength = VOXEL_PREFIX.length();
				for ( int z = 0; z <= m_ivChamberSize.z(); ++z )
				{
					for ( int y = m_ivChamberSize.y(); y >= 0; --y )
					{
						QString strKeyNameY = "Y" + QString::number( y );
						QString strSolid( pSolidZ->GetString( strKeyNameY, "" ) );
						QString strPortal0( pPortal0Z->GetString( strKeyNameY, "" ) );
						QString strPortal1( pPortal1Z->GetString( strKeyNameY, "" ) );
						QString strPortal2( pPortal2Z->GetString( strKeyNameY, "" ) );

						for ( int x = 0; x <= m_ivChamberSize.x(); ++x )
						{
							m_voxels[x][y][z].m_bSolid = ( strSolid.Get()[x + nPrefixLength] == '1' );
							m_voxels[x][y][z].m_bSurfacePortalable[0] = ( strPortal0.Get()[x + nPrefixLength] == '1' );
							m_voxels[x][y][z].m_bSurfacePortalable[1] = ( strPortal1.Get()[x + nPrefixLength] == '1' );
							m_voxels[x][y][z].m_bSurfacePortalable[2] = ( strPortal2.Get()[x + nPrefixLength] == '1' );
						}
					}

					pSolidZ = pSolidZ->GetNextKey();
					pPortal0Z = pPortal0Z->GetNextKey();
					pPortal1Z = pPortal1Z->GetNextKey();
					pPortal2Z = pPortal2Z->GetNextKey();
				}
			}

			g_ItemManager.ReadDataFromKeyValues( pKeyValues );
		}
	}

	pKeyValues->deleteThis();
	QApplication::restoreOverrideCursor();

	return bValid;
}

//-----------------------------------------------------------------------------
// Purpose: Reset the sequential VMF export ID counter past reserved voxel surface IDs
//-----------------------------------------------------------------------------
void CVoxelTestChamber::ResetExportID( void )
{
	m_uiExportID = INITIAL_EXPORT_ID;
}

//-----------------------------------------------------------------------------
// Purpose: Allocate and return the next sequential VMF export ID
//-----------------------------------------------------------------------------
unsigned int CVoxelTestChamber::GetNextExportID( void )
{
	return ++m_uiExportID;
}

//-----------------------------------------------------------------------------
// Purpose: Compute deterministic VMF face ID for a voxel surface
//-----------------------------------------------------------------------------
unsigned int CVoxelTestChamber::GetExportIDForVoxelSurface( int x, int y, int z, Orientation_t side )
{
	unsigned int iExportID = 0;
	switch ( side )
	{
	case ORIENTATION_X_POS:
		iExportID = GetExportIDForVoxelSurface( x + 1, y, z, ORIENTATION_X_NEG );
		break;
	case ORIENTATION_Y_POS:
		iExportID = GetExportIDForVoxelSurface( x, y + 1, z, ORIENTATION_Y_NEG );
		break;
	case ORIENTATION_Z_POS:
		iExportID = GetExportIDForVoxelSurface( x, y, z + 1, ORIENTATION_Z_NEG );
		break;
	case ORIENTATION_X_NEG:
	case ORIENTATION_Y_NEG:
	case ORIENTATION_Z_NEG:
		iExportID = (unsigned int)( 3 * ( z + 27 * ( y + 27 * x ) ) + side + 1 );
		break;
	default:
		break;
	}
	return iExportID;
}

//-----------------------------------------------------------------------------
// Purpose: Register an additional exported brush face associated with a voxel surface
//-----------------------------------------------------------------------------
unsigned int CVoxelTestChamber::AddAdditionalFace( const IntVector3D &ivVoxel, Orientation_t side )
{
	AdditionalFace_t face;
	face.m_FaceID = GetNextExportID();
	face.m_ivVoxelPos = ivVoxel;
	face.orientation = side;
	m_AdditionalFaces.push_back( face );
	return face.m_FaceID;
}

//-----------------------------------------------------------------------------
// Purpose: Collect all VMF face IDs (primary and additional) for a voxel surface
//-----------------------------------------------------------------------------
void CVoxelTestChamber::GetAllFaceIDsForSurface( const IntVector3D &ivVoxel, Orientation_t side, QVector< unsigned int > &vIDs )
{
	vIDs.push_back( GetExportIDForVoxelSurface( ivVoxel.x(), ivVoxel.y(), ivVoxel.z(), side ) );

	for ( int i = 0; i < m_AdditionalFaces.size(); ++i )
	{
		if ( m_AdditionalFaces[i].orientation == side && m_AdditionalFaces[i].m_ivVoxelPos == ivVoxel )
		{
			vIDs.push_back( m_AdditionalFaces[i].m_FaceID );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export the current test chamber to a Valve Map Format (.vmf) file
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::ExportVMFFile( const QString &filename )
{
	qDebug() << "CVoxelTestChamber::Export VMF" << filename << "...";

	QFile file( filename );
	if ( !file.open( QIODevice::WriteOnly ) )
	{
		qDebug() << QString( "Can't write file" ) + filename;
		return false;
	}

	QDataStream outStream( &file );
	if ( outStream.status() != QDataStream::Ok )
	{
		qDebug() << "Can't write file" + filename;
		file.close();
		return false;
	}

	QString strExport;
	GetVMFExportString( &strExport );
	WriteRawStringToDataStream( outStream, strExport );

	qDebug() << "CVoxelTestChamber::Export VMF success, chamber size:" << QVector3D( (float)m_ivChamberSize.x(), (float)m_ivChamberSize.y(), (float)m_ivChamberSize.z() );

	file.close();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Generate the full VMF text (or count export limits when pStrExport is NULL)
//-----------------------------------------------------------------------------
void CVoxelTestChamber::GetVMFExportString( QString *pStrExport )
{
	g_ExportLimitDetailedData.Reset();
	ResetExportID();
	m_AdditionalFaces.clear();

	if ( pStrExport != NULL )
	{
		*pStrExport += VMFHeader();
	}

	VMFWorld( pStrExport );
	g_ItemManager.ExportItemsToVMF( pStrExport );

	if ( pStrExport != NULL )
	{
		*pStrExport += VMFFooter();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return the static VMF versioninfo/visgroups/viewsettings header block
//-----------------------------------------------------------------------------
const QString &CVoxelTestChamber::VMFHeader( void )
{
	static QString out(
		"versioninfo\n"
		"{\n"
		"\t\"editorversion\" \"400\"\n"
		"\t\"editorbuild\" \"5304\"\n"
		"\t\"mapversion\" \"1\"\n"
		"\t\"formatversion\" \"100\"\n"
		"\t\"prefab\" \"0\"\n"
		"}\n"
		"visgroups\n"
		"{\n"
		"}\n"
		"viewsettings\n"
		"{\n"
		"\t\"bSnapToGrid\" \"1\"\n"
		"\t\"bShowGrid\" \"1\"\n"
		"\t\"bShowLogicalGrid\" \"0\"\n"
		"\t\"nGridSpacing\" \"16\"\n"
		"\t\"bShow3DGrid\" \"0\"\n"
		"}\n" );
	return out;
}

//-----------------------------------------------------------------------------
// Purpose: Export worldspawn block, voxel solids, embedded item hulls, and goo brushes
//-----------------------------------------------------------------------------
void CVoxelTestChamber::VMFWorld( QString *pStrExport )
{
	m_vSmallGridItems.clear();
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_LIGHT_PANEL" ), m_vSmallGridItems );
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_BARRIER_HAZARD" ), m_vSmallGridItems );

	if ( pStrExport != NULL )
	{
		*pStrExport += "world\n{\n\t\"id\" \"" + QString::number( GetNextExportID() ) + "\"\n"
			"\t\"mapversion\" \"1\"\n"
			"\t\"classname\" \"worldspawn\"\n"
			"\t\"detailmaterial\" \"detail/detailsprites\"\n"
			"\t\"detailvbsp\" \"detail.vbsp\"\n"
			"\t\"maxblobcount\" \"250\"\n"
			"\t\"maxpropscreenwidth\" \"-1\"\n"
			"\t\"skyname\" \"sky_black_nofog\"\n"
			"\t\"paintinmap\" \"" + QString::number( (int)g_ItemManager.HasPaintItems() ) + "\"\n";
	}

	IntVector3D ivMins( -1, -1, -1 );
	IntVector3D ivMaxs = m_ivChamberSize + IntVector3D( 1, 1, 1 );
	for ( int x = ivMins.x(); x < ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y < ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z < ivMaxs.z(); ++z )
			{
				if ( ShouldExportVoxel( x, y, z ) )
				{
					VMFSolid( x, y, z, g_ExportLimitDetailedData.m_world, pStrExport );
				}
			}
		}
	}

	g_ItemManager.ExportWorldSolidsForItems( pStrExport );

	QVector< CEditorItemBase * > gooItems;
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_GOO" ), gooItems );
	if ( gooItems.size() > 0 )
	{
		int nCurGooHeight = -1;
		bool bMultipleGooHeights = false;
		for ( int i = 0; i < gooItems.size() && !bMultipleGooHeights; ++i )
		{
			const IntVector3D &gooPos = gooItems[i]->GetVoxelPos();
			if ( m_voxels[gooPos.x()][gooPos.y()][gooPos.z()].m_gooState == GOO_TOP )
			{
				if ( nCurGooHeight != -1 && nCurGooHeight != gooPos.z() )
				{
					bMultipleGooHeights = true;
				}
				nCurGooHeight = gooPos.z();
			}
		}

		unsigned int unGooIndex = gooItems[0]->m_pItemData->m_nItemDataIndex;
		for ( int x = 0; x < m_ivChamberSize.x(); ++x )
		{
			for ( int y = 0; y < m_ivChamberSize.y(); ++y )
			{
				for ( int z = 0; z < m_ivChamberSize.z(); ++z )
				{
					IntVector3D ivPos( x, y, z );
					VoxelData_t &vox = m_voxels[ivPos.x()][ivPos.y()][ivPos.z()];
					if ( vox.m_gooState == GOO_TOP )
					{
						int lowerZ = z;
						while ( !IsSolid( IntVector3D( x, y, lowerZ ) ) )
						{
							--lowerZ;
						}

						CreateGooSolid(
							ivPos,
							IntVector3D( x, y, lowerZ + 1 ),
							vox.m_gooState == GOO_TOP,
							bMultipleGooHeights,
							g_ExportLimitDetailedData.GetItemExportLimit( unGooIndex ),
							pStrExport );
					}
				}
			}
		}
	}

	if ( pStrExport != NULL )
	{
		*pStrExport += "}\n";
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export a single solid voxel cube as a 6-sided VMF brush
//-----------------------------------------------------------------------------
void CVoxelTestChamber::VMFSolid( int x, int y, int z, ExportLimitData_t &limit, QString *pStrExport )
{
	if ( pStrExport != NULL )
	{
		*pStrExport += "\tsolid\n\t{\n\t\t\"id\" \"" + QString::number( GetNextExportID() ) + "\"\n";

		IntVector3D ivPos( x, y, z );
		*pStrExport += VMFFace( x, y, z, ORIENTATION_X_POS, IsPortalableSide( ivPos, ORIENTATION_X_NEG ), false );
		*pStrExport += VMFFace( x, y, z, ORIENTATION_Y_POS, IsPortalableSide( ivPos, ORIENTATION_Y_NEG ), false );
		*pStrExport += VMFFace( x, y, z, ORIENTATION_Z_POS, IsPortalableSide( ivPos, ORIENTATION_Z_NEG ), false );
		*pStrExport += VMFFace( x, y, z, ORIENTATION_X_NEG, IsPortalableSide( ivPos, ORIENTATION_X_POS ), false );
		*pStrExport += VMFFace( x, y, z, ORIENTATION_Y_NEG, IsPortalableSide( ivPos, ORIENTATION_Y_POS ), false );
		*pStrExport += VMFFace( x, y, z, ORIENTATION_Z_NEG, IsPortalableSide( ivPos, ORIENTATION_Z_POS ), false );

		*pStrExport +=
			"\t\teditor\n"
			"\t\t{\n"
			"\t\t\t\"color\" \"0 183 193\"\n"
			"\t\t\t\"visgroupshown\" \"1\"\n"
			"\t\t\t\"visgroupautoshown\" \"1\"\n"
			"\t\t}\n"
			"\t}\n";
	}

	++limit.m_nBrushCount;
	limit.m_nBrushSideCount += 6;
}

//-----------------------------------------------------------------------------
// Purpose: Format a single VMF brush side for a voxel face
//-----------------------------------------------------------------------------
QString CVoxelTestChamber::VMFFace( int x, int y, int z, Orientation_t side, bool portalable, bool bNodraw )
{
	QString out;
	out += "\t\tside\n";
	out += "\t\t{\n";

	IntVector3D vecAdjacentVoxel = IntVector3D( x, y, z ) + g_ivSurfaceNormals[side];
	bool bIsVisible = !IsSolid( vecAdjacentVoxel );
	unsigned int iExportID = bIsVisible ? GetExportIDForVoxelSurface( x, y, z, side ) : GetNextExportID();

	out += "\t\t\t\"id\" \"" + QString::number( iExportID ) + "\"\n";

	QString x1 = QString::number( x * 128 );
	QString y1 = QString::number( y * 128 );
	QString z1 = QString::number( z * 128 );
	QString x2 = QString::number( x * 128 + 128 );
	QString y2 = QString::number( y * 128 + 128 );
	QString z2 = QString::number( z * 128 + 128 );

	switch ( side )
	{
	case ORIENTATION_X_POS:
		out += "\t\t\t\"plane\" \"(" + x2 + " " + y2 + " " + z1 + ") (" + x2 + " " + y1 + " " + z1 + ") (" + x2 + " " + y1 + " " + z2 + ")\"\n";
		break;
	case ORIENTATION_Y_POS:
		out += "\t\t\t\"plane\" \"(" + x2 + " " + y2 + " " + z2 + ") (" + x1 + " " + y2 + " " + z2 + ") (" + x1 + " " + y2 + " " + z1 + ")\"\n";
		break;
	case ORIENTATION_Z_POS:
		out += "\t\t\t\"plane\" \"(" + x1 + " " + y2 + " " + z2 + ") (" + x2 + " " + y2 + " " + z2 + ") (" + x2 + " " + y1 + " " + z2 + ")\"\n";
		break;
	case ORIENTATION_X_NEG:
		out += "\t\t\t\"plane\" \"(" + x1 + " " + y2 + " " + z2 + ") (" + x1 + " " + y1 + " " + z2 + ") (" + x1 + " " + y1 + " " + z1 + ")\"\n";
		break;
	case ORIENTATION_Y_NEG:
		out += "\t\t\t\"plane\" \"(" + x2 + " " + y1 + " " + z1 + ") (" + x1 + " " + y1 + " " + z1 + ") (" + x1 + " " + y1 + " " + z2 + ")\"\n";
		break;
	case ORIENTATION_Z_NEG:
		out += "\t\t\t\"plane\" \"(" + x1 + " " + y1 + " " + z1 + ") (" + x2 + " " + y1 + " " + z1 + ") (" + x2 + " " + y2 + " " + z1 + ")\"\n";
		break;
	default:
		break;
	}

	QString strMaterial;
	if ( IsGoo( IntVector3D( x, y, z ) + g_ivSurfaceNormals[side] ) )
	{
		strMaterial = "metal/black_wall_metal_002b";
	}
	else if ( bNodraw )
	{
		strMaterial = "TOOLS/TOOLSNODRAW";
	}
	else
	{
		MaterialGridType_t gridType = GRID_DEFAULT;
		if ( HasSmallGridItem( IntVector3D( x, y, z ), side ) )
		{
			gridType = GRID_4x4;
		}
		strMaterial = GetSurfaceMaterial( side, portalable, gridType );
	}

	out += "\t\t\t\"material\" \"" + strMaterial + "\"\n";

	switch ( side )
	{
	case ORIENTATION_X_POS:
	case ORIENTATION_X_NEG:
		out += "\t\t\t\"uaxis\" \"[0 1  0 0] 0.25\"\n";
		out += "\t\t\t\"vaxis\" \"[0 0 -1 0] 0.25\"\n";
		break;
	case ORIENTATION_Y_POS:
	case ORIENTATION_Y_NEG:
		out += "\t\t\t\"uaxis\" \"[1 0  0 0] 0.25\"\n";
		out += "\t\t\t\"vaxis\" \"[0 0 -1 0] 0.25\"\n";
		break;
	case ORIENTATION_Z_POS:
	case ORIENTATION_Z_NEG:
		out += "\t\t\t\"uaxis\" \"[1  0 0 0] 0.25\"\n";
		out += "\t\t\t\"vaxis\" \"[0 -1 0 0] 0.25\"\n";
		break;
	default:
		break;
	}

	out += "\t\t\t\"rotation\" \"0\"\n";
	out += "\t\t\t\"lightmapscale\" \"16\"\n";
	out += "\t\t\t\"smoothing_groups\" \"0\"\n";
	out += "\t\t}\n";

	return out;
}

//-----------------------------------------------------------------------------
// Purpose: Check whether the given item embeds into the specified voxel
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::ItemEmbedsAtVoxel( const IntVector3D &ivPos, const CEditorItemBase *pItem ) const
{
	const QVector< CollisionEntry_t > *pCollision = GetVoxelExtraData( ivPos ).GetCollisionEntries();
	if ( pCollision == NULL )
	{
		return false;
	}

	for ( int i = 0; i < pCollision->size(); ++i )
	{
		if ( ( *pCollision )[i].m_pItem == pItem && ( *pCollision )[i].m_pVox->IsEmbedded() )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Select the VMF surface material path for an orientation, portalability, and grid
//-----------------------------------------------------------------------------
QString CVoxelTestChamber::GetSurfaceMaterial( Orientation_t orientation, bool bPortalable, MaterialGridType_t grid )
{
	QString strMaterial;

	if ( bPortalable )
	{
		if ( orientation == ORIENTATION_Z_POS )
		{
			if ( grid == GRID_4x4_CHECKERED )
			{
				strMaterial = "tile/white_floor_tile002b";
			}
			else
			{
				strMaterial = "tile/white_floor_tile002a";
			}
		}
		else if ( orientation == ORIENTATION_Z_NEG )
		{
			if ( grid == GRID_4x4_CHECKERED )
			{
				strMaterial = "tile/white_floor_tile002b";
			}
			else
			{
				strMaterial = "tile/white_wall_tile003f";
			}
		}
		else
		{
			switch ( grid )
			{
			case GRID_1x1:
				strMaterial = "tile/white_wall_tile003h";
				break;
			case GRID_2x2:
				strMaterial = "tile/white_wall_tile003c";
				break;
			case GRID_4x4:
				strMaterial = "tile/white_wall_tile003f";
				break;
			case GRID_4x4_CHECKERED:
				strMaterial = "tile/white_floor_tile002b";
				break;
			default:
				strMaterial = "tile/white_wall_tile003a";
				break;
			}
		}
	}
	else
	{
		if ( orientation == ORIENTATION_Z_POS || orientation == ORIENTATION_Z_NEG )
		{
			strMaterial = "metal/black_floor_metal_001c";
		}
		else
		{
			switch ( grid )
			{
			case GRID_2x1:
				strMaterial = "metal/black_wall_metal_002e";
				break;
			case GRID_2x2:
				strMaterial = "metal/black_wall_metal_002a";
				break;
			case GRID_4x4:
				strMaterial = "metal/black_wall_metal_002b";
				break;
			default:
				strMaterial = "metal/black_wall_metal_002c";
				break;
			}
		}
	}

	return strMaterial;
}

//-----------------------------------------------------------------------------
// Purpose: Retrieve the antline voxel surface pointer for a voxel and normal
//-----------------------------------------------------------------------------
VoxelSurface_t *CVoxelTestChamber::GetSurface( const IntVector3D &ivVoxelPos, Orientation_t surfaceNormal )
{
	return m_voxels[ivVoxelPos.x()][ivVoxelPos.y()][ivVoxelPos.z()].m_surfaces[surfaceNormal];
}

//-----------------------------------------------------------------------------
// Purpose: Look up the 8x8 antline grid node on a voxel surface closest to a position
//-----------------------------------------------------------------------------
AntLineNode_t *CVoxelTestChamber::GetAntLineNode( const IntVector3D &ivVoxelPos, Orientation_t surfaceNormal, const QVector3D &vAntLinePos )
{
	VoxelSurface_t *pSurf = m_voxels[ivVoxelPos.x()][ivVoxelPos.y()][ivVoxelPos.z()].m_surfaces[surfaceNormal];
	if ( pSurf == NULL || !pSurf->HasAntLineNodes() )
	{
		return NULL;
	}

	QVector3D vCorner = IntVector3D::ApproximateQVector3D_Truncate( vAntLinePos ).ToQVector3D();
	QVector3D vOffset = vAntLinePos - vCorner;

	IntVector3D ivX;
	IntVector3D ivY;
	GetXYonPlane( surfaceNormal, ivX, ivY );
	ivX = GetPositiveNormal( ivX );
	ivY = GetPositiveNormal( ivY );

	int x = qRound( ( QVector3D::dotProduct( ivX.ToQVector3D(), vOffset ) - 0.0625f ) * 8.0f );
	int y = qRound( ( QVector3D::dotProduct( ivY.ToQVector3D(), vOffset ) - 0.0625f ) * 8.0f );

	return &pSurf->m_antLines[x][y];
}

//-----------------------------------------------------------------------------
// Purpose: Incrementally build antline surfaces and 8x8 node grids over frames
//-----------------------------------------------------------------------------
void CVoxelTestChamber::GenerateSurfaces( void )
{
	while ( m_nCurrentAntLineX < m_ivChamberSize.x() && CanUpdateAntLine() )
	{
		while ( m_nCurrentAntLineY < m_ivChamberSize.y() && CanUpdateAntLine() )
		{
			while ( m_nCurrentAntLineZ < m_ivChamberSize.z() && CanUpdateAntLine() )
			{
				IntVector3D ivVoxelPos( m_nCurrentAntLineX, m_nCurrentAntLineY, m_nCurrentAntLineZ );
				VoxelData_t &voxelData = m_voxels[ivVoxelPos.x()][ivVoxelPos.y()][ivVoxelPos.z()];

				if ( !IsSolid( ivVoxelPos ) )
				{
					for ( int o = 0; o < ORIENTATION_COUNT; ++o )
					{
						if ( IsSolid( ivVoxelPos - g_ivSurfaceNormals[o] ) )
						{
							if ( voxelData.m_surfaces[o] == NULL )
							{
								voxelData.m_surfaces[o] = new VoxelSurface_t();
							}

							VoxelSurface_t *pSurf = voxelData.m_surfaces[o];
							pSurf->Initialize( (Orientation_t)o, &voxelData );

							if ( IsGoo( ivVoxelPos ) )
							{
								pSurf->m_antLines.clear();
							}
							else if ( pSurf->HasAntLineNodes() )
							{
								for ( int ix = 0; ix < 8; ++ix )
								{
									for ( int iy = 0; iy < 8; ++iy )
									{
										AntLineNode_t &node = pSurf->m_antLines[ix][iy];
										node.ResetAllData();
										if ( !g_TestChamber.IsValidAntLinePosition( ivVoxelPos, (Orientation_t)o, node.m_vPos ) )
										{
											node.m_bAntLineX = true;
											node.m_bAntLineY = true;
										}
									}
								}
							}
							else
							{
								pSurf->m_antLines.resize( 8 );
								for ( int ix = 0; ix < 8; ++ix )
								{
									pSurf->m_antLines[ix].resize( 8 );
								}

								IntVector3D ivX;
								IntVector3D ivY;
								GetXYonPlane( (Orientation_t)o, ivX, ivY );
								ivX = GetPositiveNormal( ivX );
								ivY = GetPositiveNormal( ivY );

								QVector3D vX = ivX.ToQVector3D();
								QVector3D vY = ivY.ToQVector3D();

								QVector3D vCornerPos = IsPositiveNormal( g_ivSurfaceNormals[o] )
									? ivVoxelPos.ToQVector3D()
									: ( ivVoxelPos.ToQVector3D() - g_vSurfaceNormals[o] );
								vCornerPos += ( vX + vY ) * 0.0625f;

								pSurf->m_antLines.resize( 8 );
								for ( int ix = 0; ix < 8; ++ix )
								{
									pSurf->m_antLines[ix].resize( 8 );
									for ( int iy = 0; iy < 8; ++iy )
									{
										AntLineNode_t &newNode = pSurf->m_antLines[ix][iy];
										newNode.ResetAllData();
										newNode.m_vPos = vCornerPos + vX * ( (float)ix * 0.125f ) + vY * ( (float)iy * 0.125f );
										newNode.m_pParentSurface = pSurf;
										if ( !g_TestChamber.IsValidAntLinePosition( ivVoxelPos, (Orientation_t)o, newNode.m_vPos ) )
										{
											newNode.m_bAntLineX = true;
											newNode.m_bAntLineY = true;
										}
									}
								}
							}

							++m_nNumSurfaces;
						}
						else if ( voxelData.m_surfaces[o] != NULL )
						{
							delete voxelData.m_surfaces[o];
							voxelData.m_surfaces[o] = NULL;
						}
					}
				}
				else
				{
					for ( int o = 0; o < ORIENTATION_COUNT; ++o )
					{
						if ( voxelData.m_surfaces[o] != NULL )
						{
							delete voxelData.m_surfaces[o];
							voxelData.m_surfaces[o] = NULL;
						}
					}
				}

				++m_nCurrentAntLineZ;
			}

			if ( m_nCurrentAntLineZ == m_ivChamberSize.z() )
			{
				++m_nCurrentAntLineY;
				m_nCurrentAntLineZ = 0;
			}
		}

		if ( m_nCurrentAntLineY == m_ivChamberSize.y() )
		{
			++m_nCurrentAntLineX;
			m_nCurrentAntLineY = 0;
		}
	}

	if ( m_nCurrentAntLineX == m_ivChamberSize.x() )
	{
		m_nCurrentAntLineX = 0;
		m_bDoneGeneratingAntLineMap = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Incrementally link neighboring antline surfaces and boundary nodes
//-----------------------------------------------------------------------------
void CVoxelTestChamber::NeighboringSurfaces( void )
{
	while ( m_nCurrentAntLineX < m_ivChamberSize.x() && CanUpdateAntLine() )
	{
		while ( m_nCurrentAntLineY < m_ivChamberSize.y() && CanUpdateAntLine() )
		{
			while ( m_nCurrentAntLineZ < m_ivChamberSize.z() && CanUpdateAntLine() )
			{
				IntVector3D ivVoxelPos( m_nCurrentAntLineX, m_nCurrentAntLineY, m_nCurrentAntLineZ );
				if ( !IsSolid( ivVoxelPos ) )
				{
					VoxelData_t &voxelData = m_voxels[ivVoxelPos.x()][ivVoxelPos.y()][ivVoxelPos.z()];
					for ( int o = 0; o < ORIENTATION_COUNT; ++o )
					{
						VoxelSurface_t *pSurf = voxelData.m_surfaces[o];
						if ( pSurf == NULL )
						{
							continue;
						}

						IntVector3D ivX;
						IntVector3D ivY;
						GetXYonPlane( (Orientation_t)o, ivX, ivY );
						ivX = GetPositiveNormal( ivX );
						ivY = GetPositiveNormal( ivY );

						IntVector3D ivDirs[4];
						ivDirs[0] = ivX;
						ivDirs[1] = ivY;
						ivDirs[2] = -ivX;
						ivDirs[3] = -ivY;

						IntVector3D ivNeighborVoxelPos[4];
						for ( int j = 0; j < 4; ++j )
						{
							if ( IsSolid( ivVoxelPos + ivDirs[j] ) )
							{
								ivNeighborVoxelPos[j] = ivVoxelPos;
								pSurf->m_neighborSurfaces[j] = GetSurface( ivVoxelPos, NormalSurface( -ivDirs[j] ) );
							}
							else if ( !IsSolid( ivVoxelPos + ivDirs[j] - g_ivSurfaceNormals[o] ) )
							{
								ivNeighborVoxelPos[j] = ivVoxelPos + ivDirs[j] - g_ivSurfaceNormals[o];
								pSurf->m_neighborSurfaces[j] = GetSurface( ivNeighborVoxelPos[j], NormalSurface( ivDirs[j] ) );
							}
							else
							{
								ivNeighborVoxelPos[j] = ivVoxelPos + ivDirs[j];
								pSurf->m_neighborSurfaces[j] = GetSurface( ivNeighborVoxelPos[j], (Orientation_t)o );
							}
						}

						if ( !pSurf->HasAntLineNodes() )
						{
							continue;
						}

						for ( int ix = 0; ix < 8; ++ix )
						{
							for ( int iy = 0; iy < 8; ++iy )
							{
								AntLineNode_t &node = pSurf->m_antLines[ix][iy];

								// +X neighbor (index 0)
								if ( ix == 7 )
								{
									VoxelSurface_t *pNeighborSurf = pSurf->m_neighborSurfaces[0];
									node.m_neighborNodes[0] = NULL;
									if ( pNeighborSurf->HasAntLineNodes() )
									{
										if ( pNeighborSurf->m_surfaceSide == o )
										{
											node.m_neighborNodes[0] = &pNeighborSurf->m_antLines[0][iy];
										}
										else
										{
											const QVector3D &vNeighborSurfaceNormal = g_vSurfaceNormals[pNeighborSurf->m_surfaceSide];
											QVector3D vDir = ( g_ivSurfaceNormals[pNeighborSurf->m_surfaceSide] == -ivDirs[0] )
												? ( g_vSurfaceNormals[o] - vNeighborSurfaceNormal )
												: ( vNeighborSurfaceNormal - g_vSurfaceNormals[o] );
											QVector3D vAntLinePos = node.m_vPos + vDir * 0.0625f;
											node.m_neighborNodes[0] = GetAntLineNode( ivNeighborVoxelPos[0], pNeighborSurf->m_surfaceSide, vAntLinePos );
										}
									}
								}
								else
								{
									node.m_neighborNodes[0] = &pSurf->m_antLines[ix + 1][iy];
								}

								// +Y neighbor (index 1)
								if ( iy == 7 )
								{
									VoxelSurface_t *pNeighborSurf = pSurf->m_neighborSurfaces[1];
									node.m_neighborNodes[1] = NULL;
									if ( pNeighborSurf->HasAntLineNodes() )
									{
										if ( pNeighborSurf->m_surfaceSide == o )
										{
											node.m_neighborNodes[1] = &pNeighborSurf->m_antLines[ix][0];
										}
										else
										{
											const QVector3D &vNeighborSurfaceNormal = g_vSurfaceNormals[pNeighborSurf->m_surfaceSide];
											QVector3D vDir = ( g_ivSurfaceNormals[pNeighborSurf->m_surfaceSide] == -ivDirs[1] )
												? ( g_vSurfaceNormals[o] - vNeighborSurfaceNormal )
												: ( vNeighborSurfaceNormal - g_vSurfaceNormals[o] );
											QVector3D vAntLinePos = node.m_vPos + vDir * 0.0625f;
											node.m_neighborNodes[1] = GetAntLineNode( ivNeighborVoxelPos[1], pNeighborSurf->m_surfaceSide, vAntLinePos );
										}
									}
								}
								else
								{
									node.m_neighborNodes[1] = &pSurf->m_antLines[ix][iy + 1];
								}

								// -X neighbor (index 2)
								if ( ix == 0 )
								{
									VoxelSurface_t *pNeighborSurf = pSurf->m_neighborSurfaces[2];
									node.m_neighborNodes[2] = NULL;
									if ( pNeighborSurf->HasAntLineNodes() )
									{
										if ( pNeighborSurf->m_surfaceSide == o )
										{
											node.m_neighborNodes[2] = &pNeighborSurf->m_antLines[7][iy];
										}
										else
										{
											const QVector3D &vNeighborSurfaceNormal = g_vSurfaceNormals[pNeighborSurf->m_surfaceSide];
											QVector3D vDir = ( g_ivSurfaceNormals[pNeighborSurf->m_surfaceSide] == -ivDirs[2] )
												? ( g_vSurfaceNormals[o] - vNeighborSurfaceNormal )
												: ( vNeighborSurfaceNormal - g_vSurfaceNormals[o] );
											QVector3D vAntLinePos = node.m_vPos + vDir * 0.0625f;
											node.m_neighborNodes[2] = GetAntLineNode( ivNeighborVoxelPos[2], pNeighborSurf->m_surfaceSide, vAntLinePos );
										}
									}
								}
								else
								{
									node.m_neighborNodes[2] = &pSurf->m_antLines[ix - 1][iy];
								}

								// -Y neighbor (index 3)
								if ( iy == 0 )
								{
									VoxelSurface_t *pNeighborSurf = pSurf->m_neighborSurfaces[3];
									node.m_neighborNodes[3] = NULL;
									if ( pNeighborSurf->HasAntLineNodes() )
									{
										if ( pNeighborSurf->m_surfaceSide == o )
										{
											node.m_neighborNodes[3] = &pNeighborSurf->m_antLines[ix][7];
										}
										else
										{
											const QVector3D &vNeighborSurfaceNormal = g_vSurfaceNormals[pNeighborSurf->m_surfaceSide];
											QVector3D vDir = ( g_ivSurfaceNormals[pNeighborSurf->m_surfaceSide] == -ivDirs[3] )
												? ( g_vSurfaceNormals[o] - vNeighborSurfaceNormal )
												: ( vNeighborSurfaceNormal - g_vSurfaceNormals[o] );
											QVector3D vAntLinePos = node.m_vPos + vDir * 0.0625f;
											node.m_neighborNodes[3] = GetAntLineNode( ivNeighborVoxelPos[3], pNeighborSurf->m_surfaceSide, vAntLinePos );
										}
									}
								}
								else
								{
									node.m_neighborNodes[3] = &pSurf->m_antLines[ix][iy - 1];
								}
							}
						}
					}
				}

				++m_nCurrentAntLineZ;
			}

			if ( m_nCurrentAntLineZ == m_ivChamberSize.z() )
			{
				++m_nCurrentAntLineY;
				m_nCurrentAntLineZ = 0;
			}
		}

		if ( m_nCurrentAntLineY == m_ivChamberSize.y() )
		{
			++m_nCurrentAntLineX;
			m_nCurrentAntLineY = 0;
		}
	}

	if ( m_nCurrentAntLineX == m_ivChamberSize.x() )
	{
		m_nCurrentAntLineX = 0;
		m_bDoneNeighboringSurfaces = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Advance antline surface topology generation by one frame slice
//-----------------------------------------------------------------------------
void CVoxelTestChamber::UpdateAntLineSurfaceTopology( void )
{
	++m_nNumFrames;

	if ( !m_bDoneGeneratingAntLineMap )
	{
		GenerateSurfaces();
	}
	else if ( !m_bDoneNeighboringSurfaces )
	{
		NeighboringSurfaces();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Recompute cached entity/brush/side/overlay budget totals via dry export
//-----------------------------------------------------------------------------
void CVoxelTestChamber::UpdateCachedExportLimit( void )
{
	GetVMFExportString( NULL );

	m_cachedExportLimit = ExportLimitData_t();
	for ( int i = 0; i < g_ExportLimitDetailedData.m_items.size(); ++i )
	{
		m_cachedExportLimit.AddLimit( g_ExportLimitDetailedData.m_items[i] );
	}
	m_cachedExportLimit.AddLimit( g_ExportLimitDetailedData.m_antlines );
	m_cachedExportLimit.AddLimit( g_ExportLimitDetailedData.m_world );
}

//-----------------------------------------------------------------------------
// Purpose: Invalidate antline topology and schedule incremental regeneration
//-----------------------------------------------------------------------------
void CVoxelTestChamber::AntLineNeedsUpdate( void )
{
	m_bAntLineNeedsUpdate = true;
	m_bDoneGeneratingAntLineMap = false;
	m_bDoneNeighboringSurfaces = false;
	m_nCurrentAntLineX = 0;
	m_nCurrentAntLineY = 0;
	m_nCurrentAntLineZ = 0;
	m_flStartTime = 0.0;
	m_nNumSurfaces = 0;
	m_nNumFrames = 0;
	GetAntLineTextureManager()->ResetSignage();
	g_ItemManager.ConnectionsNeedUpdating();
}

//-----------------------------------------------------------------------------
// Purpose: Check whether the current frame still has time budget for antline work
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::CanUpdateAntLine( void )
{
	if ( g_antLineLastUpdateTime != g_flCurTime )
	{
		g_antLineLastUpdateTime = g_flCurTime;
		g_antLineStartUpdateTime = Plat_FloatTime();
	}

	double flMaxTime = qMax( g_flDeltaTime * (double)0.3f, 0.01 );
	return ( Plat_FloatTime() - g_antLineStartUpdateTime ) < flMaxTime;
}

//-----------------------------------------------------------------------------
// Purpose: Reset transient Dijkstra search state on all antline surface nodes
//-----------------------------------------------------------------------------
void CVoxelTestChamber::ResetAntLineTempData( void )
{
	for ( int x = 0; x < m_ivChamberSize.x(); ++x )
	{
		for ( int y = 0; y < m_ivChamberSize.y(); ++y )
		{
			for ( int z = 0; z < m_ivChamberSize.z(); ++z )
			{
				IntVector3D ivVoxelPos( x, y, z );
				if ( !IsSolid( ivVoxelPos ) )
				{
					VoxelData_t &voxelData = m_voxels[ivVoxelPos.x()][ivVoxelPos.y()][ivVoxelPos.z()];
					for ( int o = 0; o < ORIENTATION_COUNT; ++o )
					{
						VoxelSurface_t *pSurf = voxelData.m_surfaces[o];
						if ( pSurf != NULL )
						{
							pSurf->ResetAntLineTempData();
						}
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Debug visualization of the antline search graph and traversal costs
//-----------------------------------------------------------------------------
void CVoxelTestChamber::RenderAntLineMap( void )
{
	if ( !GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) || !IsAntLineMapReady() )
	{
		return;
	}

	glEnable( GL_BLEND );
	{
		CBatchGeometryQuad quadBatch;
		QColor quadColor( 255, 255, 0, 255 );
		CBatchGeometryTriangle triangleBatch;

		for ( int x = 0; x < m_ivChamberSize.x(); ++x )
		{
			for ( int y = 0; y < m_ivChamberSize.y(); ++y )
			{
				for ( int z = 0; z < m_ivChamberSize.z(); ++z )
				{
					IntVector3D ivVoxelPos( x, y, z );
					if ( !IsSolid( ivVoxelPos ) )
					{
						VoxelData_t &voxelData = m_voxels[ivVoxelPos.x()][ivVoxelPos.y()][ivVoxelPos.z()];
						for ( int o = 0; o < ORIENTATION_COUNT; ++o )
						{
							VoxelSurface_t *pSurf = voxelData.m_surfaces[o];
							if ( pSurf == NULL || !pSurf->HasAntLineNodes() )
							{
								continue;
							}

							const IntVector3D &ivUp = g_ivSurfaceNormals[pSurf->m_surfaceSide];
							IntVector3D ivX;
							IntVector3D ivY;
							GetXYonPlane( pSurf->m_surfaceSide, ivX, ivY );

							for ( int ix = 0; ix < 8; ++ix )
							{
								for ( int iy = 0; iy < 8; ++iy )
								{
									const AntLineNode_t &node = pSurf->m_antLines[ix][iy];
									if ( !node.m_bProcessed )
									{
										continue;
									}

									QVector3D vOffSurface = ivUp.ToQVector3D() * 0.01f;
									if ( node.m_bAntLineX && node.m_bAntLineY )
									{
										QVector3D vRectUp = ivY.ToQVector3D() * 0.05625f;
										QVector3D vRectRight = ivX.ToQVector3D() * 0.05625f;

										QVector3D quad[4];
										quad[0] = ( node.m_vPos + vOffSurface ) + vRectUp - vRectRight;
										quad[1] = ( node.m_vPos + vOffSurface ) - vRectUp - vRectRight;
										quad[2] = ( node.m_vPos + vOffSurface ) - vRectUp + vRectRight;
										quad[3] = ( node.m_vPos + vOffSurface ) + vRectUp + vRectRight;

										QColor quadColors[5] = { quadColor, quadColor, quadColor, quadColor, quadColor };
										quadBatch->Add( quad, quadColors );
									}
									else
									{
										QVector3D vHalfForward = g_vSurfaceNormals[node.m_fromDir] * 0.05625f;
										QVector3D vHalfRight = IntVector3D::crossProduct( g_ivSurfaceNormals[node.m_fromDir], ivUp ).ToQVector3D() * 0.05625f;

										float flColorScale = clamp( (float)node.m_nCost / (float)m_nMaxCost, 0.0f, 1.0f );
										QColor color = ( node.m_bAntLineX || node.m_bAntLineY )
											? QColor( 0, 0, 255, 64 )
											: QColor( (int)( flColorScale * 255.0f ), (int)( ( 1.0f - flColorScale ) * 255.0f ), 0, 64 );

										QVector3D triangleQuad[4];
										triangleQuad[0] = ( node.m_vPos + vOffSurface ) + vHalfForward;
										triangleQuad[1] = ( node.m_vPos + vOffSurface ) - vHalfForward - vHalfRight;
										triangleQuad[2] = ( node.m_vPos + vOffSurface ) - vHalfForward + vHalfRight;
										triangleQuad[3] = QVector3D( 0.0f, 0.0f, 0.0f );

										QColor triColors[5] = { color, color, color, color, color };
										triangleBatch->Add( triangleQuad, triColors );
									}
								}
							}
						}
					}
				}
			}
		}
	}
	glDisable( GL_BLEND );
}

//-----------------------------------------------------------------------------
// Purpose: Check whether an antline position is unobstructed by goo or item collisions
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsValidAntLinePosition( const IntVector3D &ivVoxelPos, Orientation_t surfaceSide, const QVector3D &vAntLinePos )
{
	if ( IsGoo( ivVoxelPos ) )
	{
		return false;
	}

	QVector3D vCorner = IntVector3D::ApproximateQVector3D_Truncate( vAntLinePos ).ToQVector3D();
	QVector3D vOffset = vAntLinePos - vCorner;

	IntVector3D ivX;
	IntVector3D ivY;
	GetXYonPlane( surfaceSide, ivX, ivY );
	ivX = GetPositiveNormal( ivX );
	ivY = GetPositiveNormal( ivY );

	int x = qRound( ( QVector3D::dotProduct( ivX.ToQVector3D(), vOffset ) - 0.0625f ) * 8.0f );
	int y = qRound( ( QVector3D::dotProduct( ivY.ToQVector3D(), vOffset ) - 0.0625f ) * 8.0f );

	IntVector3D ivCollisionPos = ivX * ( x / 2 ) + ivY * ( y / 2 );
	if ( !IsPositiveNormal( g_ivSurfaceNormals[surfaceSide] ) )
	{
		ivCollisionPos -= g_ivSurfaceNormals[surfaceSide] * 3;
	}

	const QVector< CollisionEntry_t > *pCollisionEntries = GetVoxelExtraData( ivVoxelPos ).GetCollisionEntries();
	if ( pCollisionEntries != NULL )
	{
		for ( int i = 0; i < pCollisionEntries->size(); ++i )
		{
			if ( ( *pCollisionEntries )[i].m_pVox->IsCollisionAt( ivCollisionPos, surfaceSide, COLLIDE_ANTLINES ) )
			{
				return false;
			}
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Check whether an antline node's position on its parent voxel is unobstructed
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsValidAntLineNode( AntLineNode_t *pNode )
{
	if ( pNode == NULL )
	{
		return false;
	}

	static const int VOXEL_SIZE = sizeof( VoxelData_t );
	static const int COUNT_PER_Y = sizeof( m_voxels[0][0] ) / VOXEL_SIZE;
	static const int COUNT_PER_X = sizeof( m_voxels[0] ) / VOXEL_SIZE;

	int offset = (int)( pNode->m_pParentSurface->m_pParentVoxel - &m_voxels[0][0][0] );
	int x = offset / COUNT_PER_X;
	int y = ( offset % COUNT_PER_X ) / COUNT_PER_Y;
	int z = ( offset % COUNT_PER_X ) % COUNT_PER_Y;

	return IsValidAntLinePosition( IntVector3D( x, y, z ), pNode->m_pParentSurface->m_surfaceSide, pNode->m_vPos );
}

//-----------------------------------------------------------------------------
// Purpose: Place ambient VMF point lights on a 3-voxel grid in open chamber volumes
//-----------------------------------------------------------------------------
void CVoxelTestChamber::AutoLightAmbient( QString *pStrExport )
{
	static QColor color( 183, 204, 218 );

	ExportLimitData_t &lightLimit = g_ExportLimitDetailedData.GetItemExportLimit( QString( "ITEM_POINT_LIGHT" ) );

	for ( int x = 1; x < m_ivChamberSize.x(); x += 3 )
	{
		for ( int y = 1; y < m_ivChamberSize.y(); y += 3 )
		{
			for ( int z = 1; z < m_ivChamberSize.z(); z += 3 )
			{
				float f = PortalabilityFactor( IntVector3D( x - 1, y - 1, z - 1 ), IntVector3D( x + 1, y + 1, z + 1 ), true );
				if ( !m_voxels[x][y][z].m_bSolid )
				{
					VMFLight( x, y, z, color, qRound( f * 2.0f ) + 2, lightLimit, pStrExport );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export a single VMF light entity at the center of voxel (x, y, z)
//-----------------------------------------------------------------------------
void CVoxelTestChamber::VMFLight( int x, int y, int z, const QColor &col, int intensity, ExportLimitData_t &limit, QString *pStrExport )
{
	VMFEntityGenericHeader( QString( "light" ), QString( "" ), limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport +=
			"\t\"_light\" \"" + QString::number( col.red() ) + " " + QString::number( col.green() ) + " " + QString::number( col.blue() ) + " " + QString::number( intensity ) + "\"\n"
			"\t\"_constant_attn\" \"100000\"\n"
			"\t\"_lightHDR\" \"-1 -1 -1 -1\"\n"
			"\t\"origin\" \"" + QString::number( (float)x * 128.0f + 64.0f ) + " " + QString::number( (float)y * 128.0f + 64.0f ) + " " + QString::number( (float)z * 128.0f + 64.0f ) + "\"\n"
			"\teditor\n"
			"\t{\n"
			"\t\t\"color\" \"220 30 220\"\n"
			"\t}\n"
			"}\n";
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return the static VMF cameras/cordons footer block
//-----------------------------------------------------------------------------
const QString &CVoxelTestChamber::VMFFooter( void )
{
	static QString out(
		"cameras\n"
		"{\n"
		"\t\"activecamera\" \"-1\"\n"
		"}\n"
		"cordons\n"
		"{\n"
		"\t\"active\" \"0\"\n"
		"}\n" );
	return out;
}

//-----------------------------------------------------------------------------
// Purpose: Test whether a voxel coordinate lies within the current carat selection
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsInSelection( const IntVector3D &ivPos )
{
	const IntVector3D &ivMins = m_carat.GetMins();
	const IntVector3D &ivMaxs = m_carat.GetMaxs();

	return ( ivPos.x() >= ivMins.x() && ivPos.x() <= ivMaxs.x() &&
			 ivPos.y() >= ivMins.y() && ivPos.y() <= ivMaxs.y() &&
			 ivPos.z() >= ivMins.z() && ivPos.z() <= ivMaxs.z() );
}

//-----------------------------------------------------------------------------
// Purpose: Test whether a voxel face lies on the outer boundary of the selection
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsInSelectionBoundary( const IntVector3D &ivPos, Orientation_t side )
{
	const IntVector3D &ivMins = m_carat.GetMins();
	const IntVector3D &ivMaxs = m_carat.GetMaxs();

	switch ( side )
	{
	case ORIENTATION_X_POS:
		return ( ivPos.x() == ivMins.x() ) && IsInSelection( ivPos );
	case ORIENTATION_Y_POS:
		return ( ivPos.y() == ivMins.y() ) && IsInSelection( ivPos );
	case ORIENTATION_Z_POS:
		return ( ivPos.z() == ivMins.z() ) && IsInSelection( ivPos );
	case ORIENTATION_X_NEG:
		return ( ivPos.x() == ivMaxs.x() ) && IsInSelection( ivPos );
	case ORIENTATION_Y_NEG:
		return ( ivPos.y() == ivMaxs.y() ) && IsInSelection( ivPos );
	case ORIENTATION_Z_NEG:
		return ( ivPos.z() == ivMaxs.z() ) && IsInSelection( ivPos );
	default:
		return false;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Check whether every voxel in the current carat selection is solid
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsSelectionAllSolid( void )
{
	const IntVector3D &ivMins = m_carat.GetMins();
	const IntVector3D &ivMaxs = m_carat.GetMaxs();

	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				if ( !IsSolid( IntVector3D( x, y, z ) ) )
				{
					return false;
				}
			}
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Check whether a voxel matches the current carat anchor voxel
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsAtCurrentCarat( const IntVector3D &ivPos )
{
	return ivPos == m_carat.GetCurrentCarat().m_ivVoxelPos;
}

//-----------------------------------------------------------------------------
// Purpose: Check whether the entire chamber volume is currently selected
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsSelectingEverything( void )
{
	return ( m_carat.GetMins() == IntVector3D( 0, 0, 0 ) ) &&
		   ( m_carat.GetMaxs() == ( m_ivChamberSize - IntVector3D( 1, 1, 1 ) ) ) &&
		   !m_carat.IsSurfaceSelection();
}

//-----------------------------------------------------------------------------
// Purpose: Select the entire chamber volume and all items inside it
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetSelectionAllVolume( void )
{
	g_TestChamber.MoveCarat( IntVector3D( 0, 0, 0 ), ORIENTATION_X_POS, m_ivChamberSize - IntVector3D( 1, 1, 1 ), ORIENTATION_X_NEG );
	g_ItemManager.SelectItemsInCarat();
}

//-----------------------------------------------------------------------------
// Purpose: Delete items (and optionally carve voxels) inside the current selection
//-----------------------------------------------------------------------------
void CVoxelTestChamber::DeleteSelection( bool bItemsOnly )
{
	const IntVector3D &ivMins = m_carat.GetMins();
	const IntVector3D &ivMaxs = m_carat.GetMaxs();

	if ( !m_carat.IsSurfaceSelection() )
	{
		IntVector3D ivDiagonal = ivMaxs - ivMins;
		QVector< unsigned int > deleteIDs;
		int nCount = g_ItemManager.ItemCount();

		for ( int i = 0; i < nCount; ++i )
		{
			CEditorItemBase *pItem = g_ItemManager.GetItemAtIndex( i );
			bool bDeleted = false;

			for ( int j = 0; j < ORIENTATION_COUNT && !bDeleted; ++j )
			{
				bool bIsPositiveNormal = ( j <= ORIENTATION_Z_POS );
				int nOffset = qAbs( IntVector3D::dotProduct( ivDiagonal, g_ivSurfaceNormals[j] ) ) + 1;

				IntVector3D ivSurfaceMins = bIsPositiveNormal ? ( ivMins + g_ivSurfaceNormals[j] * nOffset ) : ( ivMins + g_ivSurfaceNormals[j] );
				IntVector3D ivSurfaceMaxs = bIsPositiveNormal ? ( ivMaxs + g_ivSurfaceNormals[j] ) : ( ivMaxs + g_ivSurfaceNormals[j] * nOffset );

				if ( pItem->IsDeletable() &&
					 pItem->IsBoundIntersectingWithAnchorPoint( ivSurfaceMins, ivSurfaceMaxs ) &&
					 pItem->GetUp() == g_ivSurfaceNormals[j] )
				{
					deleteIDs.push_back( pItem->GetID() );
					bDeleted = true;
				}
			}
		}

		for ( int i = 0; i < deleteIDs.size(); ++i )
		{
			CEditorItemBase *pItem = g_ItemManager.GetItemByID( deleteIDs[i] );
			CAddObject *pRemoveObject = new CAddObject( false, pItem );
			CActionFactory::Get()->AddAction( pRemoveObject );
			ConnectionType_t type = CONNECTION_TYPE_ANY;
			pItem->DeleteAllConnectionsOfType( type );
		}
	}

	SetSelectionTo( ivMins, ivMaxs, false, true, bItemsOnly );
	g_ItemManager.ItemsNeedUpdating();
}

//-----------------------------------------------------------------------------
// Purpose: Translate both start and current carat positions by an offset
//-----------------------------------------------------------------------------
void CVoxelTestChamber::ShiftCarat( const IntVector3D &ivDirection )
{
	const CaratData_t &current = m_carat.GetCurrentCarat();
	const CaratData_t &start = m_carat.GetStartCarat();

	MoveCarat( start.m_ivVoxelPos + ivDirection, start.m_planeSide, current.m_ivVoxelPos + ivDirection, current.m_planeSide );
}

//-----------------------------------------------------------------------------
// Purpose: Compute distance from the opposite chamber wall along an extrusion normal
//-----------------------------------------------------------------------------
int CVoxelTestChamber::GetExtrudeOffset( const IntVector3D &ivPos, const IntVector3D &ivSurfaceNormal )
{
	if ( IsPositiveNormal( ivSurfaceNormal ) )
	{
		return IntVector3D::dotProduct( ivPos, ivSurfaceNormal );
	}

	return qAbs( IntVector3D::dotProduct( m_ivChamberSize, ivSurfaceNormal ) - IntVector3D::dotProduct( ivPos, ivSurfaceNormal ) ) - 1;
}

//-----------------------------------------------------------------------------
// Purpose: Return current chamber extent along the axis of the given normal
//-----------------------------------------------------------------------------
int CVoxelTestChamber::GetCurrentMaxSizeOnAxis( const IntVector3D &ivSurfaceNormal )
{
	return qAbs( IntVector3D::dotProduct( m_ivChamberSize, ivSurfaceNormal ) );
}

//-----------------------------------------------------------------------------
// Purpose: Determine whether the current selection can be extruded into solid
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::CanExtrudeSolid( void )
{
	const IntVector3D &ivMins = m_carat.GetMins();
	const IntVector3D &ivMaxs = m_carat.GetMaxs();
	const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[m_carat.GetCurrentCarat().m_planeSide];

	if ( !( ivMins >= IntVector3D( 0, 0, 0 ) ) || !( ivMaxs < m_ivChamberSize ) )
	{
		return false;
	}

	if ( ivMins == IntVector3D( 0, 0, 0 ) && ( ivMaxs + IntVector3D( 1, 1, 1 ) ) == m_ivChamberSize )
	{
		return false;
	}

	QVector< CEditorItemBase * > items;
	g_ItemManager.GetAnchoredItemsInBound( ivMins, ivMaxs, &items );
	for ( int i = 0; i < items.size(); ++i )
	{
		const CEditorItemFactory::OccupiedVoxelVector *pOccupiedVoxels = items[i]->GetTransformedCollisionVoxels();
		for ( int c = 0; c < pOccupiedVoxels->size(); ++c )
		{
			const CEditorItemFactory::OccupiedVoxel &occupiedVoxel = ( *pOccupiedVoxels )[c];
			if ( occupiedVoxel.IsAnchorPoint() && IsSolid( occupiedVoxel.m_ivPos + ivSurfaceNormal ) )
			{
				return false;
			}
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Extrude a planar voxel region one step into solid along ivDirection
//-----------------------------------------------------------------------------
void CVoxelTestChamber::ExtrudeSolid( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDirection )
{
	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				IntVector3D ivFrom( x, y, z );
				IntVector3D ivTo = ivFrom + ivDirection;

				if ( IsSolid( ivFrom - ivDirection ) )
				{
					SetVoxelTo( ivFrom, true, false );
				}

				PreservePortalability( ivFrom, ivTo, NormalSurface( ivDirection ) );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Extrude the current selection one voxel forward into solid
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::ExtrudeSolid( void )
{
	if ( !CanExtrudeSolid() )
	{
		return false;
	}

	const IntVector3D &ivMins = m_carat.GetMins();
	const IntVector3D &ivMaxs = m_carat.GetMaxs();
	const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[m_carat.GetCurrentCarat().m_planeSide];

	CActionFactory::Get()->BeginExtrusionActions();

	MoveItems( ivMins, ivMaxs, ivSurfaceNormal, false, NULL );
	ExtrudeSolid( ivMins, ivMaxs, ivSurfaceNormal );
	ShiftCarat( ivSurfaceNormal );
	FixUpWorldSize();

	g_ItemManager.WorldChanged();
	g_ItemManager.ItemsNeedUpdating();

	CActionFactory::Get()->EndExtrusionActions();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Shrink away any completely solid outer slices of the chamber bounds
//-----------------------------------------------------------------------------
void CVoxelTestChamber::FixUpWorldSize( void )
{
	CQP2EditorViewport *pViewport = GetMainWindow()->GetViewport();

	for ( int o = 0; o < ORIENTATION_COUNT; ++o )
	{
		if ( o > ORIENTATION_Z_POS )
		{
			while ( IsSideAllSolid( (Orientation_t)o ) )
			{
				ChangeChamberSize( g_ivSurfaceNormals[o] );
			}
		}
		else
		{
			while ( IsSideAllSolid( (Orientation_t)o ) )
			{
				ShiftCarat( -g_ivSurfaceNormals[o] );
				ExtrudeVolume( g_ivSurfaceNormals[o], m_ivChamberSize - IntVector3D( 1, 1, 1 ), -g_ivSurfaceNormals[o], true );
				ChangeChamberSize( -g_ivSurfaceNormals[o] );
				g_ItemManager.OnWorldMoved( -g_ivSurfaceNormals[o] );
				pViewport->MoveMainCameraPivot( QVector3D( -g_vSurfaceNormals[o].x(), -g_vSurfaceNormals[o].y(), -g_vSurfaceNormals[o].z() ) );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Check whether the chamber can expand outward from a plane
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::CanExpandWorld( const IntVector3D &ivPointOnPlane, const IntVector3D &ivSurfaceNormal )
{
	int nCurrentMax = GetCurrentMaxSizeOnAxis( ivSurfaceNormal );
	int nStart = GetExtrudeOffset( ivPointOnPlane, ivSurfaceNormal );
	return ( nCurrentMax - nStart ) != MAX_CHAMBER_DIM;
}

//-----------------------------------------------------------------------------
// Purpose: Determine whether the given selection can be recessed into void
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::CanExtrudeVoid( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivSurfaceNormal )
{
	return m_carat.IsValid() && CanExpandWorld( ivMins, ivSurfaceNormal );
}

//-----------------------------------------------------------------------------
// Purpose: Carve a planar voxel region one step into void along ivDirection
//-----------------------------------------------------------------------------
void CVoxelTestChamber::ExtrudeVoid( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDirection, bool bForceVoid )
{
	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				IntVector3D ivFrom( x, y, z );
				IntVector3D ivTo = ivFrom + ivDirection;

				if ( bForceVoid || !IsSolid( ivFrom ) )
				{
					SetVoxelTo( ivTo, false, false );
					PreservePortalability( ivFrom, ivTo, NormalSurface( -ivDirection ) );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Recess the current selection one voxel backward into void
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::ExtrudeVoid( void )
{
	IntVector3D ivSurfaceNormal = g_ivSurfaceNormals[m_carat.GetCurrentCarat().m_planeSide];
	if ( !CanExtrudeVoid( m_carat.GetMins(), m_carat.GetMaxs(), ivSurfaceNormal ) )
	{
		return false;
	}

	bool bForceVoid = m_carat.IsSurfaceSelection() && IsSelectionAllSolid();

	CActionFactory::Get()->BeginExtrusionActions();

	ExpandWorldSize( m_carat.GetCurrentCarat().m_ivVoxelPos, ivSurfaceNormal );

	IntVector3D ivOldMins = m_carat.GetMins();
	IntVector3D ivOldMaxs = m_carat.GetMaxs();

	ShiftCarat( -ivSurfaceNormal );
	ExtrudeVoid( ivOldMins, ivOldMaxs, -ivSurfaceNormal, bForceVoid );
	MoveItems( ivOldMins, ivOldMaxs, -ivSurfaceNormal, false, &ivSurfaceNormal );

	g_ItemManager.WorldChanged();
	g_ItemManager.ItemsNeedUpdating();

	CActionFactory::Get()->EndExtrusionActions();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Expand chamber dimensions by one voxel if the plane is on a boundary
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::ExpandWorldSize( const IntVector3D &ivPointOnPlane, const IntVector3D &ivDirection )
{
	if ( IsPositiveNormal( ivDirection ) )
	{
		if ( IntVector3D::dotProduct( ivPointOnPlane, ivDirection ) == 0 &&
			 IntVector3D::dotProduct( m_ivChamberSize, ivDirection ) < MAX_CHAMBER_DIM )
		{
			IntVector3D vPreviousChamberSize = m_ivChamberSize;
			ChangeChamberSize( ivDirection );
			ExtrudeVolume( IntVector3D( 0, 0, 0 ), vPreviousChamberSize - IntVector3D( 1, 1, 1 ), ivDirection, true );
			ShiftCarat( ivDirection );
			g_ItemManager.OnWorldMoved( ivDirection );
			GetViewport()->MoveMainCameraPivot( ivDirection.ToQVector3D() );
			return true;
		}
	}
	else
	{
		int a = IntVector3D::dotProduct( ivPointOnPlane, -ivDirection );
		int b = IntVector3D::dotProduct( m_ivChamberSize, -ivDirection );
		if ( a == ( b - 1 ) && b < MAX_CHAMBER_DIM )
		{
			ChangeChamberSize( -ivDirection );
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Split a volume bounding box into its leading and trailing planes
//-----------------------------------------------------------------------------
void CVoxelTestChamber::GetVolumePlanes( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDirection, IntVector3D *pivFrontMins, IntVector3D *pivFrontMaxs, IntVector3D *pivBackMins, IntVector3D *pivBackMaxs )
{
	IntVector3D ivVolumeSize = ivMaxs - ivMins;
	IntVector3D ivVolumeWidth = ivDirection * IntVector3D::dotProduct( ivVolumeSize, ivDirection );

	if ( IsPositiveNormal( ivDirection ) )
	{
		if ( pivFrontMins != NULL )
		{
			*pivFrontMins = ivMins + ivVolumeWidth;
		}
		if ( pivFrontMaxs != NULL )
		{
			*pivFrontMaxs = ivMaxs;
		}
		if ( pivBackMins != NULL )
		{
			*pivBackMins = ivMins;
		}
		if ( pivBackMaxs != NULL )
		{
			*pivBackMaxs = ivMaxs - ivVolumeWidth;
		}
	}
	else
	{
		if ( pivFrontMins != NULL )
		{
			*pivFrontMins = ivMins;
		}
		if ( pivFrontMaxs != NULL )
		{
			*pivFrontMaxs = ivMaxs - ivVolumeWidth;
		}
		if ( pivBackMins != NULL )
		{
			*pivBackMins = ivMins + ivVolumeWidth;
		}
		if ( pivBackMaxs != NULL )
		{
			*pivBackMaxs = ivMaxs;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Verify items anchored on a volume boundary can shift along ivDirection
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::CanMoveAnchoredItems( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivSurfaceNormal, const IntVector3D &ivDirection )
{
	bool bSideSurface = ( ivSurfaceNormal != ivDirection );

	QVector< CEditorItemBase * > items;
	g_ItemManager.GetAnchoredItemsInBound( ivMins, ivMaxs, &items );

	for ( int i = 0; i < items.size(); ++i )
	{
		CEditorItemBase *pItem = items[i];
		if ( bSideSurface )
		{
			if ( pItem->GetUp() == ivSurfaceNormal )
			{
				const CEditorItemFactory::OccupiedVoxelVector *voxels = pItem->GetTransformedCollisionVoxels();
				for ( int c = 0; c < voxels->size(); ++c )
				{
					const CEditorItemFactory::OccupiedVoxel &occupiedVoxel = ( *voxels )[c];
					if ( occupiedVoxel.IsAnchorPoint() &&
						 IsPointWithinBounds( occupiedVoxel.m_ivPos, ivMins, ivMaxs ) &&
						 IsSolid( occupiedVoxel.m_ivPos + ivDirection ) )
					{
						return false;
					}
				}
			}
		}
		else
		{
			if ( pItem->GetUp() != ivSurfaceNormal )
			{
				return false;
			}
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Determine whether a selected 3D volume can be extruded in ivDirection
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::CanExtrudeVolume( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDirection )
{
	if ( IsSelectingEverything() )
	{
		return false;
	}

	IntVector3D ivFrontMins;
	IntVector3D ivFrontMaxs;
	GetVolumePlanes( ivMins, ivMaxs, ivDirection, &ivFrontMins, &ivFrontMaxs, NULL, NULL );

	if ( !CanExpandWorld( ivFrontMins, -ivDirection ) )
	{
		return false;
	}

	IntVector3D ivDiagonal = ivMaxs - ivMins;
	for ( int i = 0; i < ORIENTATION_COUNT; ++i )
	{
		if ( g_ivSurfaceNormals[i] == -ivDirection )
		{
			continue;
		}

		bool bIsPositiveNormal = ( i <= ORIENTATION_Z_POS );
		int nOffset = qAbs( IntVector3D::dotProduct( ivDiagonal, g_ivSurfaceNormals[i] ) ) + 1;

		IntVector3D ivSurfaceMins = bIsPositiveNormal ? ( ivMins + g_ivSurfaceNormals[i] * nOffset ) : ( ivMins + g_ivSurfaceNormals[i] );
		IntVector3D ivSurfaceMaxs = bIsPositiveNormal ? ( ivMaxs + g_ivSurfaceNormals[i] ) : ( ivMaxs + g_ivSurfaceNormals[i] * nOffset );

		if ( !CanMoveAnchoredItems( ivSurfaceMins, ivSurfaceMaxs, g_ivSurfaceNormals[i], ivDirection ) )
		{
			return false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Shift a 3D voxel volume and its items one voxel along ivDirection
//-----------------------------------------------------------------------------
void CVoxelTestChamber::ExtrudeVolume( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDirection, bool bForce )
{
	IntVector3D ivFrontMins;
	IntVector3D ivFrontMaxs;
	IntVector3D ivBackMins;
	IntVector3D ivBackMaxs;
	GetVolumePlanes( ivMins, ivMaxs, ivDirection, &ivFrontMins, &ivFrontMaxs, &ivBackMins, &ivBackMaxs );

	ExtrudeVoid( ivFrontMins, ivFrontMaxs, ivDirection, false );
	CopyVolume( ivMins, ivMaxs, ivDirection );
	MoveItems( ivMins, ivMaxs, ivDirection, bForce, NULL );
	ExtrudeVoid( ivBackMins - ivDirection, ivBackMaxs - ivDirection, ivDirection, false );
	ExtrudeSolid( ivBackMins, ivBackMaxs, ivDirection );
}

//-----------------------------------------------------------------------------
// Purpose: Extrude the currently selected volume one voxel along ivDirection
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::ExtrudeVolume( const IntVector3D &ivDirection )
{
	IntVector3D ivMins = m_carat.GetMins();
	IntVector3D ivMaxs = m_carat.GetMaxs();

	if ( !CanExtrudeVolume( ivMins, ivMaxs, ivDirection ) )
	{
		return false;
	}

	IntVector3D ivFrontMins;
	IntVector3D ivFrontMaxs;
	IntVector3D ivBackMins;
	IntVector3D ivBackMaxs;
	GetVolumePlanes( ivMins, ivMaxs, ivDirection, &ivFrontMins, &ivFrontMaxs, &ivBackMins, &ivBackMaxs );

	CActionFactory::Get()->BeginExtrusionActions();

	if ( ExpandWorldSize( ivFrontMins, -ivDirection ) )
	{
		ivMins = m_carat.GetMins();
		ivMaxs = m_carat.GetMaxs();
	}

	ExtrudeVolume( ivMins, ivMaxs, ivDirection, false );
	ShiftCarat( ivDirection );
	FixUpWorldSize();

	g_ItemManager.WorldChanged();
	g_ItemManager.ItemsNeedUpdating();

	CActionFactory::Get()->EndExtrusionActions();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Queue a chamber resize action and fill newly exposed slices with solid
//-----------------------------------------------------------------------------
void CVoxelTestChamber::ChangeChamberSize( const IntVector3D &ivOffset )
{
	IntVector3D vPreviousSize = m_ivChamberSize;

	CSetChamberSize *pSetChamberSize = new CSetChamberSize( m_ivChamberSize + ivOffset );
	CActionFactory::Get()->AddAction( pSetChamberSize );

	if ( IsPositiveNormal( ivOffset ) )
	{
		IntVector3D vPlaneMins = ivOffset * IntVector3D::dotProduct( vPreviousSize, ivOffset );
		IntVector3D vPlaneMaxs = vPreviousSize;
		SetSelectionTo( vPlaneMins, vPlaneMaxs, true, false, false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Apply solid/void state and/or item deletion across a voxel region
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetSelectionTo( const IntVector3D &ivMins, const IntVector3D &ivMaxs, bool bSetSolid, bool bShouldDeleteItems, bool bItemsOnly )
{
	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				IntVector3D ivPos( x, y, z );
				bool bSolid = bItemsOnly ? IsSolid( ivPos ) : bSetSolid;
				SetVoxelTo( ivPos, bSolid, bShouldDeleteItems );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Queue undo actions to update a voxel's solidity and optionally delete items
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetVoxelTo( const IntVector3D &ivPos, bool bSetSolid, bool bShouldDeleteItem )
{
	if ( bShouldDeleteItem )
	{
		QVector< CEditorItemBase * > items;
		g_ItemManager.GetItemsAt( ivPos, &items );

		for ( int i = 0; i < items.size(); ++i )
		{
			CEditorItemBase *pItem = items[i];
			if ( pItem != NULL )
			{
				if ( !m_carat.IsSurfaceSelection() || pItem->GetUp() == g_ivSurfaceNormals[m_carat.GetCurrentCarat().m_planeSide] )
				{
					if ( pItem->IsDeletable() )
					{
						CAddObject *pRemoveObject = new CAddObject( false, pItem );
						CActionFactory::Get()->AddAction( pRemoveObject );
						ConnectionType_t type = CONNECTION_TYPE_ANY;
						pItem->DeleteAllConnectionsOfType( type );
					}
				}
			}
		}
	}

	bool bCheck = bSetSolid ? !IsSolid( ivPos ) : IsSolid( ivPos );
	if ( bCheck )
	{
		CSetSolid *pSetSolid = new CSetSolid( bSetSolid, ivPos );
		CActionFactory::Get()->AddAction( pSetSolid );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Propagate face portalability when extruding or carving a voxel
//-----------------------------------------------------------------------------
void CVoxelTestChamber::PreservePortalability( const IntVector3D &ivFrom, const IntVector3D &ivTo, Orientation_t orientation )
{
	Orientation_t sides[4];
	switch ( orientation )
	{
	case ORIENTATION_X_POS:
	case ORIENTATION_X_NEG:
		sides[0] = ORIENTATION_Y_POS;
		sides[1] = ORIENTATION_Y_NEG;
		sides[2] = ORIENTATION_Z_POS;
		sides[3] = ORIENTATION_Z_NEG;
		break;
	case ORIENTATION_Y_POS:
	case ORIENTATION_Y_NEG:
		sides[0] = ORIENTATION_X_POS;
		sides[1] = ORIENTATION_X_NEG;
		sides[2] = ORIENTATION_Z_POS;
		sides[3] = ORIENTATION_Z_NEG;
		break;
	case ORIENTATION_Z_POS:
	case ORIENTATION_Z_NEG:
		sides[0] = ORIENTATION_X_POS;
		sides[1] = ORIENTATION_X_NEG;
		sides[2] = ORIENTATION_Y_POS;
		sides[3] = ORIENTATION_Y_NEG;
		break;
	default:
		return;
	}

	bool bAlongNormal = ( ( ivTo - ivFrom ) == g_ivSurfaceNormals[orientation] );
	bool bSurfacePortalable = IsPortalableSide( ivFrom, orientation );
	SetPortalableAction( ivTo, orientation, bSurfacePortalable );

	IntVector3D ivOffset = bAlongNormal ? g_ivSurfaceNormals[orientation] : IntVector3D( 0, 0, 0 );

	for ( int i = 0; i < 4; ++i )
	{
		Orientation_t side = sides[i];
		IntVector3D ivSideFrom = ivFrom - ivOffset;
		IntVector3D ivSideTo = ivTo - ivOffset;
		bool bFromSideSolid = IsSolid( ivSideFrom - g_ivSurfaceNormals[side] );
		bool bToSideSolid = IsSolid( ivSideTo - g_ivSurfaceNormals[side] );

		if ( bAlongNormal )
		{
			if ( !bToSideSolid )
			{
				SetPortalableAction( ivSideTo, side, bSurfacePortalable );
			}
		}
		else if ( bFromSideSolid )
		{
			if ( bToSideSolid )
			{
				bool bIsPortalable = IsPortalableSide( ivSideFrom, side );
				SetPortalableAction( ivSideTo, side, bIsPortalable );
			}
		}
		else if ( bToSideSolid )
		{
			bool bIsPortalable = IsPortalableSide( ivSideFrom - g_ivSurfaceNormals[side], orientation );
			SetPortalableAction( ivSideTo, side, bIsPortalable );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Queue an undoable carat selection movement action
//-----------------------------------------------------------------------------
void CVoxelTestChamber::MoveCarat( const IntVector3D &ivStartPos, Orientation_t startPlane, const IntVector3D &ivCurrentPos, Orientation_t currentPlane )
{
	const CaratData_t &previousStart = g_TestChamber.m_carat.GetStartCarat();
	const CaratData_t &previousCurrent = g_TestChamber.m_carat.GetCurrentCarat();

	CaratData_t newStart;
	newStart.m_ivVoxelPos = ivStartPos;
	newStart.m_planeSide = startPlane;

	CaratData_t newCurrent;
	newCurrent.m_ivVoxelPos = ivCurrentPos;
	newCurrent.m_planeSide = currentPlane;

	CMoveCarat *pCaratAction = new CMoveCarat( previousStart, previousCurrent, newStart, newCurrent );
	CActionFactory::Get()->AddAction( pCaratAction );
}

//-----------------------------------------------------------------------------
// Purpose: Queue move actions for items anchored inside or on the boundary of a box
//-----------------------------------------------------------------------------
void CVoxelTestChamber::MoveItems( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDirection, bool bShiftWorld, IntVector3D *pivSurfaceNormal )
{
	int nCount = g_ItemManager.ItemCount();
	for ( int i = 0; i < nCount; ++i )
	{
		CEditorItemBase *pItem = g_ItemManager.GetItemAtIndex( i );
		if ( pItem == NULL || ( pItem->m_pItemData->m_bPseudoHandle && !bShiftWorld ) )
		{
			continue;
		}

		if ( pivSurfaceNormal != NULL && *pivSurfaceNormal != pItem->GetUp() )
		{
			continue;
		}

		if ( bShiftWorld || pItem->IsBoundIntersectingWithAnchorPoint( ivMins, ivMaxs ) )
		{
			CMoveObject *pMove = new CMoveObject( pItem, !bShiftWorld );
			pMove->SetEndData( pItem->GetVoxelPos() + ivDirection, pItem->GetLocalPos(), pItem->GetAngles() );
			CActionFactory::Get()->AddAction( pMove );
		}
		else if ( !m_carat.IsSurfaceSelection() )
		{
			IntVector3D ivDiagonal = ivMaxs - ivMins;
			bool bMoved = false;

			for ( int j = 0; j < ORIENTATION_COUNT && !bMoved; ++j )
			{
				bool bIsPositiveNormal = ( j <= ORIENTATION_Z_POS );
				int nOffset = qAbs( IntVector3D::dotProduct( ivDiagonal, g_ivSurfaceNormals[j] ) ) + 1;

				IntVector3D ivSurfaceMins = bIsPositiveNormal ? ( ivMins + g_ivSurfaceNormals[j] * nOffset ) : ( ivMins + g_ivSurfaceNormals[j] );
				IntVector3D ivSurfaceMaxs = bIsPositiveNormal ? ( ivMaxs + g_ivSurfaceNormals[j] ) : ( ivMaxs + g_ivSurfaceNormals[j] * nOffset );

				if ( pItem->IsBoundIntersectingWithAnchorPoint( ivSurfaceMins, ivSurfaceMaxs ) &&
					 pItem->GetUp() == g_ivSurfaceNormals[j] )
				{
					CMoveObject *pMove = new CMoveObject( pItem, true );
					pMove->SetEndData( pItem->GetVoxelPos() + ivDirection, pItem->GetLocalPos(), pItem->GetAngles() );
					CActionFactory::Get()->AddAction( pMove );
					bMoved = true;
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Test whether a solid voxel has at least one adjacent open voxel
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::IsValidSolid( const IntVector3D &ivPos )
{
	if ( !IsSolid( ivPos ) )
	{
		return false;
	}

	for ( int i = 0; i < ORIENTATION_COUNT; ++i )
	{
		if ( !IsSolid( ivPos - g_ivSurfaceNormals[i] ) )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Test whether a voxel has an adjacent solid surface or is a valid solid
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::ShouldCopyVoxel( const IntVector3D &ivPos )
{
	if ( IsValidSolid( ivPos ) )
	{
		return true;
	}

	for ( int i = 0; i < ORIENTATION_COUNT; ++i )
	{
		if ( IsSolid( ivPos - g_ivSurfaceNormals[i] ) )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Copy voxel solidity and adjacent surface portalability from ivFrom to ivTo
//-----------------------------------------------------------------------------
void CVoxelTestChamber::CopyVoxel( const IntVector3D &ivFrom, const IntVector3D &ivTo )
{
	if ( !IsSolid( ivFrom ) )
	{
		for ( int i = 0; i < ORIENTATION_COUNT; ++i )
		{
			if ( IsSolid( ivFrom - g_ivSurfaceNormals[i] ) && IsSolid( ivTo - g_ivSurfaceNormals[i] ) )
			{
				bool bPortalable = IsPortalableSide( ivFrom, (Orientation_t)i );
				SetPortalableAction( ivTo, (Orientation_t)i, bPortalable );
			}
		}
	}
	else
	{
		for ( int i = 0; i < ORIENTATION_COUNT; ++i )
		{
			if ( !IsSolid( ivTo - g_ivSurfaceNormals[i] ) )
			{
				Orientation_t outerSide = NormalSurface( -g_ivSurfaceNormals[i] );
				bool bPortalable = false;
				if ( !IsSolid( ivFrom - g_ivSurfaceNormals[i] ) )
				{
					bPortalable = IsPortalableSide( ivFrom - g_ivSurfaceNormals[i], outerSide );
				}
				else
				{
					bPortalable = IsPortalableSide( ivTo, NormalSurface( ivTo - ivFrom ) );
				}
				SetPortalableAction( ivTo - g_ivSurfaceNormals[i], outerSide, bPortalable );
			}
		}
	}

	SetVoxelTo( ivTo, IsSolid( ivFrom ), false );
}

//-----------------------------------------------------------------------------
// Purpose: Copy a 3D region of voxels one step in ivDirection in back-to-front order
//-----------------------------------------------------------------------------
void CVoxelTestChamber::CopyVolume( const IntVector3D &ivMins, const IntVector3D &ivMaxs, const IntVector3D &ivDirection )
{
	bool bIsPositiveNormal = IsPositiveNormal( ivDirection );
	Orientation_t side = NormalSurface( ivDirection );

	switch ( side )
	{
	case ORIENTATION_X_POS:
	case ORIENTATION_X_NEG:
	{
		int nPlanes = ivMaxs.x() - ivMins.x();
		for ( int i = 0; i <= nPlanes; ++i )
		{
			int x = bIsPositiveNormal ? ( ivMaxs.x() - i ) : ( ivMins.x() + i );
			for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					IntVector3D ivPos( x, y, z );
					CopyVoxel( ivPos, ivPos + ivDirection );
				}
			}
		}
		break;
	}
	case ORIENTATION_Y_POS:
	case ORIENTATION_Y_NEG:
	{
		int nPlanes = ivMaxs.y() - ivMins.y();
		for ( int i = 0; i <= nPlanes; ++i )
		{
			int y = bIsPositiveNormal ? ( ivMaxs.y() - i ) : ( ivMins.y() + i );
			for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					IntVector3D ivPos( x, y, z );
					CopyVoxel( ivPos, ivPos + ivDirection );
				}
			}
		}
		break;
	}
	case ORIENTATION_Z_POS:
	case ORIENTATION_Z_NEG:
	{
		int nPlanes = ivMaxs.z() - ivMins.z();
		for ( int i = 0; i <= nPlanes; ++i )
		{
			int z = bIsPositiveNormal ? ( ivMaxs.z() - i ) : ( ivMins.z() + i );
			for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
			{
				for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
				{
					IntVector3D ivPos( x, y, z );
					CopyVoxel( ivPos, ivPos + ivDirection );
				}
			}
		}
		break;
	}
	default:
		break;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set portalability on the selected surface plane across the selection
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetSelectionSurfacePortalable( bool bPortalable )
{
	const IntVector3D &ivMins = m_carat.GetMins();
	const IntVector3D &ivMaxs = m_carat.GetMaxs();

	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				IntVector3D ivPos( x, y, z );
				Orientation_t planeSide = m_carat.GetCurrentCarat().m_planeSide;
				if ( IsPortalableSide( ivPos, planeSide ) != bPortalable )
				{
					SetPortalableAction( ivPos, planeSide, bPortalable );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set portalability on all 6 faces of every voxel in the selection
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetSelectionVolumePortalable( bool bPortalable )
{
	const IntVector3D &ivMins = m_carat.GetMins();
	const IntVector3D &ivMaxs = m_carat.GetMaxs();

	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				IntVector3D ivPos( x, y, z );
				for ( int side = 0; side < ORIENTATION_COUNT; ++side )
				{
					bool bCheck = bPortalable ? !IsPortalableSide( ivPos, (Orientation_t)side ) : IsPortalableSide( ivPos, (Orientation_t)side );
					if ( bCheck )
					{
						SetPortalableAction( ivPos, (Orientation_t)side, bPortalable );
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Invert portalability on the selected surface plane across the selection
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetSelectionSurfacePortalableInvert( void )
{
	const IntVector3D &ivMins = m_carat.GetMins();
	const IntVector3D &ivMaxs = m_carat.GetMaxs();

	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				IntVector3D ivPos( x, y, z );
				Orientation_t side = m_carat.GetCurrentCarat().m_planeSide;
				bool bIsPortalable = IsPortalableSide( ivPos, side );
				SetPortalableAction( ivPos, side, !bIsPortalable );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Invert portalability on all 6 faces of every voxel in the selection
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetSelectionVolumePortalableInvert( void )
{
	const IntVector3D &ivMins = m_carat.GetMins();
	const IntVector3D &ivMaxs = m_carat.GetMaxs();

	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				IntVector3D ivPos( x, y, z );
				for ( int side = 0; side < ORIENTATION_COUNT; ++side )
				{
					bool bIsPortalable = IsPortalableSide( ivPos, (Orientation_t)side );
					SetPortalableAction( ivPos, (Orientation_t)side, !bIsPortalable );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle viewport double-click by flood-filling the current surface
//-----------------------------------------------------------------------------
void CVoxelTestChamber::OnDoubleClicked( void )
{
	FloodFillSurfaceSelection();
}

//-----------------------------------------------------------------------------
// Purpose: Flood-fill the carat selection across a coplanar exposed wall surface
//-----------------------------------------------------------------------------
void CVoxelTestChamber::FloodFillSurfaceSelection( void )
{
	IntVector3D ivVecX;
	IntVector3D ivVecY;
	Orientation_t planeSide = m_carat.GetCurrentCarat().m_planeSide;
	GetXYonPlane( planeSide, ivVecX, ivVecY );
	const IntVector3D &ivNormal = g_ivSurfaceNormals[planeSide];

	QVector< IntVector3D > floodVector;
	floodVector.push_back( m_carat.GetCurrentCarat().m_ivVoxelPos );

	IntVector3D ivInvalidMin( 9999, 9999, 9999 );
	IntVector3D ivInvalidMax( -1, -1, -1 );
	IntVector3D ivMins( ivInvalidMin );
	IntVector3D ivMaxs( ivInvalidMax );

	QVector< IntVector3D > testedList;
	while ( !floodVector.isEmpty() )
	{
		IntVector3D ivFloodPoint = floodVector.last();
		floodVector.pop_back();

		if ( !testedList.contains( ivFloodPoint ) )
		{
			testedList.push_back( ivFloodPoint );

			if ( !IsSolid( ivFloodPoint ) && IsSolid( ivFloodPoint - ivNormal ) )
			{
				if ( ivFloodPoint.x() <= ivMins.x() || ivFloodPoint.y() <= ivMins.y() || ivFloodPoint.z() <= ivMins.z() ||
					 ivFloodPoint.x() >= ivMaxs.x() || ivFloodPoint.y() >= ivMaxs.y() || ivFloodPoint.z() >= ivMaxs.z() )
				{
					ivMins = GetMins( ivFloodPoint, ivMins );
					ivMaxs = GetMaxs( ivFloodPoint, ivMaxs );

					floodVector.push_back( ivFloodPoint + ivVecX );
					floodVector.push_back( ivFloodPoint - ivVecX );
					floodVector.push_back( ivFloodPoint + ivVecY );
					floodVector.push_back( ivFloodPoint - ivVecY );
				}
			}
		}
	}

	if ( ivMins != ivInvalidMin && ivMaxs != ivInvalidMax )
	{
		g_TestChamber.MoveCarat( ivMins, planeSide, ivMaxs, planeSide );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Flood-fill deadly goo downwards and horizontally from a goo item
//-----------------------------------------------------------------------------
void CVoxelTestChamber::FloodFillGoo( const IntVector3D &ivGooItemPos )
{
	QVector< IntVector3D > floodVector;
	floodVector.push_back( ivGooItemPos );

	while ( !floodVector.isEmpty() )
	{
		IntVector3D ivFloodPoint = floodVector.last();
		floodVector.pop_back();

		if ( ValidFloodPos( ivFloodPoint, ivGooItemPos ) )
		{
			m_voxels[ivFloodPoint.x()][ivFloodPoint.y()][ivFloodPoint.z()].m_gooState =
				( ivFloodPoint.z() == ivGooItemPos.z() ) ? GOO_TOP : GOO_FILLED;

			for ( int i = 0; i < ORIENTATION_COUNT; ++i )
			{
				if ( ValidFloodPos( ivFloodPoint + g_ivSurfaceNormals[i], ivGooItemPos ) )
				{
					floodVector.push_back( ivFloodPoint + g_ivSurfaceNormals[i] );
				}
			}
		}
	}

	g_ItemManager.ItemsNeedUpdating();
}

//-----------------------------------------------------------------------------
// Purpose: Render translucent goo volumes and picking planes for goo-anchored items
//-----------------------------------------------------------------------------
void CVoxelTestChamber::RenderGooSurfaces( void )
{
	CQP2EditorViewport *pViewport = GetViewport();
	if ( pViewport->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		glEnable( GL_BLEND );

		CBatchGeometryQuad batch;
		QColor batchColor[5];
		for ( int i = 0; i < 5; ++i )
		{
			batchColor[i] = QColor( 129, 158, 167, 150 );
		}

		for ( int x = 0; x < m_ivChamberSize.x(); ++x )
		{
			for ( int y = 0; y < m_ivChamberSize.y(); ++y )
			{
				for ( int z = 0; z < m_ivChamberSize.z(); ++z )
				{
					if ( m_voxels[x][y][z].m_iCachedVisibleSurfaceFlag != 0 )
					{
						IntVector3D ivVoxelPos( x, y, z );
						VoxelGooState_t gooState = m_voxels[x][y][z].m_gooState;
						if ( gooState != GOO_NONE )
						{
							bool bTopGoo = ( gooState == GOO_TOP );
							for ( int o = 0; o < ORIENTATION_COUNT; ++o )
							{
								if ( ( !bTopGoo || o != ORIENTATION_Z_NEG ) &&
									 pViewport->IsSurfaceVisible( ivVoxelPos, (Orientation_t)o, NULL ) )
								{
									float flGooHeight = ( bTopGoo && IntVector3D::dotProduct( g_ivSurfaceNormals[o], IntVector3D( 0, 0, 1 ) ) == 0 ) ? 0.75f : 1.0f;

									IntVector3D ivecX;
									IntVector3D ivecY;
									GetXYonPlane( (Orientation_t)o, ivecX, ivecY );

									IntVector3D ivQuadStart = GetQuadStartPosition( ivecX, ivecY, ivVoxelPos, (Orientation_t)o );

									QVector3D gooQuad[4];
									InitQuad(
										ivecX,
										ivecY,
										(float)ivQuadStart.x(),
										(float)ivQuadStart.y() + flGooHeight,
										(float)ivQuadStart.x() + 1.0f,
										(float)ivQuadStart.y(),
										(float)ivQuadStart.z() + 0.001f,
										gooQuad );

									batch->Add( gooQuad, batchColor );
								}
							}
						}
					}
				}
			}
		}

		glDisable( GL_BLEND );
	}

	if ( pViewport->IsGeometryEnabled( GEOMETRY_SELECTION ) &&
		 ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK ) &&
		 g_ItemManager.GetSelectedItem() != NULL &&
		 g_ItemManager.GetSelectedItem()->m_pItemData->m_bAnchorsOnGoo )
	{
		glLoadName( RENDER_NAME_SURFACE );

		IntVector3D ivecX;
		IntVector3D ivecY;
		GetXYonPlane( ORIENTATION_Z_POS, ivecX, ivecY );

		QColor color( 255, 255, 255, 255 );
		for ( int x = 0; x < m_ivChamberSize.x(); ++x )
		{
			for ( int y = 0; y < m_ivChamberSize.y(); ++y )
			{
				for ( int z = 0; z < m_ivChamberSize.z(); ++z )
				{
					if ( m_voxels[x][y][z].m_gooState == GOO_TOP )
					{
						glPushName( ORIENTATION_Z_POS );
						glPushName( x );
						glPushName( y );
						glPushName( z + 1 );

						IntVector3D ivQuadStart = GetQuadStartPosition( ivecX, ivecY, IntVector3D( x, y, z ), ORIENTATION_Z_POS );

						QVector3D gooQuad[4];
						InitQuad(
							ivecX,
							ivecY,
							(float)ivQuadStart.x(),
							(float)ivQuadStart.y() + 1.0f,
							(float)ivQuadStart.x() + 1.0f,
							(float)ivQuadStart.y(),
							(float)( ivQuadStart.z() + 1 ),
							gooQuad );

						DrawQuad( gooQuad, color );

						glPopName();
						glPopName();
						glPopName();
						glPopName();
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Check whether a voxel can be filled by a goo flood from ivGooItemPos
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::ValidFloodPos( const IntVector3D &ivFloodPos, const IntVector3D &ivGooItemPos )
{
	if ( !IsPositionInBound( ivFloodPos ) || IsSolid( ivFloodPos ) || ivFloodPos.z() > ivGooItemPos.z() )
	{
		return false;
	}

	VoxelData_t &vox = m_voxels[ivFloodPos.x()][ivFloodPos.y()][ivFloodPos.z()];
	bool bIsGoo = IsGoo( ivFloodPos );
	return !bIsGoo || ( ivFloodPos.z() < ivGooItemPos.z() && vox.m_gooState == GOO_TOP );
}

//-----------------------------------------------------------------------------
// Purpose: Clear all goo states across the chamber
//-----------------------------------------------------------------------------
void CVoxelTestChamber::ClearAllGoo( void )
{
	IntVector3D ivChamberSize = m_ivChamberSize;
	for ( int x = 0; x < ivChamberSize.x(); ++x )
	{
		for ( int y = 0; y < ivChamberSize.y(); ++y )
		{
			for ( int z = 0; z < ivChamberSize.z(); ++z )
			{
				m_voxels[x][y][z].m_gooState = GOO_NONE;
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Virtual notification hook for chamber modification status changes
//-----------------------------------------------------------------------------
void CVoxelTestChamber::BroadcastModifiedStatusChanged( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Per-frame update of antline topology and cached VMF export limits
//-----------------------------------------------------------------------------
void CVoxelTestChamber::FrameUpdate( void )
{
	UpdateAntLineSurfaceTopology();
	UpdateCachedExportLimit();
}

//-----------------------------------------------------------------------------
// Purpose: Register an item collision entry at a voxel in the extra voxel grid
//-----------------------------------------------------------------------------
void CVoxelTestChamber::AddCollisionEntry( const IntVector3D &ivPos, const CollisionEntry_t &entry )
{
	IntVector3D ivOffsetEntry = ivPos + g_ivExtraVoxelOffset;
	ExtraVoxelData_t &vox = m_extraVoxelData[ivOffsetEntry.x()][ivOffsetEntry.y()][ivOffsetEntry.z()];
	vox.AddCollisionEntry( entry );
	m_markedExtraVoxels.push_back( ivOffsetEntry );
}

//-----------------------------------------------------------------------------
// Purpose: Clear all item collision entries across marked extra voxels
//-----------------------------------------------------------------------------
void CVoxelTestChamber::ClearAllCollisioEntries( void )
{
	for ( int i = 0; i < m_markedExtraVoxels.size(); ++i )
	{
		const IntVector3D &ivPos = m_markedExtraVoxels[i];
		m_extraVoxelData[ivPos.x()][ivPos.y()][ivPos.z()].Clear();
	}

	m_markedExtraVoxels.clear();
}

//-----------------------------------------------------------------------------
// Purpose: Test whether a light strip or barrier hazard sits on a voxel face
//-----------------------------------------------------------------------------
bool CVoxelTestChamber::HasSmallGridItem( const IntVector3D &ivVoxel, Orientation_t side )
{
	IntVector3D ivNormal = g_ivSurfaceNormals[side];
	IntVector3D ivVoxelToCheck = ivVoxel + ivNormal;

	for ( int i = 0; i < m_vSmallGridItems.size(); ++i )
	{
		if ( m_vSmallGridItems[i]->m_pItemData->m_strType == "ITEM_BARRIER_HAZARD" )
		{
			CItemBarrierHazard *pItemBarrierHazard = (CItemBarrierHazard *)m_vSmallGridItems[i];
			if ( pItemBarrierHazard->IsPosOnExtents( ivVoxelToCheck, ivNormal ) )
			{
				return true;
			}
		}
		else if ( m_vSmallGridItems[i]->GetVoxelPos() == ivVoxelToCheck &&
				  m_vSmallGridItems[i]->GetUp() == ivNormal )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Return the last recorded map compile time in milliseconds
//-----------------------------------------------------------------------------
int CVoxelTestChamber::GetLastCompileTimeMS( void )
{
	return (int)( m_flLastCompileTime * 1000.0f );
}

//-----------------------------------------------------------------------------
// Purpose: Record the last map compile time in seconds
//-----------------------------------------------------------------------------
void CVoxelTestChamber::SetLastCompileTime( float flLastCompileTime )
{
	m_flLastCompileTime = flLastCompileTime;
}
