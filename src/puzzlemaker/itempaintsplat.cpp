//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Gel (paint) splat editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itempaintsplat.h"
#include "itempaintdropper.h"
#include "actionfactory.h"
#include "actions.h"
#include "datamodel.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "itemvmfexport.h"
#include "utils.h"
#include "viewport.h"


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemPaintSplat::CItemPaintSplat( void )
	: m_pDropper( NULL )
	, m_ivPreviousDropperPos( 0, 0, 0 )
	, m_ivPreviousDropperUp( 0, 0, 1 )
{
}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemPaintSplat::~CItemPaintSplat( void )
{
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::Copy( const CEditorItemBase *pOther )
{
	CEditorItemBase::Copy( pOther );

	const CItemPaintSplat *pOtherSplat = static_cast< const CItemPaintSplat * >( pOther );
	m_pDropper->CopyItemData( pOtherSplat->m_pDropper );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::CopyItemData( const CEditorItemBase *pOther )
{
	CEditorItemBase::CopyItemData( pOther );

	m_ivPreviousDropperPos = m_pDropper->GetVoxelPos();
	m_ivPreviousDropperUp = m_pDropper->GetUp();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::CreateSubItems( void )
{
	IntVector3D ivOppositePos;
	IntVector3D ivOppositeAngles;
	g_TestChamber.PieceAcrossFrom( this, &ivOppositePos, COLLIDE_GLASS, false );
	VectorAngles( GetForward(), -GetUp(), ivOppositeAngles );

	m_pDropper = static_cast< CItemPaintDropper * >( g_ItemManager.CreateItem( QString( "ITEM_DROPPER_PAINT" ), ivOppositePos, ivOppositeAngles ) );
	CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( this, m_pDropper, CONNECTION_PAINT_DROPPER, false, true );

	if ( ivOppositePos == GetVoxelPos() )
	{
		g_TestChamber.PieceAcrossFrom( m_pDropper, &ivOppositePos, COLLIDE_GLASS, false );
		SetValidPos( ivOppositePos, GetUp() );
	}

	CAddObject *pAddObject = new CAddObject( true, m_pDropper );
	CPlaceConnection *pPlaceConnection = new CPlaceConnection( pConnection, true );

	CActionFactory::Get()->AddAction( pAddObject );
	CActionFactory::Get()->AddAction( pPlaceConnection );

	m_pDropper->Validate();

	if ( m_ivUp.z() == 0 )
	{
		SetPropertyValue( ITEM_PROPERTY_DROPPER_ENABLED, QString( "0" ), true );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemPaintSplat::IsFullyFormed( void ) const
{
	return ( m_pDropper != NULL );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue )
{
	if ( m_pDropper != NULL && m_pDropper->GetPropertyValue( propertyType ) != strNewValue )
	{
		m_pDropper->SetPropertyValue( propertyType, strNewValue, true );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::OnMoveStart( void )
{
	CEditorItemBase::OnMoveStart();

	if ( m_pDropper != NULL )
	{
		m_ivPreviousDropperPos = m_pDropper->GetVoxelPos();
		m_ivPreviousDropperUp = m_pDropper->GetUp();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	if ( m_pDropper != NULL && m_pDropper->m_bEnabled )
	{
		m_pDropper->RecomputeBlobSpeed();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::SetGroupValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal )
{
	SetValidPos( ivPos, ivNormal );

	if ( m_pDropper != NULL )
	{
		m_pDropper->m_ivPreviousSplatPos = m_ivVoxelPos;
		m_pDropper->m_ivPreviousSplatUp = m_ivUp;
		MoveDropper();
		m_pDropper->Validate();
		m_pDropper->RecomputeBlobSpeed();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::OnMoveEnd( void )
{
	CEditorItemBase::OnMoveEnd();

	if ( m_pDropper != NULL )
	{
		m_ivPreviousDropperPos = m_pDropper->GetVoxelPos();
		m_ivPreviousDropperUp = m_pDropper->GetUp();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::AddOutput( CEditorItemConnection *pOutput )
{
	CEditorItemBase::AddOutput( pOutput );

	if ( pOutput->GetType() == CONNECTION_PAINT_DROPPER )
	{
		m_pDropper = static_cast< CItemPaintDropper * >( pOutput->GetReceiver() );
		m_ivPreviousDropperPos = m_pDropper->GetVoxelPos();
		m_ivPreviousDropperUp = m_pDropper->GetUp();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::OnDeleted( void )
{
	CEditorItemBase::OnDeleted();

	if ( m_pDropper != NULL )
	{
		m_pDropper->m_bEnabled = false;
		m_pDropper->DeleteAllConnectionsOfType( CONNECTION_STANDARD );

		CAddObject *pRemoveObject = new CAddObject( false, m_pDropper );
		CActionFactory::Get()->AddAction( pRemoveObject );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::OnUnDeleted( void )
{
	CEditorItemBase::OnUnDeleted();

	if ( m_pDropper != NULL )
	{
		m_pDropper->m_bEnabled = ( GetPropertyValue( ITEM_PROPERTY_DROPPER_ENABLED ) == "1" );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::OnWorldChanged( void )
{
	CEditorItemBase::OnWorldChanged();

	if ( m_pDropper->m_bEnabled )
	{
		m_pDropper->RecomputeBlobSpeed();
		m_ivPreviousDropperPos = m_pDropper->GetVoxelPos();
		m_ivPreviousDropperUp = m_pDropper->GetUp();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CEditorItemBase *CItemPaintSplat::GetPartner( void )
{
	return m_pDropper;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::RenderOpaque( void )
{
	QColor renderColor = GetRenderColor();
	GetViewport()->DrawDisplayListModel( GetModel( 0 ), renderColor, GetPos(), m_ivAng, RENDER_NAME_MODEL, m_ID );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::OnPreExport( void )
{
	int iPaintType = GetPropertyValue( ITEM_PROPERTY_PAINT_TYPE ).toInt();
	if ( iPaintType > 0 )
	{
		++iPaintType;
	}
	SetPropertyValue( ITEM_PROPERTY_PAINT_EXPORT_TYPE, QString::number( iPaintType ), true );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	if ( !m_pDropper->m_bEnabled )
	{
		VMFInstanceDefault( this, limit, pStrExport, 0 );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::Validate( void )
{
	bool bInvalidPos = g_ItemManager.DoesItemIntersectWithOtherItems( this );
	if ( !bInvalidPos )
	{
		const CEditorItemFactory::OccupiedVoxelVector *embeddedVoxels = GetTransformedCollisionVoxels();
		for ( int i = 0; i < embeddedVoxels->size() && !bInvalidPos; ++i )
		{
			bool bSolid = g_TestChamber.IsSolid( embeddedVoxels->at( i ).m_ivPos );
			bInvalidPos = ( bSolid != embeddedVoxels->at( i ).IsEmbedded() );
		}
	}

	SetInvalidFlag( INVALID_POSITION, bInvalidPos );

	bool bIsInvalid = false;
	if ( m_pDropper != NULL &&
		 m_pDropper->m_bEnabled &&
		 m_ivUp.z() == 0 &&
		 !IsSurfaceInValidWallPaintDropperRange( m_ivVoxelPos, m_ivUp ) )
	{
		bIsInvalid = true;
	}

	SetInvalidFlag( INVALID_POSITION_NOT_ALLIGNED, bIsInvalid );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemPaintSplat::ShouldHighlightValidPlacementSurface( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal )
{
	return IsSurfaceInValidWallPaintDropperRange( ivVoxelPos, ivNormal );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemPaintSplat::IsSurfaceInValidWallPaintDropperRange( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal )
{
	if ( m_pDropper == NULL || !m_pDropper->m_bEnabled || m_ivPreviousDropperUp.z() != 0 )
	{
		return false;
	}

	QVector3D vDropperUp = m_ivPreviousDropperUp.ToQVector3D();
	QVector3D vDropperPos = GetCenterOnPlane( m_ivPreviousDropperPos, m_ivPreviousDropperUp );
	QVector3D vTestPos = GetCenterOnPlane( ivVoxelPos, ivNormal );
	QVector3D vOffset = vTestPos - vDropperPos;

	if ( vOffset.z() >= 0.0f )
	{
		return false;
	}

	if ( QVector3D::dotProduct( vOffset, vDropperUp ) > 1.0f &&
		 QVector3D::dotProduct( vOffset, QVector3D::crossProduct( vDropperUp, QVector3D( 0.0f, 0.0f, 1.0f ) ) ) == 0.0f )
	{
		return true;
	}

	return false;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::MoveDropper( void )
{
	CMoveObject *pMove = new CMoveObject( m_pDropper, false );

	IntVector3D ivVoxelPos;
	IntVector3D ivUp;
	GetPredictedDropperPosition( ivVoxelPos, ivUp );
	m_pDropper->SetValidPos( ivVoxelPos, ivUp );

	pMove->SetEndData();
	CActionFactory::Get()->AddAction( pMove );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::GetPredictedDropperPosition( IntVector3D &ivVoxelPos, IntVector3D &ivUp )
{
	if ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK )
	{
		if ( IsSurfaceInValidWallPaintDropperRange( m_ivVoxelPos, m_ivUp ) )
		{
			ivVoxelPos = m_ivPreviousDropperPos;
			ivUp = m_ivPreviousDropperUp;
		}
		else if ( m_ivUp.z() != 0 )
		{
			g_TestChamber.PieceAcrossFrom( this, &ivVoxelPos, COLLIDE_NOTHING, false );
			ivUp = -m_ivUp;
		}
		else
		{
			ivVoxelPos = m_pDropper->GetVoxelPos();
			ivUp = m_pDropper->GetUp();
		}
	}
	else
	{
		ivVoxelPos = m_pDropper->GetVoxelPos();
		ivUp = m_pDropper->GetUp();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintSplat::RecomputeCollisionVoxels( void )
{
	QVector< CEditorItemFactory::OccupiedVoxel > voxels;
	TransformCollisionVoxelStandard( voxels );

	for ( int i = 0; i < voxels.size(); ++i )
	{
		voxels[i].Init( voxels[i].m_ivPos, COLLIDE_NOTHING, COLLIDE_NOTHING, voxels[i].IsAnchorPoint(), voxels[i].IsEmbedded() );
	}

	SetTransformedCollisionVoxels( voxels );
}
