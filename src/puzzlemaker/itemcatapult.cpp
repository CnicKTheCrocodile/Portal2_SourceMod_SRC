//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Aerial Faith Plate (catapult) editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemcatapult.h"
#include "itemcatapulttarget.h"
#include "datamodel.h"
#include "viewport.h"
#include "viewportstate.h"
#include "editoritemconnection.h"
#include "actionfactory.h"
#include "actions.h"
#include "brushcreation.h"
#include "exportsolid.h"
#include "itemvmfexport.h"
#include "render_utils.h"
#include "utils.h"

static const IntVector3D CATAPULT_TRIGGER_DIMENSIONS( 16, 48, 8 );

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemCatapult::CItemCatapult( void )
	: m_pTarget( NULL )
	, m_flCatapultHeight( 3.0f )
	, m_flPreviousCatapultHeight( 3.0f )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemCatapult::~CItemCatapult( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Copy catapult height and spawn a paired landing target
//-----------------------------------------------------------------------------
void CItemCatapult::CopyItemData( const CEditorItemBase *pOther )
{
	CEditorItemBase::CopyItemData( pOther );

	const CItemCatapult *pOtherCatapult = static_cast< const CItemCatapult * >( pOther );
	m_flCatapultHeight = pOtherCatapult->m_flCatapultHeight;

	CreateCatapultTarget();

	if ( GetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT ) == "1" )
	{
		MoveTarget();
	}
	else
	{
		m_pTarget->SetVoxelPos( m_ivVoxelPos );
		m_pTarget->SetAngles( m_ivAng );
		m_pTarget->InvalidateTransforms();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Rotate the catapult on its surface to face toward its landing target
//-----------------------------------------------------------------------------
void CItemCatapult::OnUpdate( void )
{
	CEditorItemBase::OnUpdate();

	if ( m_pTarget != NULL )
	{
		const IntVector3D &ivCatPos = GetVoxelPos();
		IntVector3D ivTargetPos = m_pTarget->GetVoxelPos();

		ivTargetPos -= GetUp() * IntVector3D::dotProduct( ivTargetPos, GetUp() );
		ivTargetPos += GetUp() * IntVector3D::dotProduct( ivCatPos, GetUp() );

		if ( ivCatPos != ivTargetPos )
		{
			QVector3D vTargetRelative = ( ivTargetPos - ivCatPos ).ToQVector3D();
			vTargetRelative.normalize();

			float flForwardDot = QVector3D::dotProduct( GetForward().ToQVector3D(), vTargetRelative );
			QVector3D vRight = IntVector3D::crossProduct( GetForward(), GetUp() ).ToQVector3D();
			float flRightAngle = RAD2DEG( acosf( QVector3D::dotProduct( vRight, vTargetRelative ) ) );

			CMoveObject *pMove = new CMoveObject( this, true );

			if ( flRightAngle > 135.0f )
			{
				Rotate( 90 );
			}

			if ( flRightAngle < 45.0f )
			{
				Rotate( -90 );
			}

			if ( flForwardDot > 0.0f )
			{
				Rotate( 180 );
			}

			pMove->SetEndData();
			CActionFactory::Get()->AddAction( pMove );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Also delete the paired target when the catapult is deleted
//-----------------------------------------------------------------------------
void CItemCatapult::OnDeleted( void )
{
	CEditorItemBase::OnDeleted();

	if ( m_pTarget )
	{
		CAddObject *pRemoveObject = new CAddObject( false, m_pTarget );
		CActionFactory::Get()->AddAction( pRemoveObject );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Synchronize vertical alignment changes to the paired target
//-----------------------------------------------------------------------------
void CItemCatapult::OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue )
{
	if ( propertyType == ITEM_PROPERTY_VERTICAL_ALIGNMENT )
	{
		if ( strNewValue == "1" )
		{
			MoveTarget();
		}

		if ( m_pTarget != NULL )
		{
			m_pTarget->SetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT, strNewValue, false );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Validate catapult placement relative to its target
//-----------------------------------------------------------------------------
void CItemCatapult::Validate( void )
{
	CEditorItemBase::Validate();

	if ( m_pTarget != NULL )
	{
		bool bInvalidPosition = false;
		if ( GetUp().z() == -1 )
		{
			if ( !IsSurfaceOppositeToItem( GetVoxelPos(), GetUp(), m_pTarget ) )
			{
				bInvalidPosition = true;
			}
		}
		SetInvalidFlag( INVALID_POSITION_NOT_ALLIGNED, bInvalidPosition );

		bool bInvalidPos = GetInvalidFlag( INVALID_POSITION );
		if ( GetUp().z() == 0 && GetUp() == m_pTarget->GetUp() )
		{
			bInvalidPos = true;
		}
		SetInvalidFlag( INVALID_POSITION, bInvalidPos );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return the paired catapult target item
//-----------------------------------------------------------------------------
CEditorItemBase *CItemCatapult::GetPartner( void )
{
	return m_pTarget;
}

//-----------------------------------------------------------------------------
// Purpose: Render the translucent launch trajectory arc
//-----------------------------------------------------------------------------
void CItemCatapult::RenderTranslucent( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		RenderArc();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render the ghosted launch trajectory arc when obscured
//-----------------------------------------------------------------------------
void CItemCatapult::RenderGhost( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		RenderArc();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Draw the dotted parabolic trajectory or vertical launch line
//-----------------------------------------------------------------------------
void CItemCatapult::RenderArc( void )
{
	if ( m_pTarget == NULL )
	{
		return;
	}

	if ( GetVoxelPos() == m_pTarget->GetVoxelPos() && GetUp() == m_pTarget->GetUp() )
	{
		return;
	}

	CQP2EditorViewport *pViewport = GetViewport();
	bool bEitherSelected = ( GetSelectState() == SELECT_STATE_SOLE_SELECTION || m_pTarget->GetSelectState() == SELECT_STATE_SOLE_SELECTION );

	if ( pViewport->IsGeometryEnabled( GEOMETRY_GHOST ) && !bEitherSelected )
	{
		return;
	}

	if ( GetInvalidFlag( INVALID_POSITION_NOT_ALLIGNED ) )
	{
		DrawConnectionLine( this, m_pTarget, ITEM_COLOR_INVALID );
		return;
	}

	if ( IsSurfaceOppositeToItem( GetVoxelPos(), GetUp(), m_pTarget ) )
	{
		DrawConnectionLine( this, GetCatapultHandlePosition() );
		return;
	}

	QVector3D vecSourcePos = GetCenterOnPlane( GetVoxelPos(), GetUp() );
	QVector3D vecTargetPos = GetCenterOnPlane( m_pTarget->GetVoxelPos(), m_pTarget->GetUp() );

	QString strSpeed = GetPropertyValue( ITEM_PROPERTY_CATAPULT_SPEED );
	float flSpeed = strSpeed.toFloat();

	QVector3D vecDistance = ( vecTargetPos - vecSourcePos ) * 128.0f;
	float flDist = vecDistance.length();
	if ( flDist < 128.0f )
	{
		flDist = 128.0f;
	}

	float flDuration = flDist / flSpeed;
	float flInvDuration = 1.0f / flDuration;

	QVector3D vecVelocity;
	vecVelocity.setX( vecDistance.x() * flInvDuration );
	vecVelocity.setY( vecDistance.y() * flInvDuration );
	vecVelocity.setZ( ( vecDistance.z() * flInvDuration ) + ( flDuration * 300.0f ) );

	QColor color( 255, 255, 255, 75 );
	if ( bEitherSelected )
	{
		color.setAlpha( pViewport->IsGeometryEnabled( GEOMETRY_GHOST ) ? 100 : 255 );
	}

	DrawDottedArc( 21, vecSourcePos, vecVelocity * ( 1.0f / 128.0f ), flDuration, color );
}

//-----------------------------------------------------------------------------
// Purpose: Record the paired target when a target connection is added
//-----------------------------------------------------------------------------
void CItemCatapult::AddOutput( CEditorItemConnection *pOutput )
{
	CEditorItemBase::AddOutput( pOutput );

	if ( pOutput->GetType() == CONNECTION_CATAPULT_TARGET )
	{
		m_pTarget = static_cast< CItemCatapultTarget * >( pOutput->GetReceiver() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Compute physics or player catapult speed for a given apex height
//-----------------------------------------------------------------------------
float CItemCatapult::GetCatapultSpeed( float flHeight, bool bPlayer )
{
	if ( m_pTarget == NULL )
	{
		return 0.0f;
	}

	QVector3D vStart = GetCenterOnPlane( GetVoxelPos(), GetUp() );
	QVector3D vPlayerMagicOffset( 0.0f, 0.0f, bPlayer ? -0.25f : 0.0f );
	QVector3D vEnd = GetCenterOnPlane( m_pTarget->GetVoxelPos(), m_pTarget->GetUp() ) + vPlayerMagicOffset;
	QVector3D vDistance = vEnd - vStart;

	bool bVerticalAlignment = ( GetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT ) == "1" );
	if ( bVerticalAlignment )
	{
		if ( GetUp().z() != 1 )
		{
			flHeight -= ( vStart.z() - vEnd.z() );
		}

		if ( flHeight < 0.0f )
		{
			flHeight = 0.0f;
		}

		float flMagicTimeGravity = bPlayer ? 600.0f : 300.0f;
		float flGameHeight = flHeight * 128.0f;
		return qSqrt( flGameHeight / flMagicTimeGravity ) * 600.0f;
	}
	else
	{
		float flUpwardHeight = flHeight;
		if ( vDistance.z() > 0.0f )
		{
			if ( vDistance.z() > flHeight )
			{
				flUpwardHeight = vDistance.z();
			}
		}
		else
		{
			float flMinHeight = ( vDistance.z() >= 0.0f ) ? 0.5f : 0.0f;
			if ( flMinHeight > flHeight )
			{
				flUpwardHeight = flMinHeight;
			}
		}

		float flGameHeight = flUpwardHeight * 128.0f;
		float flDownwardHeight = flGameHeight - ( vDistance.z() * 128.0f );
		float flArcTime = qSqrt( ( flGameHeight * 2.0f ) / 600.0f ) + qSqrt( ( flDownwardHeight * 2.0f ) / 600.0f );
		float flDist = vDistance.length() * 128.0f;
		return flDist / flArcTime;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Clamp catapult height and update the catapult speed property
//-----------------------------------------------------------------------------
void CItemCatapult::AdjustCatapultWithHeight( float *pflHeight )
{
	if ( m_pTarget == NULL )
	{
		return;
	}

	QVector3D vStart = GetCenterOnPlane( GetVoxelPos(), GetUp() );
	QVector3D vEnd = GetCenterOnPlane( m_pTarget->GetVoxelPos(), m_pTarget->GetUp() );
	QVector3D vDistance = vEnd - vStart;

	float flHeight = ( pflHeight != NULL ) ? *pflHeight : m_flCatapultHeight;

	if ( !NearEnough( vEnd, vStart, 0.01f ) )
	{
		bool bVerticalAlignment = ( GetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT ) == "1" );
		if ( bVerticalAlignment )
		{
			if ( GetUp().z() != 1 )
			{
				float flDownwardHeight = flHeight - ( vStart.z() - vEnd.z() );
				if ( flDownwardHeight < 0.0f )
				{
					flDownwardHeight = 0.0f;
				}

				flHeight = flDownwardHeight;
				m_flCatapultHeight = ( vStart.z() - vEnd.z() ) + flDownwardHeight;
			}
			else
			{
				if ( flHeight < 0.0f )
				{
					flHeight = 0.0f;
				}

				m_flCatapultHeight = flHeight;
			}
		}
		else
		{
			if ( vDistance.z() > 0.0f )
			{
				if ( vDistance.z() > flHeight )
				{
					flHeight = vDistance.z();
				}
			}
			else
			{
				float flMinHeight = ( vDistance.z() >= 0.0f ) ? 0.5f : 0.0f;
				if ( flMinHeight > flHeight )
				{
					flHeight = flMinHeight;
				}
			}

			m_flCatapultHeight = flHeight;
		}

		QString strSpeed = GetPropertyValue( ITEM_PROPERTY_CATAPULT_SPEED );
		strSpeed.setNum( GetCatapultSpeed( flHeight, false ) );
		SetPropertyValue( ITEM_PROPERTY_CATAPULT_SPEED, strSpeed, true );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Compute the 3D position of the catapult's interactive arc height handle
//-----------------------------------------------------------------------------
QVector3D CItemCatapult::GetCatapultHandlePosition( void )
{
	QVector3D vHandlePos = GetCenterOnPlane( GetVoxelPos(), GetUp() );
	if ( m_pTarget == NULL )
	{
		return vHandlePos;
	}

	QVector3D vStart = GetCenterOnPlane( GetVoxelPos(), GetUp() );
	QVector3D vEnd = GetCenterOnPlane( m_pTarget->GetVoxelPos(), m_pTarget->GetUp() );

	if ( IsSurfaceOppositeToItem( GetVoxelPos(), GetUp(), m_pTarget ) )
	{
		vHandlePos = vStart + ( GetUp().ToQVector3D() * m_flCatapultHeight );
	}
	else if ( !NearEnough( vStart, vEnd, 0.01f ) )
	{
		QString strSpeed = GetPropertyValue( ITEM_PROPERTY_CATAPULT_SPEED );
		float flSpeed = strSpeed.toFloat();

		QVector3D vecDistance = ( vEnd - vStart ) * 128.0f;
		float flTotalTime = vecDistance.length() / flSpeed;
		float flInvTotalTime = 1.0f / flTotalTime;

		QVector3D vecVelocity;
		vecVelocity.setX( vecDistance.x() * flInvTotalTime );
		vecVelocity.setY( vecDistance.y() * flInvTotalTime );
		vecVelocity.setZ( ( vecDistance.z() * flInvTotalTime ) + ( flTotalTime * 300.0f ) );

		float flMidPointTime = flTotalTime * 0.5f;
		QVector3D vecMidPoint = ( vStart * 128.0f ) + ( vecVelocity * flMidPointTime );
		vecMidPoint.setZ( vecMidPoint.z() - ( ( flMidPointTime * 300.0f ) * flMidPointTime ) );

		vHandlePos = vecMidPoint * ( 1.0f / 128.0f );
	}

	return vHandlePos;
}

//-----------------------------------------------------------------------------
// Purpose: Solve the parabola apex height from a dragged midpoint handle position
//-----------------------------------------------------------------------------
float CItemCatapult::ComputeCatapultApexHeightFromHandle( const QVector3D &vHandlePos )
{
	if ( m_pTarget == NULL )
	{
		return 0.0f;
	}

	QVector3D vCatapultPos = GetCenterOnPlane( GetVoxelPos(), GetUp() );
	QVector3D vTargetPos = GetCenterOnPlane( m_pTarget->GetVoxelPos(), m_pTarget->GetUp() );

	if ( GetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT ) == "1" )
	{
		return ( vHandlePos.z() - vCatapultPos.z() ) * (float)GetUp().z();
	}

	QVector3D vTargetOnCatapultXYPlane( vTargetPos.x(), vTargetPos.y(), vCatapultPos.z() );
	QVector3D vDistanceOnXYPlane = vTargetOnCatapultXYPlane - vCatapultPos;
	float flDistXY = vDistanceOnXYPlane.length();

	float flYMid = vHandlePos.z() - vCatapultPos.z();
	float flYEnd = vTargetPos.z() - vCatapultPos.z();

	float a = ( ( flYEnd * 2.0f ) - ( flYMid * 4.0f ) ) / ( flDistXY * flDistXY );
	float b = ( ( flYMid * 4.0f ) - flYEnd ) / flDistXY;

	float flXAtApex = -( b / ( a * 2.0f ) );
	flXAtApex = clamp( flXAtApex, 0.0f, flDistXY );

	return ( ( flXAtApex * a ) + b ) * flXAtApex;
}

//-----------------------------------------------------------------------------
// Purpose: Create a paired catapult target and connect it to this catapult
//-----------------------------------------------------------------------------
void CItemCatapult::CreateCatapultTarget( void )
{
	if ( m_pTarget != NULL )
	{
		delete m_pTarget;
	}

	m_pTarget = static_cast< CItemCatapultTarget * >( g_ItemManager.CreateItem( QString( "ITEM_CATAPULT_TARGET" ), m_ivVoxelPos, IntVector3D( 0, 0, 0 ) ) );
	CAddObject *pAddObject = new CAddObject( true, m_pTarget );

	CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( this, m_pTarget, CONNECTION_CATAPULT_TARGET, false, true );
	CPlaceConnection *pPlaceConnection = new CPlaceConnection( pConnection, true );

	CActionFactory::Get()->AddAction( pAddObject );
	CActionFactory::Get()->AddAction( pPlaceConnection );

	if ( GetUp().z() == -1 )
	{
		SetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT, QString( "1" ), true );
	}
	else
	{
		g_ItemManager.SetSelectedItem( m_pTarget );
		g_nOpState = VWPT_PRESS_PIECE_LOCK;
	}

	CAdjustCatapultHeight *pAdjustHeight = new CAdjustCatapultHeight( this, m_flPreviousCatapultHeight, m_flCatapultHeight );
	CActionFactory::Get()->AddAction( pAdjustHeight );
}

//-----------------------------------------------------------------------------
// Purpose: Return whether this catapult has a paired target
//-----------------------------------------------------------------------------
bool CItemCatapult::IsFullyFormed( void ) const
{
	return m_pTarget != NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Snapshot the catapult height before moving
//-----------------------------------------------------------------------------
void CItemCatapult::OnMoveStart( void )
{
	CEditorItemBase::OnMoveStart();
	m_flPreviousCatapultHeight = m_flCatapultHeight;
}

//-----------------------------------------------------------------------------
// Purpose: Keep vertically aligned target in sync and recompute arc while moving
//-----------------------------------------------------------------------------
void CItemCatapult::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	if ( m_pTarget != NULL )
	{
		if ( GetUp().z() != 0 && GetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT ) == "1" )
		{
			MoveTarget();
		}

		AdjustCatapultWithHeight();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Ensure target exists, update vertical alignment, and record height undo
//-----------------------------------------------------------------------------
void CItemCatapult::OnMoveEnd( void )
{
	CEditorItemBase::OnMoveEnd();

	if ( m_pTarget == NULL )
	{
		CreateCatapultTarget();
	}

	if ( GetUp().z() != 0 &&
		 ( ( g_nOpState != VWPT_PRESS_PIECE_LOCK && GetUp().z() == m_pTarget->GetUp().z() && GetVoxelPos() == m_pTarget->GetVoxelPos() ) ||
		   IsSurfaceOppositeToItem( GetVoxelPos(), GetUp(), m_pTarget ) ) )
	{
		SetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT, QString( "1" ), true );
	}
	else
	{
		SetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT, QString( "0" ), true );
	}

	CAdjustCatapultHeight *pAdjustHeight = new CAdjustCatapultHeight( this, m_flPreviousCatapultHeight, m_flCatapultHeight );
	CActionFactory::Get()->AddAction( pAdjustHeight );
}

//-----------------------------------------------------------------------------
// Purpose: Reposition vertically aligned target when chamber geometry changes
//-----------------------------------------------------------------------------
void CItemCatapult::OnWorldChanged( void )
{
	CEditorItemBase::OnWorldChanged();

	if ( GetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT ) == "1" )
	{
		MoveTarget();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Snap the catapult target to the surface directly across from the catapult
//-----------------------------------------------------------------------------
void CItemCatapult::MoveTarget( void )
{
	if ( m_pTarget != NULL )
	{
		IntVector3D ivOpposite;
		g_TestChamber.PieceAcrossFrom( this, &ivOpposite, COLLIDE_NOTHING, false );

		CMoveObject *pMove = new CMoveObject( m_pTarget, false );
		m_pTarget->SetValidPos( ivOpposite, -m_ivUp );
		pMove->SetEndData();
		CActionFactory::Get()->AddAction( pMove );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export catapult instance, info_target, helper trigger, and main trigger
//-----------------------------------------------------------------------------
void CItemCatapult::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	VMFEntityInstanceHeader( this, 0, m_pItemData->m_strTargetName, GetID(), limit, pStrExport );

	if ( pStrExport )
	{
		*pStrExport += VMFEntityOrigin( this );
		*pStrExport += VMFEntityAngles( this );
		*pStrExport += VMFEntityProperties( this );
		*pStrExport += VMFEntityFooter();
	}

	bool bVerticalAlignment = ( GetPropertyValue( ITEM_PROPERTY_VERTICAL_ALIGNMENT ) == "1" );
	QString strLaunchTarget;

	if ( bVerticalAlignment && ( m_flCatapultHeight * 128.0f ) >= 56.0f && GetUp().z() == 1 )
	{
		QString strMagicTriggerName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "-helperTrigger";
		CreateCatapultTriggerHelper( strMagicTriggerName, QString( "" ), limit, pStrExport );
		strLaunchTarget = strMagicTriggerName;
	}
	else
	{
		QString strTargetName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "-target";
		VMFEntityGenericHeader( QString( "info_target" ), strTargetName, limit, pStrExport );

		if ( pStrExport )
		{
			QVector3D vTargetPos;
			if ( bVerticalAlignment && GetUp().z() == 1 )
			{
				vTargetPos = GetCenterOnPlane( GetVoxelPos(), GetUp() ) + ( GetUp().ToQVector3D() * m_flCatapultHeight );
			}
			else
			{
				vTargetPos = GetCenterOnPlane( m_pTarget->GetVoxelPos(), m_pTarget->GetUp() );
			}

			vTargetPos *= 128.0f;
			*pStrExport += VMFQVector3D( QString( "origin" ), vTargetPos, 1 );
			*pStrExport += VMFEntityFooter();
		}

		strLaunchTarget = strTargetName;

		if ( GetUp().z() == -1 )
		{
			QString strMagicTriggerName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "-helperTrigger";
			CreateCatapultTriggerHelper( strMagicTriggerName, strTargetName, limit, pStrExport );
			strLaunchTarget = strMagicTriggerName;
		}
	}

	QString strTriggerTargetName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "-trigger";
	CreateCatapultTriggerTarget( strTriggerTargetName, strLaunchTarget, limit, pStrExport );
}

//-----------------------------------------------------------------------------
// Purpose: Compute remaining vertical speed at the helper trigger height (56 units)
//-----------------------------------------------------------------------------
float ComputeCatapultTriggerHelperSpeed( float flInitialSpeed )
{
	const float a = -300.0f;
	const float b = flInitialSpeed;
	float flTime = ( qSqrt( b * b - 4.0f * ( a * -56.0f ) ) - b ) / ( 2.0f * a );
	return flInitialSpeed - 600.0f * flTime;
}

//-----------------------------------------------------------------------------
// Purpose: Export the secondary elevated helper trigger_catapult brush entity
//-----------------------------------------------------------------------------
void CItemCatapult::CreateCatapultTriggerHelper( const QString &strTriggerName, const QString &strLaunchTarget, ExportLimitData_t &limit, QString *pStrExport )
{
	bool bDirectionalTrigger = ( strLaunchTarget == "" );
	QString strUseExactVelocity = bDirectionalTrigger ? "0" : "1";

	QVector3D vOrigin = ( GetCenterOnPlane( GetVoxelPos(), GetUp() ) * 128.0f ) + ( GetUp().ToQVector3D() * 56.0f );
	IntVector3D ivCenter = IntVector3D::FromQVector3D( vOrigin );

	VMFEntityGenericHeader( QString( "trigger_catapult" ), strTriggerName, limit, pStrExport );

	if ( pStrExport )
	{
		*pStrExport += QString(
			"\t\"spawnflags\" \"4105\"\n"
			"\t\"StartDisabled\" \"1\"\n"
			"\t\"Visible\" \"0\"\n"
			"\t\"useExactVelocity\" \"" ) + strUseExactVelocity + "\"\n";

		if ( bDirectionalTrigger )
		{
			IntVector3D ivAngles;
			VectorAngles( GetUp(), GetForward(), ivAngles );

			*pStrExport += QString( "\t\"launchDirection\" \"" ) +
				QString::number( ivAngles.x() ) + " " +
				QString::number( ivAngles.y() ) + " " +
				QString::number( ivAngles.z() ) + "\"\n";
		}
		else
		{
			*pStrExport += QString( "\t\"launchTarget\" \"" ) + strLaunchTarget + "\"\n\t\"AirCtrlSupressionTime\" \"0\"\n";
		}

		*pStrExport += QString( "\t\"physicsSpeed\" \"" ) + QString::number( GetCatapultSpeed( m_flCatapultHeight, false ) ) +
			"\"\n\t\"playerSpeed\" \"" + QString::number( GetCatapultSpeed( m_flCatapultHeight, true ) ) + "\"\n";

		*pStrExport += VMFIntVector3D( QString( "origin" ), ivCenter, 1 );
		*pStrExport += QString( "\tconnections\n\t{\n\t\t" ) +
			CreateConnectionString( QString( "OnCatapulted" ), strTriggerName, QString( "Disable" ) ) +
			"\n\t}\n";
	}

	CExportSolid triggerSolid;
	GenerateInvisibleTriggerSolid( ivCenter, GetUp(), GetForward(), CATAPULT_TRIGGER_DIMENSIONS, triggerSolid );
	triggerSolid.Export( limit, pStrExport );

	if ( pStrExport )
	{
		*pStrExport += "}\n";
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export the primary trigger_catapult brush entity on the faith plate
//-----------------------------------------------------------------------------
void CItemCatapult::CreateCatapultTriggerTarget( const QString &strTriggerName, const QString &strLaunchTarget, ExportLimitData_t &limit, QString *pStrExport )
{
	bool bMagicTrigger = strLaunchTarget.contains( "Trigger" );

	QVector3D vOrigin = ( GetCenterOnPlane( GetVoxelPos(), GetUp() ) * 128.0f ) + ( GetUp().ToQVector3D() * 4.0f );
	IntVector3D ivCenter = IntVector3D::FromQVector3D( vOrigin );

	VMFEntityGenericHeader( QString( "trigger_catapult" ), strTriggerName, limit, pStrExport );

	if ( pStrExport )
	{
		*pStrExport += QString(
			"\t\"spawnflags\" \"4105\"\n"
			"\t\"StartDisabled\" \"0\"\n"
			"\t\"Visible\" \"0\"\n"
			"\t\"launchTarget\" \"" ) + strLaunchTarget +
			"\"\n\t\"physicsSpeed\" \"" + QString::number( GetCatapultSpeed( m_flCatapultHeight, false ) ) +
			"\"\n\t\"playerSpeed\" \"" + QString::number( GetCatapultSpeed( m_flCatapultHeight, true ) ) + "\"\n";

		if ( !bMagicTrigger )
		{
			*pStrExport += "\t\"AirCtrlSupressionTime\" \"0\"\n";
		}

		*pStrExport += VMFIntVector3D( QString( "origin" ), ivCenter, 1 );
		*pStrExport += "\tconnections\n\t{\n";

		QString strCatapultName = m_pItemData->m_strTargetName + QString::number( GetID() );
		if ( bMagicTrigger )
		{
			*pStrExport += QString( "\t\t" ) + CreateConnectionString( QString( "OnCatapulted" ), strCatapultName, QString( "instance:animate_straightup_relay;Trigger" ) ) + "\n";
			*pStrExport += QString( "\t\t" ) + CreateConnectionString( QString( "OnCatapulted" ), strLaunchTarget, QString( "Enable" ) ) + "\n";
		}
		else
		{
			*pStrExport += QString( "\t\t" ) + CreateConnectionString( QString( "OnCatapulted" ), strCatapultName, QString( "instance:animate_angled_relay;Trigger" ) ) + "\n";
		}

		*pStrExport += "\t}\n";
	}

	CExportSolid triggerSolid;
	GenerateInvisibleTriggerSolid( ivCenter, GetUp(), GetForward(), CATAPULT_TRIGGER_DIMENSIONS, triggerSolid );
	triggerSolid.Export( limit, pStrExport );

	if ( pStrExport )
	{
		*pStrExport += "}\n";
	}
}

//-----------------------------------------------------------------------------
// Purpose: Save custom catapult height to puzzle file
//-----------------------------------------------------------------------------
void CItemCatapult::SaveExtraData( CKeyValues *pItemKey ) const
{
	CEditorItemBase::SaveExtraData( pItemKey );
	pItemKey->SetFloat( "CatapultHeight", m_flCatapultHeight );
}

//-----------------------------------------------------------------------------
// Purpose: Load custom catapult height from puzzle file
//-----------------------------------------------------------------------------
void CItemCatapult::LoadExtraData( CKeyValues *pItemKey )
{
	CEditorItemBase::LoadExtraData( pItemKey );
	m_flCatapultHeight = pItemKey->GetFloat( "CatapultHeight", 3.0f );
}
