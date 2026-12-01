//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Flip panel editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itempanelflip.h"
#include "datamodel.h"
#include "utils.h"
#include "brushcreation.h"
#include "exportsolid.h"
#include "itemvmfexport.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemPanelFlip::CItemPanelFlip( void )
	: m_bShowTarget( false )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemPanelFlip::~CItemPanelFlip( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Update flip panel state (allow placement on top goo surfaces)
//-----------------------------------------------------------------------------
void CItemPanelFlip::OnUpdate( void )
{
	CEditorItemBase::OnUpdate();

	if ( g_TestChamber.GetVoxel( GetVoxelPos() ).m_gooState != GOO_FILLED )
	{
		SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Check whether the flip panel sits on a portalable surface
//-----------------------------------------------------------------------------
bool CItemPanelFlip::IsPanelOnPortableSurface( void )
{
	return g_TestChamber.IsPortalableSide( GetVoxelPos(), NormalSurface( m_ivUp ) );
}

//-----------------------------------------------------------------------------
// Purpose: Export the flip panel instance and rotating func_door_rotating brush
//-----------------------------------------------------------------------------
void CItemPanelFlip::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	if ( m_pItemData->m_instances.size() != 0 )
	{
		VMFEntityInstanceHeader( this, 0, m_pItemData->m_strTargetName, GetID(), limit, pStrExport );

		if ( pStrExport )
		{
			*pStrExport += VMFEntityOrigin( this );
			*pStrExport += VMFEntityAngles( this );
			*pStrExport += VMFEntityProperties( this );

			QString strStartPortalable = IsPanelOnPortableSurface() ? "1" : "0";
			*pStrExport += QString( "\t\"replace02\" \"$start_deployed " ) + strStartPortalable + "\"\n";
			*pStrExport += VMFEntityFooter();
		}

		IntVector3D ivSolidDimensions( 124, 124, 8 );
		IntVector3D ivBrushVoxelPos = m_ivVoxelPos - m_ivUp;
		IntVector3D ivCenter = ( ivBrushVoxelPos * 128 ) + ( m_ivUp * 64 ) + IntVector3D( 64, 64, 64 );
		IntVector3D ivRotateCenter = ivCenter - ( m_ivUp * 4 );

		const IntVector3D &ivForward = GetForwardForEmbeddingHullPlane( m_ivUp );

		CExportSolid funcBrushSolid;
		GenerateFlipPanelBrush( ivCenter, m_ivUp, ivForward, ivSolidDimensions, ivBrushVoxelPos, funcBrushSolid );

		QString strBrushName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "-flipping_panel";

		int nSpawnFlags = 0;
		if ( m_ivUp.z() != 0 )
		{
			if ( m_ivForward.y() != 0 )
			{
				nSpawnFlags = 96;
			}
			else if ( m_ivForward.x() != 0 )
			{
				nSpawnFlags = 160;
			}
		}
		else
		{
			nSpawnFlags = 32;
		}

		VMFEntityGenericHeader( QString( "func_door_rotating" ), strBrushName, limit, pStrExport );

		if ( pStrExport )
		{
			*pStrExport += QString(
				"\t\"speed\" \"380\"\n"
				"\t\"noise1\" \"World.a3JumpIntroRotatingPanelTravel\"\n"
				"\t\"noise2\" \"World.a3JumpIntroRotatingPanelArrive\"\n"
				"\t\"wait\" \"-1\"\n"
				"\t\"distance\" \"180\"\n"
				"\t\"spawnflags\" \"" ) + QString::number( nSpawnFlags ) + "\"\n";

			*pStrExport += VMFIntVector3D( QString( "origin" ), ivRotateCenter, 1 );
		}

		funcBrushSolid.Export( limit, pStrExport );

		if ( pStrExport )
		{
			*pStrExport += "}\n";
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Recompute collision voxels for the flip panel
//-----------------------------------------------------------------------------
void CItemPanelFlip::RecomputeCollisionVoxels( void )
{
	CEditorItemFactory::OccupiedVoxelVector voxels;
	TransformCollisionVoxelStandard( voxels );

	for ( int i = 0; i < voxels.size(); ++i )
	{
		voxels[i].Init( voxels[i].m_ivPos, COLLIDE_SOLID, COLLIDE_EVERYTHING & ~( COLLIDE_PHYSICS | 0x80 ), voxels[i].IsAnchorPoint(), voxels[i].IsEmbedded() );
	}

	SetTransformedCollisionVoxels( voxels );
}
