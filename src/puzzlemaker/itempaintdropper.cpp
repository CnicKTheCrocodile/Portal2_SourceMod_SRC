//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Gel (paint) dropper editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itempaintdropper.h"
#include "itempaintsplat.h"
#include "actionfactory.h"
#include "actions.h"
#include "brushcreation.h"
#include "datamodel.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "exportsolid.h"
#include "itemvmfexport.h"
#include "render_utils.h"
#include "utils.h"
#include "viewport.h"


static const IntVector3D CATAPULT_DIMENSION( 32, 32, 32 );


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemPaintDropper::CItemPaintDropper( void )
	: m_pPaintSplat( NULL )
	, m_pPlacementHelper( NULL )
	, m_bShouldRecomputeSpeed( true )
	, m_flMaxBlobSpeed( 1000.0f )
	, m_flTotalTime( 0.0f )
	, m_ivPreviousSplatPos( 0, 0, 0 )
	, m_ivPreviousSplatUp( 0, 0, 1 )
{
}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemPaintDropper::~CItemPaintDropper( void )
{
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::Copy( const CEditorItemBase *pOther )
{
	CEditorItemBase::Copy( pOther );

	const CItemPaintDropper *pOtherDropper = static_cast< const CItemPaintDropper * >( pOther );
	m_pPaintSplat->CopyItemData( pOtherDropper->m_pPaintSplat );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::CopyItemData( const CEditorItemBase *pOther )
{
	CEditorItemBase::CopyItemData( pOther );

	m_ivPreviousSplatPos = m_pPaintSplat->GetVoxelPos();
	m_ivPreviousSplatUp = m_pPaintSplat->GetUp();

	const CItemPaintDropper *pOtherDropper = static_cast< const CItemPaintDropper * >( pOther );
	m_bEnabled = pOtherDropper->m_bEnabled;
	m_bShouldRecomputeSpeed = pOtherDropper->m_bShouldRecomputeSpeed;
	m_flMaxBlobSpeed = pOtherDropper->m_flMaxBlobSpeed;
	m_flTotalTime = pOtherDropper->m_flTotalTime;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::CreateSubItems( void )
{
	IntVector3D ivOppositePos;
	IntVector3D ivOppositeAngles;
	g_TestChamber.PieceAcrossFrom( this, &ivOppositePos, COLLIDE_GLASS, false );
	VectorAngles( GetForward(), -GetUp(), ivOppositeAngles );

	m_pPaintSplat = static_cast< CItemPaintSplat * >( g_ItemManager.CreateItem( QString( "ITEM_PAINT_SPLAT" ), ivOppositePos, ivOppositeAngles ) );
	CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( m_pPaintSplat, this, CONNECTION_PAINT_DROPPER, false, true );

	CAddObject *pAddObject = new CAddObject( true, m_pPaintSplat );
	CPlaceConnection *pPlaceConnection = new CPlaceConnection( pConnection, true );

	CActionFactory::Get()->AddAction( pAddObject );
	CActionFactory::Get()->AddAction( pPlaceConnection );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );

	if ( pInput->GetType() == CONNECTION_PAINT_DROPPER )
	{
		m_pPaintSplat = static_cast< CItemPaintSplat * >( pInput->GetSender() );
		m_ivPreviousSplatPos = m_pPaintSplat->GetVoxelPos();
		m_ivPreviousSplatUp = m_pPaintSplat->GetUp();
	}
	else if ( pInput->GetType() == CONNECTION_STANDARD &&
			  !bDuringLoad &&
			  GetInputCountForType( CONNECTION_STANDARD ) == 1 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_ENABLED, QString( "0" ) );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemPaintDropper::IsFullyFormed( void ) const
{
	return ( m_pPaintSplat != NULL );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::RemoveInput( CEditorItemConnection *pInput )
{
	CEditorItemBase::RemoveInput( pInput );

	if ( GetInputCountForType( CONNECTION_STANDARD ) == 0 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_ENABLED, QString( "1" ) );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue )
{
	bool bRaiseEvent = false;

	switch ( propertyType )
	{
	case ITEM_PROPERTY_PAINT_TYPE:
		if ( strOldValue != strNewValue )
		{
			m_pPaintSplat->SetPropertyValue( propertyType, strNewValue, true );
		}
		break;

	case ITEM_PROPERTY_DROPPER_ENABLED:
		m_bEnabled = ( strNewValue == "1" );
		bRaiseEvent = true;
		DeleteAllConnectionsOfType( CONNECTION_STANDARD );
		InvalidateTransforms();
		// fall through
	case ITEM_PROPERTY_ALLOW_STREAK_PAINT:
	case ITEM_PROPERTY_PAINT_FLOW_TYPE:
	case ITEM_PROPERTY_START_ENABLED:
		if ( m_pPaintSplat->GetPropertyValue( propertyType ) != strNewValue )
		{
			m_pPaintSplat->SetPropertyValue( propertyType, strNewValue, bRaiseEvent );
		}
		break;

	default:
		break;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::OnMoveStart( void )
{
	CEditorItemBase::OnMoveStart();
	m_ivPreviousSplatPos = m_pPaintSplat->GetVoxelPos();
	m_ivPreviousSplatUp = m_pPaintSplat->GetUp();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	if ( m_bEnabled )
	{
		m_bShouldRecomputeSpeed = true;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::OnWorldChanged( void )
{
	CEditorItemBase::OnWorldChanged();
	m_ivPreviousSplatPos = m_pPaintSplat->GetVoxelPos();
	m_ivPreviousSplatUp = m_pPaintSplat->GetUp();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::SetGroupValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal )
{
	SetValidPos( ivPos, ivNormal );
	m_pPaintSplat->m_ivPreviousDropperPos = m_ivVoxelPos;
	m_pPaintSplat->m_ivPreviousDropperUp = m_ivUp;
	MoveSplat();
	m_pPaintSplat->Validate();
	m_bShouldRecomputeSpeed = true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::OnMoveEnd( void )
{
	CEditorItemBase::OnMoveEnd();
	m_ivPreviousSplatPos = m_pPaintSplat->GetVoxelPos();
	m_ivPreviousSplatUp = m_pPaintSplat->GetUp();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CEditorItemBase *CItemPaintDropper::GetPartner( void )
{
	return m_pPaintSplat;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::RenderOpaque( void )
{
	if ( m_bEnabled )
	{
		QColor renderColor = GetRenderColor();
		int painttype = GetPropertyValue( ITEM_PROPERTY_PAINT_TYPE ).toInt();
		GetViewport()->DrawDisplayListModel( GetModel( painttype ), renderColor, GetPos(), m_ivAng, RENDER_NAME_MODEL, m_ID, m_animation.GetSequence(), m_animation.GetCycle() );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::RenderTranslucent( void )
{
	if ( !GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) || !m_bEnabled )
	{
		return;
	}

	if ( IsValid() )
	{
		int nAlpha = 64;
		if ( GetSelectState() == SELECT_STATE_SOLE_SELECTION ||
			 m_pPaintSplat->GetSelectState() == SELECT_STATE_SOLE_SELECTION )
		{
			nAlpha = 128;
		}

		QColor color( 255, 255, 255, nAlpha );

		if ( m_ivUp.z() == 0 )
		{
			float flMaxSpeed = GetMaxBlobSpeed();
			QVector3D vVelocity = GetUp().ToQVector3D() * ( flMaxSpeed / 128.0f );
			QVector3D vStart = GetCenterOnPlane( m_ivVoxelPos, m_ivUp );
			DrawDottedArc( 21, vStart, vVelocity, m_flTotalTime, color );
		}
		else
		{
			QVector3D vStart = GetCenterOnPlane( m_ivVoxelPos, m_ivUp );
			QVector3D vEnd = GetCenterOnPlane( m_pPaintSplat->GetVoxelPos(), m_pPaintSplat->GetUp() );
			DrawDottedLine( vStart, vEnd, color, color, 2, 10 );
		}
	}
	else
	{
		DrawConnectionLine( this, m_pPaintSplat, ITEM_COLOR_INVALID );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::RenderIcons( void )
{
	if ( m_bEnabled )
	{
		CEditorItemBase::RenderIcons();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::OnPreExport( void )
{
	int iPaintType = GetPropertyValue( ITEM_PROPERTY_PAINT_TYPE ).toInt();
	if ( iPaintType > 0 )
	{
		++iPaintType;
	}
	SetPropertyValue( ITEM_PROPERTY_PAINT_EXPORT_TYPE, QString::number( iPaintType ), true );

	m_pPlacementHelper = g_ItemManager.CreateItem( QString( "ITEM_PLACEMENT_HELPER" ), m_pPaintSplat->GetVoxelPos(), m_pPaintSplat->GetAngles() );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static int GetDropperInstanceID( PaintFlowType_t flowType )
{
	switch ( flowType )
	{
	case PAINT_FLOW_LIGHT:
	case PAINT_FLOW_MEDIUM:
	case PAINT_FLOW_HEAVY:
	case PAINT_FLOW_DRIP:
		return 0;

	case PAINT_FLOW_BOMB:
		return 1;

	default:
		return 0;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int GetNumBlobsPerSecond( PaintFlowType_t flowType )
{
	switch ( flowType )
	{
	case PAINT_FLOW_LIGHT:
		return 5;
	case PAINT_FLOW_MEDIUM:
		return 10;
	case PAINT_FLOW_HEAVY:
		return 20;
	case PAINT_FLOW_DRIP:
		return 1;
	default:
		return 0;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int GetAmbientSoundIndex( PaintFlowType_t flowType )
{
	switch ( flowType )
	{
	case PAINT_FLOW_LIGHT:
	case PAINT_FLOW_MEDIUM:
		return 2;
	case PAINT_FLOW_HEAVY:
		return 3;
	case PAINT_FLOW_DRIP:
		return 1;
	default:
		return 0;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::CreateCatapultTrigger( const QString &strTriggerName, const QString &strLaunchTarget, ExportLimitData_t &limit, QString *pStrExport )
{
	VMFEntityGenericHeader( QString( "info_target" ), strLaunchTarget, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		QVector3D vTargetPos = GetCenterOnPlane( m_pPaintSplat->GetVoxelPos(), m_pPaintSplat->GetUp() ) * 128.0f;
		*pStrExport += VMFQVector3D( QString( "origin" ), vTargetPos, 1 );
		*pStrExport += VMFEntityFooter();
	}

	QVector3D vOrigin = GetCenterOnPlane( GetVoxelPos(), GetUp() ) * 128.0f + GetUp().ToQVector3D() * 48.0f;
	IntVector3D ivCenter = IntVector3D::FromQVector3D( vOrigin );

	VMFEntityGenericHeader( QString( "trigger_catapult" ), strTriggerName, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		QString strSpeed = QString::number( GetBombSpeed() );
		*pStrExport += QString( "\t\"spawnflags\" \"4105\"\n\t\"StartDisabled\" \"0\"\n\t\"Visible\" \"0\"\n\t\"launchTarget\" \"" ) + strLaunchTarget +
					   "\"\n\t\"physicsSpeed\" \"" + strSpeed +
					   "\"\n\t\"playerSpeed\" \"" + strSpeed +
					   "\"\n";
		*pStrExport += VMFIntVector3D( QString( "origin" ), ivCenter, 1 );
	}

	CExportSolid triggerSolid;
	GenerateInvisibleTriggerSolid( ivCenter, GetUp(), GetForward(), CATAPULT_DIMENSION, triggerSolid );
	triggerSolid.Export( limit, pStrExport );

	if ( pStrExport != NULL )
	{
		*pStrExport += "}\n";
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	if ( !m_bEnabled )
	{
		return;
	}

	PaintFlowType_t flowType = (PaintFlowType_t)GetPropertyValue( ITEM_PROPERTY_PAINT_FLOW_TYPE ).toInt();
	int nInstanceID = GetDropperInstanceID( flowType );
	VMFEntityInstanceHeader( this, nInstanceID, m_pItemData->m_strTargetName, GetID(), limit, pStrExport );

	if ( pStrExport != NULL )
	{
		*pStrExport += VMFEntityOrigin( this );
		*pStrExport += VMFEntityAngles( this );
		*pStrExport += VMFEntityProperties( this );

		float flPaintBlobSpeed = GetMaxBlobSpeed();
		if ( flowType != PAINT_FLOW_BOMB )
		{
			float flStreakTime = ( GetPropertyValue( ITEM_PROPERTY_ALLOW_STREAK_PAINT ) == "1" ) ? 0.35f : 0.0f;
			bool bDrip = ( flowType == PAINT_FLOW_DRIP );
			float flSpreadAngle = bDrip ? 0.0f : 8.0f;

			*pStrExport += QString( "\t\"replace04\" \"$max_blob_speed " ) + QString::number( flPaintBlobSpeed ) +
						   "\"\n\t\"replace05\" \"$streak_time " + QString::number( flStreakTime ) +
						   "\"\n\t\"replace06\" \"$blobs_per_second " + QString::number( GetNumBlobsPerSecond( flowType ) ) +
						   "\"\n\t\"replace07\" \"$spread_angle " + QString::number( flSpreadAngle ) +
						   "\"\n\t\"replace08\" \"$render_mode " + QString::number( bDrip ? 1 : 0 ) +
						   "\"\n\t\"replace09\" \"$ambient_sound " + QString::number( GetAmbientSoundIndex( flowType ) ) +
						   "\"\n\t\"replace10\" \"$angled_blobs_per_second " + QString::number( bDrip ? 0 : 3 ) +
						   "\"\n";
		}

		*pStrExport += VMFEntityFooter();
	}

	if ( flowType == PAINT_FLOW_BOMB && GetUp().z() == 0 )
	{
		QString strCatapultName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "-catapult";
		QString strPaintBombTargetName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "-target";
		CreateCatapultTrigger( strCatapultName, strPaintBombTargetName, limit, pStrExport );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::OnPostExport( void )
{
	g_ItemManager.DeleteItem( m_pPlacementHelper, false );
	m_pPlacementHelper = NULL;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::Validate( void )
{
	if ( m_bEnabled )
	{
		CEditorItemBase::Validate();

		if ( m_ivUp.z() != 0 )
		{
			SetInvalidFlag( INVALID_POSITION_NOT_ALLIGNED, m_pPaintSplat->GetUp().z() == 0 );
		}
		else
		{
			bool bNotAligned = !IsValidSurfaceForWallPaintDropper( m_ivVoxelPos, m_ivUp );
			SetInvalidFlag( INVALID_POSITION_NOT_ALLIGNED, bNotAligned );
		}

		bool bFloodDropper = ( m_ivUp.z() == 1 ) || GetInvalidFlag( INVALID_POSITION );
		SetInvalidFlag( INVALID_POSITION, bFloodDropper );
	}
	else
	{
		m_fInvalidFlags = 0;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemPaintDropper::ShouldHighlightValidPlacementSurface( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal )
{
	return IsValidSurfaceForWallPaintDropper( ivVoxelPos, ivNormal );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::RecomputeBlobSpeed( void )
{
	if ( m_pPaintSplat != NULL && m_pPaintSplat->IsValid() && IsValid() )
	{
		QVector3D vStart = GetCenterOnPlane( GetVoxelPos(), GetUp() );
		IntVector3D ivSplatVoxelPos;
		IntVector3D ivSplatUp;
		GetPredictedPaintSplat( ivSplatVoxelPos, ivSplatUp, m_ivUp.z() == 0 );
		QVector3D vEnd = GetCenterOnPlane( ivSplatVoxelPos, ivSplatUp );

		vStart = vStart * 128.0f + GetUp().ToQVector3D() * 48.0f;
		vEnd *= 128.0f;

		float flVerticalDist = vEnd.z() - vStart.z();
		float flTotalTime = sqrtf( ( -2.0f * flVerticalDist ) / 600.0f );

		QVector3D vHorizontalEnd( vEnd.x(), vEnd.y(), vStart.z() );
		QVector3D vHorizontalDist = vHorizontalEnd - vStart;
		m_flMaxBlobSpeed = vHorizontalDist.length() / flTotalTime;
		m_flTotalTime = flTotalTime;
	}
	else
	{
		m_flTotalTime = 1.0f;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
float CItemPaintDropper::GetMaxBlobSpeed( void )
{
	if ( m_bShouldRecomputeSpeed )
	{
		RecomputeBlobSpeed();
		m_bShouldRecomputeSpeed = false;
	}

	return m_flMaxBlobSpeed;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
float CItemPaintDropper::GetBombSpeed( void )
{
	QVector3D vStart = GetCenterOnPlane( GetVoxelPos(), GetUp() ) * 128.0f + GetUp().ToQVector3D() * 48.0f;
	QVector3D vEnd = GetCenterOnPlane( m_pPaintSplat->GetVoxelPos(), m_pPaintSplat->GetUp() ) * 128.0f;
	QVector3D vDistance = vEnd - vStart;
	return vDistance.length() / sqrtf( ( vDistance.z() * -2.0f ) / 300.0f );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemPaintDropper::IsValidSurfaceForWallPaintDropper( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal )
{
	if ( ivNormal.z() != 0 )
	{
		return false;
	}

	QVector3D vTestUp = ivNormal.ToQVector3D();
	QVector3D vTestPos = GetCenterOnPlane( ivVoxelPos, ivNormal );

	IntVector3D ivSplatVoxelPos;
	IntVector3D ivSplatUp;
	GetPredictedPaintSplat( ivSplatVoxelPos, ivSplatUp, true );
	QVector3D vSplatPos = GetCenterOnPlane( ivSplatVoxelPos, ivSplatUp );

	QVector3D vOffset = vSplatPos - vTestPos;
	if ( vOffset.z() < 0.0f &&
		 QVector3D::dotProduct( vOffset, vTestUp ) > 1.0f &&
		 QVector3D::dotProduct( vOffset, QVector3D::crossProduct( vTestUp, QVector3D( 0.0f, 0.0f, 1.0f ) ) ) == 0.0f )
	{
		const QVector< CollisionEntry_t > *vCollisions = g_TestChamber.GetVoxelExtraData( ivVoxelPos - ivNormal ).GetCollisionEntries();
		if ( vCollisions != NULL )
		{
			for ( int i = 0; i < vCollisions->size(); ++i )
			{
				if ( vCollisions->at( i ).m_pVox->IsEmbedded() && vCollisions->at( i ).m_pItem != this )
				{
					return false;
				}
			}
		}

		return true;
	}

	return false;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::MoveSplat( void )
{
	CMoveObject *pMove = new CMoveObject( m_pPaintSplat, false );

	IntVector3D ivVoxelPos;
	IntVector3D ivUp;
	GetPredictedPaintSplat( ivVoxelPos, ivUp, m_ivUp.z() == 0 );
	m_pPaintSplat->SetValidPos( ivVoxelPos, ivUp );

	pMove->SetEndData();
	CActionFactory::Get()->AddAction( pMove );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::GetPredictedPaintSplat( IntVector3D &ivVoxelPos, IntVector3D &ivUp, bool bWallDropper )
{
	if ( g_nOpState == VWPT_PRESS_PIECE )
	{
		if ( bWallDropper )
		{
			if ( m_ivPreviousSplatUp.z() != -1 )
			{
				ivVoxelPos = m_ivPreviousSplatPos;
				ivUp = m_ivPreviousSplatUp;
				return;
			}

			g_TestChamber.PieceAcrossFrom( NULL, m_ivPreviousSplatPos, m_ivPreviousSplatUp, &ivVoxelPos, COLLIDE_NOTHING, false );
			ivUp = -m_ivPreviousSplatUp;
		}
		else
		{
			g_TestChamber.PieceAcrossFrom( this, &ivVoxelPos, COLLIDE_NOTHING, false );
			ivUp = -m_ivUp;
		}
	}
	else
	{
		ivVoxelPos = m_pPaintSplat->GetVoxelPos();
		ivUp = m_pPaintSplat->GetUp();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPaintDropper::LoadExtraData( CKeyValues *pItemKey )
{
	CEditorItemBase::LoadExtraData( pItemKey );

	m_bEnabled = ( GetPropertyValue( ITEM_PROPERTY_DROPPER_ENABLED ) == "1" );
	InvalidateTransforms();
}
