//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Deadly goo editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemgoo.h"
#include "datamodel.h"
#include "viewport.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemGoo::CItemGoo( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemGoo::~CItemGoo( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Flood-fill goo from this item's voxel upon creation
//-----------------------------------------------------------------------------
void CItemGoo::OnCreated( void )
{
	g_TestChamber.FloodFillGoo( GetVoxelPos() );
}

//-----------------------------------------------------------------------------
// Purpose: Re-flood goo whenever a goo item moves
//-----------------------------------------------------------------------------
void CItemGoo::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	Flood( true );
}

//-----------------------------------------------------------------------------
// Purpose: Re-flood goo excluding this item upon deletion
//-----------------------------------------------------------------------------
void CItemGoo::OnDeleted( void )
{
	CEditorItemBase::OnDeleted();
	Flood( false );
}

//-----------------------------------------------------------------------------
// Purpose: Flood-fill goo again if valid when undeleted
//-----------------------------------------------------------------------------
void CItemGoo::OnUnDeleted( void )
{
	if ( IsValid() )
	{
		g_TestChamber.FloodFillGoo( GetVoxelPos() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Validate goo placement (goo is never invalid for being submerged in goo)
//-----------------------------------------------------------------------------
void CItemGoo::Validate( void )
{
	bool bValid = IsValid();
	CEditorItemBase::Validate();
	SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, false );

	if ( bValid != IsValid() )
	{
		Flood( true );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Re-flood goo when chamber geometry changes
//-----------------------------------------------------------------------------
void CItemGoo::OnWorldChanged( void )
{
	CEditorItemBase::OnWorldChanged();
	Flood( true );
}

//-----------------------------------------------------------------------------
// Purpose: Clear all chamber goo and re-flood from all valid goo items
//-----------------------------------------------------------------------------
void CItemGoo::Flood( bool bIncludingThis )
{
	g_TestChamber.ClearAllGoo();

	QVector< CEditorItemBase * > items;
	g_ItemManager.GetItemsOfDataType( QString( "ITEM_GOO" ), items );

	for ( int i = 0; i < items.size(); ++i )
	{
		if ( items[i]->IsValid() && ( bIncludingThis || items[i] != this ) )
		{
			g_TestChamber.FloodFillGoo( items[i]->GetVoxelPos() );
		}
	}

	g_ItemManager.ItemsNeedUpdating();
}

//-----------------------------------------------------------------------------
// Purpose: Render the opaque goo item base model
//-----------------------------------------------------------------------------
void CItemGoo::RenderOpaque( void )
{
	GetViewport()->DrawDisplayListModel( GetModel( 0 ), GetRenderColor(), GetPos(), IntVector3D( 0, 0, 1 ), RENDER_NAME_MODEL, m_ID );
}

//-----------------------------------------------------------------------------
// Purpose: Render the translucent goo decorator model
//-----------------------------------------------------------------------------
void CItemGoo::RenderTranslucent( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		GetViewport()->DrawDisplayListModel( GetModel( 1 ), GetRenderColor(), GetPos(), IntVector3D( 0, 0, 1 ), RENDER_NAME_NO_MOVE_MODEL, m_ID );
	}
}
