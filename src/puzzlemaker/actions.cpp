//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Undo/redo editor action classes
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "actions.h"
#include "datamodel.h"
#include "editoritemfactory.h"
#include "editoritemconnection.h"
#include "editoritemconnectionantline.h"
#include "itemcatapult.h"
#include "mainwindow.h"
#include "viewport.h"

//-----------------------------------------------------------------------------
// CAddObject
//-----------------------------------------------------------------------------
CAddObject::CAddObject( bool bAddObject, const QString &strItemType, const IntVector3D &ivPos, const IntVector3D &ivAngles )
	: m_strItemType( strItemType )
	, m_ivPos( ivPos )
	, m_ivAngles( ivAngles )
	, m_pItem( NULL )
	, m_bAddObject( bAddObject )
{
}

CAddObject::CAddObject( bool bAddObject, CEditorItemBase *pItem )
	: m_pItem( NULL )
	, m_bAddObject( bAddObject )
{
	if ( pItem )
	{
		m_pItem = pItem;
		m_strItemType = m_pItem->m_pItemData->m_strType;
		m_ivPos = m_pItem->GetVoxelPos();
		m_ivAngles = m_pItem->GetAngles();
	}
}

CAddObject::~CAddObject( void )
{
}

void CAddObject::DeleteDeletedData( void )
{
	if ( m_pItem && m_pItem->IsMarkedAsDeleted() )
	{
		g_ItemManager.DeleteItem( m_pItem, true );
		m_pItem = NULL;
	}
}

void CAddObject::Do( void )
{
	if ( m_bAddObject )
	{
		AddObject();
	}
	else
	{
		RemoveObject();
	}

	g_TestChamber.AntLineNeedsUpdate();
}

void CAddObject::Undo( void )
{
	if ( m_bAddObject )
	{
		RemoveObject();
	}
	else
	{
		AddObject();
	}

	g_TestChamber.AntLineNeedsUpdate();
}

void CAddObject::AddObject( void )
{
	if ( m_pItem )
	{
		g_ItemManager.MarkItemNotDeleted( m_pItem );
	}
	else
	{
		const IntVector3D &ivChamberSize = g_TestChamber.GetChamberSize();
		IntVector3D ivChamberMidpoint( ivChamberSize.x() / 2, ivChamberSize.y() / 2, ivChamberSize.z() / 2 );

		if ( m_ivPos == IntVector3D( -1, -1, -1 ) )
		{
			m_pItem = g_ItemManager.CreateItem( m_strItemType, ivChamberMidpoint, m_ivAngles );
		}

		if ( g_TestChamber.IsPositionInBound( m_ivPos ) )
		{
			m_pItem = g_ItemManager.CreateItem( m_strItemType, m_ivPos, m_ivAngles );
		}
	}
}

void CAddObject::RemoveObject( void )
{
	if ( m_pItem )
	{
		g_ItemManager.MarkItemDeleted( m_pItem );
	}
}

bool CAddObject::SubstantialAction( void ) const
{
	return ( m_bAddObject || !m_pItem->IsMarkedAsDeleted() );
}

//-----------------------------------------------------------------------------
// CMoveObject
//-----------------------------------------------------------------------------
CMoveObject::CMoveObject( CEditorItemBase *pItem, bool bShouldCallOnMove )
	: m_pItem( pItem )
	, m_ivStartingAngles( 0, 0, 0 )
	, m_ivEndingAngles( 0, 0, 0 )
	, m_ivStartingVoxelPosition( 0, 0, 0 )
	, m_vStartingLocalPosition( 0.0f, 0.0f, 0.0f )
	, m_ivEndingVoxelPosition( 0, 0, 0 )
	, m_vEndingLocalPosition( 0.0f, 0.0f, 0.0f )
	, m_bStartInit( false )
	, m_bEndInit( false )
	, m_bShouldCallOnMove( bShouldCallOnMove )
{
	SetStartData();
}

CMoveObject::~CMoveObject( void )
{
}

void CMoveObject::Do( void )
{
	if ( m_pItem )
	{
		m_pItem->SetPos( m_ivEndingVoxelPosition, m_vEndingLocalPosition );
		m_pItem->SetAngles( m_ivEndingAngles );

		if ( m_bShouldCallOnMove )
		{
			m_pItem->OnMoved(
				m_ivStartingVoxelPosition, m_vStartingLocalPosition, m_ivStartingAngles,
				m_ivEndingVoxelPosition, m_vEndingLocalPosition, m_ivEndingAngles );
		}

		g_TestChamber.AntLineNeedsUpdate();
	}
}

QString CMoveObject::GetName( void )
{
	return QString( "CMoveObject: " ) + m_pItem->m_pItemData->m_strType;
}

void CMoveObject::Undo( void )
{
	if ( m_pItem )
	{
		m_pItem->SetPos( m_ivStartingVoxelPosition, m_vStartingLocalPosition );
		m_pItem->SetAngles( m_ivStartingAngles );

		if ( m_bShouldCallOnMove )
		{
			m_pItem->OnMoved(
				m_ivEndingVoxelPosition, m_vEndingLocalPosition, m_ivEndingAngles,
				m_ivStartingVoxelPosition, m_vStartingLocalPosition, m_ivStartingAngles );
		}

		g_TestChamber.AntLineNeedsUpdate();
	}
}

void CMoveObject::SetStartData( void )
{
	if ( m_pItem )
	{
		m_ivStartingVoxelPosition = m_pItem->GetVoxelPos();
		m_vStartingLocalPosition = m_pItem->GetLocalPos();
		m_ivStartingAngles = m_pItem->GetAngles();
		m_bStartInit = true;
	}
}

bool CMoveObject::SetEndData( const IntVector3D &ivEndVoxelPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	if ( !m_pItem )
	{
		return false;
	}

	m_ivEndingVoxelPosition = ivEndVoxelPos;
	m_vEndingLocalPosition = vEndLocalPos;
	m_ivEndingAngles = ivEndAngles;
	m_bEndInit = true;

	if ( !SubstantialAction() )
	{
		if ( m_pBatch )
		{
			m_pBatch->RemoveActionAtIndex( m_nBatchIndex );
		}
		return false;
	}

	return true;
}

bool CMoveObject::SetEndData( void )
{
	return SetEndData( m_pItem->GetVoxelPos(), m_pItem->GetLocalPos(), m_pItem->GetAngles() );
}

bool CMoveObject::SubstantialAction( void ) const
{
	return ( !( m_ivStartingAngles == m_ivEndingAngles ) ||
			 !( m_ivStartingVoxelPosition == m_ivEndingVoxelPosition ) ||
			 !NearEnough( m_vStartingLocalPosition, m_vEndingLocalPosition, 0.01f ) );
}

//-----------------------------------------------------------------------------
// CPlaceConnection
//-----------------------------------------------------------------------------
CPlaceConnection::CPlaceConnection( CEditorItemConnection *pConnection, bool bSetConnection )
	: m_pStartItem( NULL )
	, m_pEndItem( NULL )
	, m_pConnection( pConnection )
	, m_bSetConnection( bSetConnection )
{
	m_pStartItem = m_pConnection->GetSender();
	m_pEndItem = m_pConnection->GetReceiver();
}

CPlaceConnection::~CPlaceConnection( void )
{
}

void CPlaceConnection::DeleteDeletedData( void )
{
	if ( m_pConnection && m_pConnection->IsMarkedAsDeleted() )
	{
		g_ItemManager.DeleteConnection( m_pConnection );
		m_pConnection = NULL;
	}
}

void CPlaceConnection::Do( void )
{
	if ( m_bSetConnection )
	{
		PlaceConnection();
	}
	else
	{
		RemoveConnection();
	}
}

void CPlaceConnection::Undo( void )
{
	if ( m_bSetConnection )
	{
		RemoveConnection();
	}
	else
	{
		PlaceConnection();
	}
}

void CPlaceConnection::PlaceConnection( void )
{
	if ( m_pStartItem && m_pEndItem && m_pConnection )
	{
		g_ItemManager.MarkConnectionNotDeleted( m_pConnection );
	}
}

void CPlaceConnection::RemoveConnection( void )
{
	if ( m_pConnection )
	{
		g_ItemManager.MarkConnectionDeleted( m_pConnection );
	}
}

//-----------------------------------------------------------------------------
// CSetSolid
//-----------------------------------------------------------------------------
CSetSolid::CSetSolid( bool bSetSolid, const IntVector3D &ivPos )
	: m_bSetSolid( bSetSolid )
	, m_ivPos( ivPos )
{
}

CSetSolid::~CSetSolid( void )
{
}

void CSetSolid::Do( void )
{
	g_TestChamber.SetSolid( m_ivPos, m_bSetSolid );
	g_ItemManager.WorldChanged();
}

void CSetSolid::Undo( void )
{
	g_TestChamber.SetSolid( m_ivPos, !m_bSetSolid );
	g_ItemManager.WorldChanged();
}

//-----------------------------------------------------------------------------
// CSetPortalable
//-----------------------------------------------------------------------------
CSetPortalable::CSetPortalable( bool bPortalable, const IntVector3D &ivPos, Orientation_t nSide )
	: m_bPortalable( bPortalable )
	, m_ivPos( ivPos )
	, m_nSide( nSide )
{
	m_bChange = ( g_TestChamber.IsPortalableSide( m_ivPos, m_nSide ) != bPortalable );
}

CSetPortalable::~CSetPortalable( void )
{
}

void CSetPortalable::Do( void )
{
	g_TestChamber.SetPortalable( m_ivPos, m_nSide, m_bPortalable );
	CEditorItemBase *pItem = g_ItemManager.GetFirstItemAt( m_ivPos, IntVector3D( 0, 0, 0 ) );
	if ( pItem )
	{
		pItem->OnPortalabilityChanged();
	}
}

void CSetPortalable::Undo( void )
{
	g_TestChamber.SetPortalable( m_ivPos, m_nSide, !m_bPortalable );
	CEditorItemBase *pItem = g_ItemManager.GetFirstItemAt( m_ivPos, IntVector3D( 0, 0, 0 ) );
	if ( pItem )
	{
		pItem->OnPortalabilityChanged();
	}
}

//-----------------------------------------------------------------------------
// CSetChamberSize
//-----------------------------------------------------------------------------
CSetChamberSize::CSetChamberSize( const IntVector3D &ivNewChamberSize )
	: m_ivOffset( ivNewChamberSize - g_TestChamber.GetChamberSize() )
{
}

CSetChamberSize::~CSetChamberSize( void )
{
}

void CSetChamberSize::Do( void )
{
	g_TestChamber.SetChamberSize( g_TestChamber.GetChamberSize() + m_ivOffset );
}

void CSetChamberSize::Undo( void )
{
	g_TestChamber.SetChamberSize( g_TestChamber.GetChamberSize() - m_ivOffset );
}

//-----------------------------------------------------------------------------
// CSelectItem
//-----------------------------------------------------------------------------
CSelectItem::CSelectItem( CEditorItemBase *pItem, SelectState_t toState )
	: m_pItem( pItem )
{
	if ( pItem )
	{
		m_fromSelectState = pItem->GetSelectState();
		m_toSelectState = toState;
	}
}

CSelectItem::~CSelectItem( void )
{
}

void CSelectItem::Do( void )
{
	if ( m_pItem )
	{
		m_pItem->SetSelectState( m_toSelectState );
		if ( m_toSelectState == SELECT_STATE_SOLE_SELECTION )
		{
			g_ItemManager.m_pSelectedItem = m_pItem;
		}
		else if ( m_fromSelectState == SELECT_STATE_SOLE_SELECTION )
		{
			g_ItemManager.m_pSelectedItem = NULL;
		}
	}
}

void CSelectItem::Undo( void )
{
	if ( m_pItem )
	{
		m_pItem->SetSelectState( m_fromSelectState );
		if ( m_fromSelectState == SELECT_STATE_SOLE_SELECTION )
		{
			g_ItemManager.m_pSelectedItem = m_pItem;
		}
		else if ( m_toSelectState == SELECT_STATE_SOLE_SELECTION )
		{
			g_ItemManager.m_pSelectedItem = NULL;
		}
	}
}

bool CSelectItem::SubstantialAction( void ) const
{
	return ( m_fromSelectState != m_toSelectState && m_pItem != NULL );
}

//-----------------------------------------------------------------------------
// CMoveCarat
//-----------------------------------------------------------------------------
CMoveCarat::CMoveCarat( const CaratData_t &startFrom, const CaratData_t &currentFrom, const CaratData_t &startTo, const CaratData_t &currentTo )
	: m_startFrom( startFrom )
	, m_currentFrom( currentFrom )
	, m_startTo( startTo )
	, m_currentTo( currentTo )
{
}

CMoveCarat::~CMoveCarat( void )
{
}

void CMoveCarat::Do( void )
{
	g_TestChamber.m_carat.SetStartCarat( m_startTo );
	g_TestChamber.m_carat.SetCurrentCarat( m_currentTo );
}

void CMoveCarat::Undo( void )
{
	g_TestChamber.m_carat.SetStartCarat( m_startFrom );
	g_TestChamber.m_carat.SetCurrentCarat( m_currentFrom );
}

bool CMoveCarat::SubstantialAction( void ) const
{
	return ( !( m_startFrom == m_startTo ) || !( m_currentFrom == m_currentTo ) );
}

//-----------------------------------------------------------------------------
// CMoveCamera
//-----------------------------------------------------------------------------
CMoveCamera::CMoveCamera( const QVector3D &vFrom, const QVector3D &vTo )
	: m_vFrom( vFrom )
	, m_vTo( vTo )
{
}

CMoveCamera::~CMoveCamera( void )
{
}

void CMoveCamera::Do( void )
{
	GetMainWindow()->GetViewport()->GetMainCamera()->MovePivot( m_vTo );
}

void CMoveCamera::Undo( void )
{
	GetMainWindow()->GetViewport()->GetMainCamera()->MovePivot( m_vFrom );
}

bool CMoveCamera::SubstantialAction( void ) const
{
	return !NearEnough( m_vFrom, m_vTo, 0.01f );
}

//-----------------------------------------------------------------------------
// CSetItemProperty
//-----------------------------------------------------------------------------
CSetItemProperty::CSetItemProperty( CEditorItemBase *pItem, ItemPropertyType_t type, QString strValueTo )
	: m_pItem( pItem )
	, m_type( type )
	, m_strValueFrom( pItem->GetPropertyValue( type ) )
	, m_strValueTo( strValueTo )
{
}

CSetItemProperty::~CSetItemProperty( void )
{
}

void CSetItemProperty::Do( void )
{
	m_pItem->SetPropertyValue( m_type, m_strValueTo, true );
}

void CSetItemProperty::Undo( void )
{
	m_pItem->SetPropertyValue( m_type, m_strValueFrom, true );
}

bool CSetItemProperty::SubstantialAction( void ) const
{
	return !( m_strValueFrom == m_strValueTo );
}

//-----------------------------------------------------------------------------
// CTransmuteItem
//-----------------------------------------------------------------------------
CTransmuteItem::CTransmuteItem( CEditorItemBase *pItem, QString strTransmuteTo )
	: m_pItem( pItem )
	, m_strTransmuteFrom( pItem->m_pItemData->m_strType )
	, m_strTransmuteTo( strTransmuteTo )
{
}

CTransmuteItem::~CTransmuteItem( void )
{
}

void CTransmuteItem::Do( void )
{
	g_ItemManager.Transmute( m_pItem, m_strTransmuteTo );
}

void CTransmuteItem::Undo( void )
{
	g_ItemManager.Transmute( m_pItem, m_strTransmuteFrom );
}

bool CTransmuteItem::SubstantialAction( void ) const
{
	return !( m_strTransmuteFrom == m_strTransmuteTo );
}

//-----------------------------------------------------------------------------
// CSetConfig
//-----------------------------------------------------------------------------
CSetConfig::CSetConfig( CEditorItemBase *pItem, int nNewConfig )
	: m_pItem( pItem )
	, m_nOldConfig( pItem->GetConfig() )
	, m_nNewConfig( nNewConfig )
{
}

CSetConfig::~CSetConfig( void )
{
}

void CSetConfig::Do( void )
{
	m_pItem->SetConfigAction( m_nNewConfig );
}

void CSetConfig::Undo( void )
{
	m_pItem->SetConfigAction( m_nOldConfig );
}

bool CSetConfig::SubstantialAction( void ) const
{
	return ( m_nOldConfig != m_nNewConfig );
}

//-----------------------------------------------------------------------------
// CMoveAntLine
//-----------------------------------------------------------------------------
CMoveAntLine::CMoveAntLine( CEditorItemConnectionAntLine *pConnection, const IntVector3D &ivDirection )
	: m_pConnection( pConnection )
	, m_ivDirection( ivDirection )
{
}

CMoveAntLine::~CMoveAntLine( void )
{
}

void CMoveAntLine::Do( void )
{
	m_pConnection->OnWorldMoved( m_ivDirection );
}

void CMoveAntLine::Undo( void )
{
	m_pConnection->OnWorldMoved( -m_ivDirection );
}

bool CMoveAntLine::SubstantialAction( void ) const
{
	return true;
}

//-----------------------------------------------------------------------------
// CSetConnectionVisibility
//-----------------------------------------------------------------------------
CSetConnectionVisibility::CSetConnectionVisibility( CEditorItemBase *pItem, ConnectionVisibility_t eVisibilityTo )
	: m_pItem( pItem )
	, m_eVisibilityFrom( pItem->GetConnectionVisibility() )
	, m_eVisibilityTo( eVisibilityTo )
{
}

CSetConnectionVisibility::~CSetConnectionVisibility( void )
{
}

void CSetConnectionVisibility::Do( void )
{
	m_pItem->SetConnectionVisibility( m_eVisibilityTo );
	g_TestChamber.AntLineNeedsUpdate();
}

void CSetConnectionVisibility::Undo( void )
{
	m_pItem->SetConnectionVisibility( m_eVisibilityFrom );
	g_TestChamber.AntLineNeedsUpdate();
}

bool CSetConnectionVisibility::SubstantialAction( void ) const
{
	return ( m_eVisibilityFrom != m_eVisibilityTo );
}

//-----------------------------------------------------------------------------
// CAdjustCatapultHeight
//-----------------------------------------------------------------------------
CAdjustCatapultHeight::CAdjustCatapultHeight( CItemCatapult *pCatapult, float flPreviousHeight, float flNewHeight )
	: m_pCatapult( pCatapult )
	, m_flPreviousHeight( flPreviousHeight )
	, m_flNewHeight( flNewHeight )
{
}

CAdjustCatapultHeight::~CAdjustCatapultHeight( void )
{
}

void CAdjustCatapultHeight::Do( void )
{
	m_pCatapult->AdjustCatapultWithHeight( &m_flNewHeight );
}

void CAdjustCatapultHeight::Undo( void )
{
	m_pCatapult->AdjustCatapultWithHeight( &m_flPreviousHeight );
}

bool CAdjustCatapultHeight::SubstantialAction( void ) const
{
	return !NearEnough( m_flPreviousHeight, m_flNewHeight, 0.01f );
}

//-----------------------------------------------------------------------------
// CToggleUIItem
//-----------------------------------------------------------------------------
CToggleUIItem::CToggleUIItem( void ( *pFunc )( CEditorUIPanel * ) )
	: m_pFunc( pFunc )
{
}

CToggleUIItem::~CToggleUIItem( void )
{
}

void CToggleUIItem::Do( void )
{
	if ( m_pFunc )
	{
		m_pFunc( NULL );
	}
}

void CToggleUIItem::Undo( void )
{
	if ( m_pFunc )
	{
		m_pFunc( NULL );
	}
}

//-----------------------------------------------------------------------------
// CBatchActions
//-----------------------------------------------------------------------------
CBatchActions::CBatchActions( ActionType_t batchType )
	: m_bIsSelection( true )
	, m_batchType( batchType )
{
}

CBatchActions::~CBatchActions( void )
{
	while ( !m_vActionBatch.isEmpty() )
	{
		IEditorAction *pCurrentAction = m_vActionBatch.last();
		delete pCurrentAction;
		m_vActionBatch.pop_back();
	}
}

void CBatchActions::Do( void )
{
	int nActionCount = m_vActionBatch.size();
	for ( int i = 0; i < nActionCount; ++i )
	{
		if ( m_vActionBatch[i] )
		{
			m_vActionBatch[i]->Do();
		}
	}
}

void CBatchActions::Undo( void )
{
	int nLastAction = m_vActionBatch.size() - 1;
	for ( int i = nLastAction; i >= 0; --i )
	{
		if ( m_vActionBatch[i] )
		{
			m_vActionBatch[i]->Undo();
		}
	}
}

void CBatchActions::AddAction( IEditorAction *pAction )
{
	m_bIsSelection &= pAction->IsSelection();
	m_vActionBatch.push_back( pAction );
	pAction->SetBatch( this, m_vActionBatch.size() - 1 );
}

IEditorAction *CBatchActions::GetActionAtIndex( int nIndex )
{
	if ( nIndex < 0 || nIndex >= m_vActionBatch.size() )
	{
		return NULL;
	}

	return m_vActionBatch[nIndex];
}

void CBatchActions::RemoveActionAtIndex( int nIndex )
{
	if ( nIndex >= 0 && nIndex < m_vActionBatch.size() )
	{
		IEditorAction *pAction = m_vActionBatch[nIndex];
		delete pAction;
		m_vActionBatch.remove( nIndex );
	}
}

bool CBatchActions::SubstantialAction( void ) const
{
	return !m_vActionBatch.isEmpty();
}
