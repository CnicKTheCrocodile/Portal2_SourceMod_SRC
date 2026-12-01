//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Aerial Faith Plate (catapult) landing target editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemcatapulttarget.h"
#include "itemcatapult.h"
#include "editoritemconnection.h"
#include "actionfactory.h"
#include "actions.h"
#include "utils.h"
#include "viewportstate.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemCatapultTarget::CItemCatapultTarget( void )
	: m_pCatapult( NULL )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemCatapultTarget::~CItemCatapultTarget( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Record owning catapult when target connection is added
//-----------------------------------------------------------------------------
void CItemCatapultTarget::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	if ( pInput->GetType() == CONNECTION_CATAPULT_TARGET )
	{
		m_pCatapult = static_cast< CItemCatapult * >( pInput->GetSender() );
	}

	CEditorItemBase::AddInput( pInput, bDuringLoad );
}

//-----------------------------------------------------------------------------
// Purpose: Return whether this target has a paired catapult
//-----------------------------------------------------------------------------
bool CItemCatapultTarget::IsFullyFormed( void ) const
{
	return m_pCatapult != NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Also delete the paired catapult when the target is deleted
//-----------------------------------------------------------------------------
void CItemCatapultTarget::OnDeleted( void )
{
	CEditorItemBase::OnDeleted();

	if ( m_pCatapult )
	{
		CAddObject *pRemoveObject = new CAddObject( false, m_pCatapult );
		CActionFactory::Get()->AddAction( pRemoveObject );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Duplicate the paired catapult and copy its launch height
//-----------------------------------------------------------------------------
void CItemCatapultTarget::CopyItemData( const CEditorItemBase *pOther )
{
	CEditorItemBase::CopyItemData( pOther );

	CreateCatapult();
	m_pCatapult->SetVoxelPos( m_ivVoxelPos );
	m_pCatapult->SetAngles( m_ivAng );
	m_pCatapult->InvalidateTransforms();

	const CItemCatapultTarget *pOtherTarget = static_cast< const CItemCatapultTarget * >( pOther );
	if ( pOtherTarget->m_pCatapult != NULL )
	{
		m_pCatapult->m_flCatapultHeight = pOtherTarget->m_pCatapult->m_flCatapultHeight;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Spawn a new paired catapult item and link it to this target
//-----------------------------------------------------------------------------
void CItemCatapultTarget::CreateCatapult( void )
{
	if ( m_pCatapult != NULL )
	{
		delete m_pCatapult;
	}

	m_pCatapult = static_cast< CItemCatapult * >( g_ItemManager.CreateItem( QString( "ITEM_CATAPULT" ), m_ivVoxelPos, IntVector3D( 0, 0, 0 ) ) );
	CAddObject *pAddObject = new CAddObject( true, m_pCatapult );

	CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( m_pCatapult, this, CONNECTION_CATAPULT_TARGET, false, true );
	CPlaceConnection *pPlaceConnection = new CPlaceConnection( pConnection, true );

	CActionFactory::Get()->AddAction( pAddObject );
	CActionFactory::Get()->AddAction( pPlaceConnection );

	g_ItemManager.SetSelectedItem( m_pCatapult );
	g_nOpState = VWPT_PRESS_PIECE_LOCK;
}

//-----------------------------------------------------------------------------
// Purpose: Snapshot the catapult height before moving the target
//-----------------------------------------------------------------------------
void CItemCatapultTarget::OnMoveStart( void )
{
	CEditorItemBase::OnMoveStart();
	m_pCatapult->m_flPreviousCatapultHeight = m_pCatapult->m_flCatapultHeight;
}

//-----------------------------------------------------------------------------
// Purpose: Recompute the catapult trajectory as the target moves
//-----------------------------------------------------------------------------
void CItemCatapultTarget::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	m_pCatapult->AdjustCatapultWithHeight();
}

//-----------------------------------------------------------------------------
// Purpose: Update vertical alignment state and record height undo action after move
//-----------------------------------------------------------------------------
void CItemCatapultTarget::OnMoveEnd( void )
{
	CEditorItemBase::OnMoveEnd();

	if ( GetUp().z() != 0 &&
		 ( ( GetUp().z() == m_pCatapult->GetUp().z() && GetVoxelPos() == m_pCatapult->GetVoxelPos() ) ||
		   IsSurfaceOppositeToItem( GetVoxelPos(), GetUp(), m_pCatapult ) ) )
	{
		SetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT, QString( "1" ), true );
	}
	else
	{
		SetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT, QString( "0" ), true );
	}

	CAdjustCatapultHeight *pAdjustHeight = new CAdjustCatapultHeight( m_pCatapult, m_pCatapult->m_flPreviousCatapultHeight, m_pCatapult->m_flCatapultHeight );
	CActionFactory::Get()->AddAction( pAdjustHeight );
}

//-----------------------------------------------------------------------------
// Purpose: Synchronize vertical alignment changes back to the paired catapult
//-----------------------------------------------------------------------------
void CItemCatapultTarget::OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue )
{
	if ( propertyType == ITEM_PROPERTY_VERTICAL_ALIGNMENT )
	{
		if ( strNewValue == "1" )
		{
			m_pCatapult->MoveTarget();
		}

		m_pCatapult->SetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT, strNewValue, false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Validate target placement relative to its paired catapult
//-----------------------------------------------------------------------------
void CItemCatapultTarget::Validate( void )
{
	CEditorItemBase::Validate();
	SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, false );

	bool bInvalidPosition = false;
	if ( m_pCatapult->GetUp().z() == -1 )
	{
		if ( !IsSurfaceOppositeToItem( GetVoxelPos(), GetUp(), m_pCatapult ) )
		{
			bInvalidPosition = true;
		}
	}
	SetInvalidFlag( INVALID_POSITION_NOT_ALLIGNED, bInvalidPosition );

	bool bInvalidPos = GetInvalidFlag( INVALID_POSITION );
	if ( GetUp().z() == 0 && GetUp() == m_pCatapult->GetUp() )
	{
		bInvalidPos = true;
	}
	SetInvalidFlag( INVALID_POSITION, bInvalidPos );
}

//-----------------------------------------------------------------------------
// Purpose: Return the paired catapult item
//-----------------------------------------------------------------------------
CEditorItemBase *CItemCatapultTarget::GetPartner( void )
{
	return m_pCatapult;
}

//-----------------------------------------------------------------------------
// Purpose: Export the target instance unless the arc falls short of a ceiling target
//-----------------------------------------------------------------------------
void CItemCatapultTarget::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	bool bVerticalCeiling = ( GetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT ) == "1" ) && ( GetUp().z() == -1 );
	if ( !bVerticalCeiling )
	{
		CEditorItemBase::Export( limit, pStrExport );
		return;
	}

	QVector3D vCatapultPos = GetCenterOnPlane( m_pCatapult->GetVoxelPos(), m_pCatapult->GetUp() );
	QVector3D vTargetPos = GetCenterOnPlane( GetVoxelPos(), GetUp() );
	QVector3D vHandlePos = m_pCatapult->GetCatapultHandlePosition();

	if ( ( vTargetPos.z() - vCatapultPos.z() ) <= ( vHandlePos.z() - vCatapultPos.z() ) )
	{
		CEditorItemBase::Export( limit, pStrExport );
	}
}
