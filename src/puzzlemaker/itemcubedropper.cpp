//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Cube dropper editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemcubedropper.h"
#include "itemcube.h"
#include "actionfactory.h"
#include "actions.h"
#include "datamodel.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "itemvmfexport.h"
#include "render_utils.h"
#include "utils.h"
#include "viewport.h"


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemCubeDropper::CItemCubeDropper( void )
	: m_pCube( NULL )
	, m_bVisible( true )
{
}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemCubeDropper::~CItemCubeDropper( void )
{
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );

	if ( pInput->GetType() == CONNECTION_BOX_DROPPER )
	{
		m_pCube = static_cast< CItemCube * >( pInput->GetSender() );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemCubeDropper::IsFullyFormed( void ) const
{
	return ( m_pCube != NULL );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue )
{
	bool bRaiseEvent = false;

	switch ( propertyType )
	{
	case ITEM_PROPERTY_DROPPER_ENABLED:
		{
			m_bEnabled = ( strNewValue == "1" );
			if ( m_bEnabled )
			{
				g_ItemManager.EmitSound( SOUND_DROPPER_ENABLED );
			}
			else
			{
				g_ItemManager.EmitSound( SOUND_DROPPER_DISABLED );
			}

			int nSequence = GetSequenceFromAnimation( m_bEnabled ? ANIM_REAPPEAR : ANIM_DISAPPEAR );
			m_animation.SetSequence( nSequence, this, m_bEnabled ? NULL : &CEditorItemBase::AnimationEvent, ANIM_HIDE_AFTER_COMPLETE );

			if ( m_bEnabled )
			{
				m_bVisible = true;
			}

			DeleteAllConnectionsOfType( CONNECTION_STANDARD );
			InvalidateTransforms();
		}
		// fall through
	case ITEM_PROPERTY_CUBE_TYPE:
		bRaiseEvent = true;
		// fall through
	case ITEM_PROPERTY_AUTO_DROP_CUBE:
	case ITEM_PROPERTY_AUTO_RESPAWN_CUBE:
		if ( m_pCube != NULL && m_pCube->GetPropertyValue( propertyType ) != strNewValue )
		{
			m_pCube->SetPropertyValue( propertyType, strNewValue, bRaiseEvent );
		}
		break;

	default:
		break;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::CreateSubItems( void )
{
	IntVector3D ivOppositeAngles( 0, 180, 180 );
	IntVector3D ivOppositePos;
	g_TestChamber.PieceAcrossFrom( this, &ivOppositePos, COLLIDE_NOTHING, false );

	CEditorItemBase *pCube = g_ItemManager.CreateItem( QString( "ITEM_CUBE" ), ivOppositePos, IntVector3D( 0, 0, 0 ) );
	if ( ivOppositePos == GetVoxelPos() )
	{
		g_TestChamber.PieceAcrossFrom( pCube, &ivOppositePos, COLLIDE_EVERYTHING, false );
		SetValidPos( ivOppositePos, GetUp() );
	}

	CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( pCube, this, CONNECTION_BOX_DROPPER, false, true );

	pCube->SetPropertyValue( ITEM_PROPERTY_CUBE_TYPE, GetPropertyValue( ITEM_PROPERTY_CUBE_TYPE ), true );

	CAddObject *pAddObject = new CAddObject( true, pCube );
	CPlaceConnection *pPlaceConnection = new CPlaceConnection( pConnection, true );

	CActionFactory::Get()->AddAction( pAddObject );
	CActionFactory::Get()->AddAction( pPlaceConnection );

	pCube->Validate();

	pCube->SetPropertyValue( ITEM_PROPERTY_AUTO_DROP_CUBE, m_Properties[ITEM_PROPERTY_AUTO_DROP_CUBE], false );
	pCube->SetPropertyValue( ITEM_PROPERTY_AUTO_RESPAWN_CUBE, m_Properties[ITEM_PROPERTY_AUTO_RESPAWN_CUBE], false );
	pCube->SetPropertyValue( ITEM_PROPERTY_DROPPER_ENABLED, m_Properties[ITEM_PROPERTY_DROPPER_ENABLED], true );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::Copy( const CEditorItemBase *pItem )
{
	CEditorItemBase::Copy( pItem );

	const CItemCubeDropper *pOther = static_cast< const CItemCubeDropper * >( pItem );
	m_pCube->CopyItemData( pOther->m_pCube );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::CopyItemData( const CEditorItemBase *pOther )
{
	CEditorItemBase::CopyItemData( pOther );

	const CItemCubeDropper *pOtherDropper = static_cast< const CItemCubeDropper * >( pOther );
	m_bVisible = pOtherDropper->m_bVisible;
	m_bEnabled = pOtherDropper->m_bEnabled;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::SetValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal )
{
	if ( ivNormal == IntVector3D( 0, 0, -1 ) ||
		 GetViewport()->GetMainCamera()->vForward.z() >= 0.0f ||
		 m_selectState != SELECT_STATE_SOLE_SELECTION )
	{
		CEditorItemBase::SetValidPos( ivPos, ivNormal );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::OnMoveStart( void )
{
	CEditorItemBase::OnMoveStart();
	GetViewport()->ForceBackfaceSurfaceRendering( ORIENTATION_Z_NEG );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	if ( m_pCube != NULL )
	{
		IntVector3D ivOpposite;
		g_TestChamber.PieceAcrossFrom( this, &ivOpposite, COLLIDE_EVERYTHING, true );

		CMoveObject *pMove = new CMoveObject( m_pCube, false );
		m_pCube->SetValidPos( ivOpposite, -m_ivUp );
		pMove->SetEndData();
		CActionFactory::Get()->AddAction( pMove );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::OnMoveEnd( void )
{
	CEditorItemBase::OnMoveEnd();
	GetViewport()->ClearForceBackfaceSurfaceRendering();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::CheckValidStartingState( void )
{
	int iInputCount = GetInputCountForType( CONNECTION_STANDARD );
	SetInvalidFlag( INVALID_NO_CONNECTIONS, false );
	if ( iInputCount == 0 )
	{
		bool bAutoRespawn = ( GetPropertyValue( ITEM_PROPERTY_AUTO_RESPAWN_CUBE ) == "1" );
		bool bAutoDropFirst = ( GetPropertyValue( ITEM_PROPERTY_AUTO_DROP_CUBE ) == "1" );
		if ( !bAutoRespawn || !bAutoDropFirst )
		{
			SetInvalidFlag( INVALID_NO_CONNECTIONS, true );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::RenderOpaque( void )
{
	if ( m_bVisible )
	{
		CEditorItemBase::RenderOpaque();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::RenderIcons( void )
{
	if ( m_bVisible )
	{
		CEditorItemBase::RenderIcons();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CEditorItemBase *CItemCubeDropper::GetPartner( void )
{
	return m_pCube;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::LoadExtraData( CKeyValues *pItemKey )
{
	CEditorItemBase::LoadExtraData( pItemKey );

	m_bEnabled = ( GetPropertyValue( ITEM_PROPERTY_DROPPER_ENABLED ) == "1" );
	m_bVisible = m_bEnabled;
	InvalidateTransforms();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::OnPreExport( void )
{
	SetPropertyValue( ITEM_PROPERTY_AUTO_DROP_CUBE, ( GetPropertyValue( ITEM_PROPERTY_AUTO_DROP_CUBE ) == "1" ) ? "0" : "1", false );
	SetPropertyValue( ITEM_PROPERTY_AUTO_RESPAWN_CUBE, ( GetPropertyValue( ITEM_PROPERTY_AUTO_RESPAWN_CUBE ) == "1" ) ? "0" : "1", false );
	SetPropertyValue( ITEM_PROPERTY_DROPPER_FALL_STRAIGHT_DOWN, ( GetPropertyValue( ITEM_PROPERTY_CUBE_TYPE ).toInt() == CUBE_FRANKENTURRET ) ? "0" : "1", false );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	if ( m_bEnabled )
	{
		int nEditorTypeNumber = GetPropertyValue( ITEM_PROPERTY_CUBE_TYPE ).toInt();
		int nInGameExportValue = 0;

		if ( nEditorTypeNumber >= 0 && nEditorTypeNumber <= 3 )
		{
			nInGameExportValue = nEditorTypeNumber;
		}
		else if ( nEditorTypeNumber == CUBE_FRANKENTURRET )
		{
			nInGameExportValue = 6;
		}

		SetPropertyValue( ITEM_PROPERTY_CUBE_TYPE, QString::number( nInGameExportValue ), false );
		VMFInstanceDefault( this, limit, pStrExport, 0 );
		SetPropertyValue( ITEM_PROPERTY_CUBE_TYPE, QString::number( nEditorTypeNumber ), false );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::OnPostExport( void )
{
	SetPropertyValue( ITEM_PROPERTY_AUTO_DROP_CUBE, ( GetPropertyValue( ITEM_PROPERTY_AUTO_DROP_CUBE ) == "1" ) ? "0" : "1", false );
	SetPropertyValue( ITEM_PROPERTY_AUTO_RESPAWN_CUBE, ( GetPropertyValue( ITEM_PROPERTY_AUTO_RESPAWN_CUBE ) == "1" ) ? "0" : "1", false );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::Validate( void )
{
	if ( m_bEnabled )
	{
		CEditorItemBase::Validate();
	}
	else
	{
		m_fInvalidFlags = 0;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCubeDropper::AnimationEvent( AnimationAction_t action )
{
	if ( action == ANIM_HIDE_AFTER_COMPLETE )
	{
		m_bVisible = false;
	}
}
