//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Stairs editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemstairs.h"
#include "datamodel.h"
#include "editoritemfactory.h"
#include "viewport.h"
#include "utils.h"

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CItemStairs::CItemStairs( void )
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CItemStairs::~CItemStairs( void )
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemStairs::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );
	if ( !bDuringLoad && GetInputCount() == 1 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_DEPLOYED, QString( "0" ) );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemStairs::RemoveInput( CEditorItemConnection *pInput )
{
	CEditorItemBase::RemoveInput( pInput );
	if ( GetInputCount() == 0 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_DEPLOYED, QString( "1" ) );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemStairs::RenderOpaque( void )
{
	QColor renderColor = GetRenderColor();
	int nModelIndex = ( GetPropertyValue( ITEM_PROPERTY_START_DEPLOYED ) == "1" ) ? 0 : 1;
	GetViewport()->DrawDisplayListModel( GetModel( nModelIndex ), renderColor, GetPos(), m_ivAng, RENDER_NAME_MODEL, m_ID );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemStairs::RecomputeCollisionVoxels( void )
{
	CEditorItemFactory::OccupiedVoxelVector voxels;
	TransformCollisionVoxelStandard( voxels );

	bool bDeployed = ( GetPropertyValue( ITEM_PROPERTY_START_DEPLOYED ) == "1" );
	for ( int i = 0; i < voxels.size(); ++i )
	{
		int nCollision = voxels[i].GetCollisionFlags();
		if ( !bDeployed )
		{
			nCollision &= ~COLLIDE_PHYSICS;
		}
		voxels[i].Init( voxels[i].m_ivPos, voxels[i].GetCollisionTypeFlags(), nCollision, voxels[i].IsAnchorPoint(), voxels[i].IsEmbedded() );
	}

	SetTransformedCollisionVoxels( voxels );
}
