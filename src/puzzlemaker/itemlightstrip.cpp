//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Light strip editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemlightstrip.h"
#include "datamodel.h"
#include "utils.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemLightStrip::CItemLightStrip( void )
{
	SetLocalPos( m_ivForward.ToQVector3D() * -0.125f );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemLightStrip::~CItemLightStrip( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Compute the 4x4 subsurface collision strip along the light strip
//-----------------------------------------------------------------------------
void CItemLightStrip::RecomputeCollisionVoxels( void )
{
	CEditorItemFactory::OccupiedVoxelVector vOccupiedVoxels;

	IntVector3D ivAbsForward = ( IntVector3D::dotProduct( m_ivForward, IntVector3D( 1, 1, 1 ) ) >= 0 ) ? m_ivForward : -m_ivForward;

	float flLocalPosDotForward = QVector3D::dotProduct( GetLocalPos() + QVector3D( 0.5f, 0.5f, 0.5f ), ivAbsForward.ToQVector3D() );

	IntVector3D ivRight = GetRight();
	ivRight = ( IntVector3D::dotProduct( ivRight, IntVector3D( 1, 1, 1 ) ) >= 0 ) ? ivRight : -ivRight;

	IntVector3D ivNormalOffset = ( IntVector3D::dotProduct( m_ivUp, IntVector3D( 1, 1, 1 ) ) <= 0 ) ? ( m_ivUp * 3 ) : IntVector3D( 0, 0, 0 );

	CEditorItemFactory::OccupiedVoxel anchorVox;
	anchorVox.Init( m_ivVoxelPos, COLLIDE_SOLID, COLLIDE_SOLID | COLLIDE_ANTLINES, true, false );

	for ( int i = 0; i < 4; ++i )
	{
		if ( qAbs( flLocalPosDotForward - ( i * 0.25f + 0.125f ) ) <= 0.15f )
		{
			for ( int j = 0; j < 4; ++j )
			{
				anchorVox.AddSubSurface( -ivNormalOffset + ivAbsForward * i + ivRight * j, m_ivUp );
			}
		}
	}

	vOccupiedVoxels.push_back( anchorVox );
	SetTransformedCollisionVoxels( vOccupiedVoxels );
}
