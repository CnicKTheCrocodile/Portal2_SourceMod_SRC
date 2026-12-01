//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Carat selection state and bounds computation
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "carat.h"
#include "utils.h"

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
CCarat::CCarat( void )
	: m_bSurfaceSelection( true )
	, m_bNeedsRecomputeBounds( false )
{
	m_ivMins = m_ivMaxs = IntVector3D( 0, 0, 0 );
}

//-----------------------------------------------------------------------------
// Accessors
//-----------------------------------------------------------------------------
const CaratData_t &CCarat::GetCurrentCarat( void )
{
	RecomputeCaratBounds();
	return m_current;
}

const CaratData_t &CCarat::GetStartCarat( void )
{
	RecomputeCaratBounds();
	return m_start;
}

const IntVector3D &CCarat::GetMins( void )
{
	RecomputeCaratBounds();
	return m_ivMins;
}

const IntVector3D &CCarat::GetMaxs( void )
{
	RecomputeCaratBounds();
	return m_ivMaxs;
}

bool CCarat::IsSurfaceSelection( void )
{
	RecomputeCaratBounds();
	return m_bSurfaceSelection;
}

//-----------------------------------------------------------------------------
// Mutators
//-----------------------------------------------------------------------------
void CCarat::SetCurrentCarat( const CaratData_t &carat )
{
	m_current = carat;
	m_bNeedsRecomputeBounds = true;
}

void CCarat::SetStartCarat( const CaratData_t &carat )
{
	m_start = carat;
	m_bNeedsRecomputeBounds = true;
}

//-----------------------------------------------------------------------------
// Validation
//-----------------------------------------------------------------------------
bool CCarat::IsValid( void )
{
	RecomputeCaratBounds();
	IntVector3D ivInvalidPos( -INT_MAX, -INT_MAX, -INT_MAX );
	return ( m_ivMins != ivInvalidPos || m_ivMaxs != ivInvalidPos );
}

//-----------------------------------------------------------------------------
// Recompute bounding volume and surface-selection state from start/current
//-----------------------------------------------------------------------------
void CCarat::RecomputeCaratBounds( void )
{
	if ( !m_bNeedsRecomputeBounds )
	{
		return;
	}

	Orientation_t startSide = m_start.m_planeSide;
	Orientation_t currentSide = m_current.m_planeSide;
	m_bSurfaceSelection = false;

	if ( startSide == currentSide )
	{
		m_ivMins = ::GetMins( m_start.m_ivVoxelPos, m_current.m_ivVoxelPos );
		m_ivMaxs = ::GetMaxs( m_start.m_ivVoxelPos, m_current.m_ivVoxelPos );

		const IntVector3D &ivNormal = g_ivSurfaceNormals[startSide];
		if ( IntVector3D::dotProduct( m_ivMaxs - m_ivMins, ivNormal ) == 0 )
		{
			m_bSurfaceSelection = true;
		}
		else
		{
			if ( IsPositiveNormal( ivNormal ) )
			{
				m_ivMaxs -= ivNormal;
			}
			else
			{
				m_ivMins -= ivNormal;
			}
		}

		m_bNeedsRecomputeBounds = false;
		return;
	}

	// X axis
	const IntVector3D &ivCurrent = m_current.m_ivVoxelPos;
	const IntVector3D &ivStart = m_start.m_ivVoxelPos;

	if ( ivCurrent.x() == ivStart.x() )
	{
		m_ivMins.setX( ivCurrent.x() );
		m_ivMaxs.setX( ivCurrent.x() );
	}
	else if ( ivCurrent.x() > ivStart.x() )
	{
		int nMinX = ivStart.x();
		if ( startSide == ORIENTATION_X_NEG )
		{
			++nMinX;
		}
		m_ivMins.setX( nMinX );

		int nMaxX = ivCurrent.x();
		if ( currentSide == ORIENTATION_X_POS )
		{
			--nMaxX;
		}
		m_ivMaxs.setX( nMaxX );
	}
	else
	{
		int nMinX = ivCurrent.x();
		if ( currentSide == ORIENTATION_X_NEG )
		{
			++nMinX;
		}
		m_ivMins.setX( nMinX );

		int nMaxX = ivStart.x();
		if ( startSide == ORIENTATION_X_POS )
		{
			--nMaxX;
		}
		m_ivMaxs.setX( nMaxX );
	}

	// Y axis
	if ( ivCurrent.y() == ivStart.y() )
	{
		m_ivMins.setY( ivCurrent.y() );
		m_ivMaxs.setY( ivCurrent.y() );
	}
	else if ( ivCurrent.y() > ivStart.y() )
	{
		int nMinY = ivStart.y();
		if ( startSide == ORIENTATION_Y_NEG )
		{
			++nMinY;
		}
		m_ivMins.setY( nMinY );

		int nMaxY = ivCurrent.y();
		if ( currentSide == ORIENTATION_Y_POS )
		{
			--nMaxY;
		}
		m_ivMaxs.setY( nMaxY );
	}
	else
	{
		int nMinY = ivCurrent.y();
		if ( currentSide == ORIENTATION_Y_NEG )
		{
			++nMinY;
		}
		m_ivMins.setY( nMinY );

		int nMaxY = ivStart.y();
		if ( startSide == ORIENTATION_Y_POS )
		{
			--nMaxY;
		}
		m_ivMaxs.setY( nMaxY );
	}

	// Z axis
	if ( ivCurrent.z() == ivStart.z() )
	{
		m_ivMins.setZ( ivCurrent.z() );
		m_ivMaxs.setZ( ivCurrent.z() );
	}
	else if ( ivCurrent.z() > ivStart.z() )
	{
		int nMinZ = ivStart.z();
		if ( startSide == ORIENTATION_Z_NEG )
		{
			++nMinZ;
		}
		m_ivMins.setZ( nMinZ );

		int nMaxZ = ivCurrent.z();
		if ( currentSide == ORIENTATION_Z_POS )
		{
			--nMaxZ;
		}
		m_ivMaxs.setZ( nMaxZ );
	}
	else
	{
		int nMinZ = ivCurrent.z();
		if ( currentSide == ORIENTATION_Z_NEG )
		{
			++nMinZ;
		}
		m_ivMins.setZ( nMinZ );

		int nMaxZ = ivStart.z();
		if ( startSide == ORIENTATION_Z_POS )
		{
			--nMaxZ;
		}
		m_ivMaxs.setZ( nMaxZ );
	}

	m_bNeedsRecomputeBounds = false;
}
