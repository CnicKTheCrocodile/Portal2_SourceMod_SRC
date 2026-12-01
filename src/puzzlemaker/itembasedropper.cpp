//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class for cube and paint dropper editor items
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itembasedropper.h"
#include "actionfactory.h"
#include "actions.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemBaseDropper::CItemBaseDropper( void )
	: m_bEnabled( true )
{
}

//-----------------------------------------------------------------------------
// Purpose: Disable the dropper instead of deleting it when enabled
//-----------------------------------------------------------------------------
void CItemBaseDropper::MarkAsDeleted( bool bDeleted )
{
	if ( m_bEnabled && bDeleted )
	{
		DeleteAllConnectionsOfType( CONNECTION_STANDARD );
		CSetItemProperty *pProperty = new CSetItemProperty( this, ITEM_PROPERTY_DROPPER_ENABLED, QString( "0" ) );
		CActionFactory::Get()->AddAction( pProperty );
	}
	else
	{
		CEditorItemBase::MarkAsDeleted( bDeleted );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Recompute collision voxels only when the dropper is enabled
//-----------------------------------------------------------------------------
void CItemBaseDropper::RecomputeCollisionVoxels( void )
{
	if ( m_bEnabled )
	{
		CEditorItemBase::RecomputeCollisionVoxels();
	}
	else
	{
		CEditorItemFactory::OccupiedVoxelVector emptyVoxels;
		SetTransformedCollisionVoxels( emptyVoxels );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Recompute connection points only when the dropper is enabled
//-----------------------------------------------------------------------------
void CItemBaseDropper::RecomputeConnectionPoints( void )
{
	if ( m_bEnabled )
	{
		CEditorItemBase::RecomputeConnectionPoints();
	}
}
