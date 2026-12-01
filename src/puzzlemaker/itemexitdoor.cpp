//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Single-player and co-op entrance and exit door editor items
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemexitdoor.h"
#include "actionfactory.h"
#include "actions.h"
#include "antline_texture_manager.h"
#include "datamodel.h"
#include "editoritemconnection.h"
#include "editoritemconnectionantline.h"
#include "editoritemfactory.h"
#include "itemvmfexport.h"
#include "keyvalues_qt.h"
#include "utils.h"
#include "viewport.h"


bool g_bIsDevPreview = false;


//=============================================================================
// CItemBaseDoor
//=============================================================================

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemBaseDoor::CItemBaseDoor( void )
	: m_nInstanceID( -1 )
	, m_pOtherDoor( NULL )
	, m_bEnabled( true )
{
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::OnCreated( void )
{
	GetNewInstanceID();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::LoadExtraData( CKeyValues *pItemKey )
{
	CEditorItemBase::LoadExtraData( pItemKey );

	int nIDFromKeyValue = pItemKey->GetInt( "DoorInstanceID", -1 );
	if ( nIDFromKeyValue != -1 )
	{
		m_nInstanceID = nIDFromKeyValue;
	}

	m_bEnabled = ( pItemKey->GetInt( "Enabled", 1 ) != 0 );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::SaveExtraData( CKeyValues *pItemKey ) const
{
	CEditorItemBase::SaveExtraData( pItemKey );

	pItemKey->SetFloat( "DoorInstanceID", (float)m_nInstanceID );
	pItemKey->SetInt( "Enabled", m_bEnabled ? 1 : 0 );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue )
{
	if ( propertyType == ITEM_PROPERTY_DOOR_IS_COOP )
	{
		m_bEnabled = !m_bEnabled;
		if ( m_pOtherDoor != NULL )
		{
			m_pOtherDoor->m_bEnabled = !m_pOtherDoor->m_bEnabled;
			m_pOtherDoor->m_ivVoxelPos = m_ivVoxelPos;
			m_pOtherDoor->SetAngles( m_ivAng );
			m_pOtherDoor->InvalidateTransforms();
			m_pOtherDoor->InvalidateConnectionPoints();
			TransferConnections();
		}

		InvalidateConnectionPoints();
		InvalidateTransforms();
		g_ItemManager.ItemsNeedUpdating();
		g_ItemManager.ConnectionsNeedUpdating();
		g_TestChamber.AntLineNeedsUpdate();
	}
	else if ( propertyType == ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED )
	{
		if ( m_pOtherDoor != NULL )
		{
			QString strOppositeNewValue( ( strNewValue == "1" ) ? "0" : "1" );
			m_pOtherDoor->SetPropertyValue( ITEM_PROPERTY_START_OPEN, strOppositeNewValue, false );
		}
	}
	else if ( propertyType == ITEM_PROPERTY_START_OPEN )
	{
		if ( m_pOtherDoor != NULL )
		{
			QString strOppositeNewValue( ( strNewValue == "1" ) ? "0" : "1" );
			m_pOtherDoor->SetPropertyValue( ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED, strOppositeNewValue, false );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::GetNewInstanceID( void )
{
	m_nInstanceID = RandomInt( 0, GetNumDoorInstances() - 1 );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemBaseDoor::IsEnabled( void ) const
{
	return m_bEnabled;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	if ( m_bEnabled )
	{
		CEditorItemBase::Export( limit, pStrExport );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::CreateSubItems( void )
{
	if ( m_pOtherDoor == NULL )
	{
		m_pOtherDoor = static_cast< CItemBaseDoor * >( g_ItemManager.CreateItem( QString( GetOtherDoorName() ), m_ivVoxelPos, m_ivAng ) );
		m_pOtherDoor->m_bEnabled = false;
		m_pOtherDoor->m_pOtherDoor = this;
		m_pOtherDoor->InvalidateTransforms();

		CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( this, m_pOtherDoor, CONNECTION_BARRIER_ANCHOR_TO_EXTENT, false, true );
		CPlaceConnection *pPlaceConnection = new CPlaceConnection( pConnection, true );
		CActionFactory::Get()->AddAction( pPlaceConnection );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::AddOutput( CEditorItemConnection *pOutput )
{
	CEditorItemBase::AddOutput( pOutput );

	if ( pOutput->GetType() == CONNECTION_BARRIER_ANCHOR_TO_EXTENT )
	{
		CItemBaseDoor *pOtherDoor = static_cast< CItemBaseDoor * >( pOutput->GetReceiver() );
		m_pOtherDoor = pOtherDoor;
		pOtherDoor->m_pOtherDoor = this;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::RenderOpaque( void )
{
	if ( m_bEnabled )
	{
		CEditorItemBase::RenderOpaque();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::Validate( void )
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
bool CItemBaseDoor::IsFullyFormed( void ) const
{
	return ( m_pOtherDoor != NULL );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::RecomputeCollisionVoxels( void )
{
	if ( m_bEnabled )
	{
		CEditorItemBase::RecomputeCollisionVoxels();
	}
	else
	{
		QVector< CEditorItemFactory::OccupiedVoxel > emptyVoxels;
		SetTransformedCollisionVoxels( emptyVoxels );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::RecomputeConnectionPoints( void )
{
	if ( m_bEnabled )
	{
		CEditorItemBase::RecomputeConnectionPoints();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::TransferConnections( void )
{
	QString strStartingLockedValue = GetPropertyValue( ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED );
	QString strStartingOpenValue = GetPropertyValue( ITEM_PROPERTY_START_OPEN );

	QVector< CEditorItemConnection * > vConnections;
	for ( int i = 0; i < m_Inputs.size(); ++i )
	{
		if ( m_Inputs[i]->GetType() == CONNECTION_STANDARD )
		{
			vConnections.push_back( m_Inputs[i] );
		}
	}

	while ( !vConnections.isEmpty() )
	{
		CEditorItemConnection *pConnection = vConnections.last();
		vConnections.pop_back();
		RemoveInput( pConnection );
		pConnection->SetReceiver( m_pOtherDoor );
		m_pOtherDoor->AddInput( pConnection, false );
	}

	for ( int i = 0; i < m_Outputs.size(); ++i )
	{
		if ( m_Outputs[i]->GetType() == CONNECTION_STANDARD )
		{
			vConnections.push_back( m_Outputs[i] );
		}
	}

	while ( !vConnections.isEmpty() )
	{
		CEditorItemConnection *pConnection = vConnections.last();
		vConnections.pop_back();
		RemoveOutput( pConnection );
		pConnection->SetSender( m_pOtherDoor );
		m_pOtherDoor->AddOutput( pConnection );
	}

	if ( !strStartingLockedValue.isEmpty() )
	{
		m_pOtherDoor->SetPropertyValue( ITEM_PROPERTY_START_OPEN, ( strStartingLockedValue == "0" ) ? "1" : "0", false );
	}
	else if ( !strStartingOpenValue.isEmpty() )
	{
		m_pOtherDoor->SetPropertyValue( ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED, ( strStartingOpenValue == "0" ) ? "1" : "0", false );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemBaseDoor::VMFInstanceElevators( ExportLimitData_t &limit, QString *pStrExport )
{
	int nEntranceElevatorIndex = m_pItemData->m_instances.size() - 3;
	int nExitElevatorIndex = m_pItemData->m_instances.size() - 2;
	int nElevatorTransitionEntsIndex = m_pItemData->m_instances.size() - 1;

	VMFEntityInstanceHeader( this, nEntranceElevatorIndex, QString( "" ), 0, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		QString strNoPlayerStart( g_bIsDevPreview ? "0" : "1" );
		*pStrExport += QString( "\t\"fixup_style\" \"0\"\n\t\"origin\" \"-2000 2000 0\"\n\t\"replace01\" \"$no_player_start " ) + strNoPlayerStart + "\"\n";
		*pStrExport += VMFEntityFooter();
	}

	VMFEntityInstanceHeader( this, nExitElevatorIndex, QString( "" ), 0, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport += "\t\"fixup_style\" \"0\"\n\t\"origin\" \"-2000 -2000 0\"\n";
		*pStrExport += VMFEntityFooter();
	}

	VMFEntityInstanceHeader( this, nElevatorTransitionEntsIndex, QString( "" ), 0, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport += "\t\"fixup_style\" \"0\"\n\t\"replace01\" \"$arrival_video ???\"\n\t\"replace02\" \"$departure_video ???\"\n\t\"origin\" \"-2500 -2500 0\"\n";
		*pStrExport += VMFEntityFooter();
	}
}


//=============================================================================
// CItemExitDoorBase
//=============================================================================

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemExitDoorBase::CItemExitDoorBase( void )
	: m_bStartsOpen( true )
	, m_bInvalidateSignagePoints( true )
{
	m_stickmanPoint.m_nGroupID = -1;
	m_arrowPoint.m_nGroupID = -1;
}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemExitDoorBase::~CItemExitDoorBase( void )
{
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemExitDoorBase::RenderOpaque( void )
{
	if ( !IsEnabled() )
	{
		return;
	}

	QColor renderColor = GetRenderColor();
	int nModel = 0;
	if ( GetPropertyValue( ITEM_PROPERTY_START_OPEN ) == "1" ||
		 GetPropertyValue( ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED ) == "0" )
	{
		nModel = 1;
	}

	GetViewport()->DrawDisplayListModel( GetModel( nModel ), renderColor, GetPos(), m_ivAng + IntVector3D::ApproximateQVector3D_Round( GetFacingOffset() ), RENDER_NAME_MODEL, m_ID, m_animation.GetSequence(), m_animation.GetCycle() );
	DrawExitSignage();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemExitDoorBase::DrawExitSignage( void )
{
	if ( !GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		return;
	}

	FindExitSignagePoints();

	glPushMatrix();
	glEnable( GL_TEXTURE_2D );
	glLoadName( RENDER_NAME_NONE );
	glColor4ub( 255, 255, 255, 255 );

	if ( m_stickmanPoint.m_nGroupID != -1 )
	{
		if ( g_TestChamber.IsValidAntLinePosition( m_stickmanPoint.m_start.m_ivVoxelPos, m_stickmanPoint.m_start.m_planeSide, m_stickmanPoint.m_start.m_vPos ) )
		{
			QVector3D vSurfaceOffset = g_vSurfaceNormals[m_stickmanPoint.m_start.m_planeSide] * 0.02f;
			IntVector3D ivX, ivY;
			GetXYonPlane( m_stickmanPoint.m_start.m_planeSide, ivX, ivY );

			QVector3D vCenter = m_stickmanPoint.m_start.m_vPos + ( m_stickmanPoint.m_start.m_vSignageOffset - m_stickmanPoint.m_start.m_vPos ) * 0.5f;
			QVector3D vRight = ivX.ToQVector3D() * 0.1125f;
			QVector3D vUp = ivY.ToQVector3D() * 0.1125f;

			glBindTexture( GL_TEXTURE_2D, GetAntLineTextureManager()->GetDoorSignageTexture( DOOR_SIGNAGE_STICKMAN ) );
			glBegin( GL_QUADS, 1 );

			glTexCoord2f( 0.0f, 1.0f );
			qglVertex( vCenter - vRight + vUp + vSurfaceOffset );
			glTexCoord2f( 0.0f, 0.0f );
			qglVertex( vCenter - vRight - vUp + vSurfaceOffset );
			glTexCoord2f( 1.0f, 0.0f );
			qglVertex( vCenter + vRight - vUp + vSurfaceOffset );
			glTexCoord2f( 1.0f, 1.0f );
			qglVertex( vCenter + vRight + vUp + vSurfaceOffset );

			glEnd();
		}
	}

	if ( m_arrowPoint.m_nGroupID != -1 )
	{
		if ( g_TestChamber.IsValidAntLinePosition( m_arrowPoint.m_start.m_ivVoxelPos, m_arrowPoint.m_start.m_planeSide, m_arrowPoint.m_start.m_vPos ) )
		{
			QVector3D vSurfaceNormal = g_vSurfaceNormals[m_arrowPoint.m_start.m_planeSide];
			QVector3D vSurfaceOffset = vSurfaceNormal * 0.02f;

			QVector3D vCenter = m_arrowPoint.m_start.m_vPos + ( m_arrowPoint.m_start.m_vSignageOffset - m_arrowPoint.m_start.m_vPos ) * 0.5f;
			QVector3D vUp = ( -m_arrowPoint.m_start.m_ivDir ).ToQVector3D();
			QVector3D vRight = QVector3D::crossProduct( vUp, vSurfaceNormal ) * 0.1125f;
			vUp *= 0.1125f;

			glBindTexture( GL_TEXTURE_2D, GetAntLineTextureManager()->GetDoorSignageTexture( DOOR_SIGNAGE_ARROW ) );
			glBegin( GL_QUADS, 1 );

			glTexCoord2f( 0.0f, 1.0f );
			qglVertex( vCenter - vRight + vUp + vSurfaceOffset );
			glTexCoord2f( 0.0f, 0.0f );
			qglVertex( vCenter - vRight - vUp + vSurfaceOffset );
			glTexCoord2f( 1.0f, 0.0f );
			qglVertex( vCenter + vRight - vUp + vSurfaceOffset );
			glTexCoord2f( 1.0f, 1.0f );
			qglVertex( vCenter + vRight + vUp + vSurfaceOffset );

			glEnd();
		}
	}

	glDisable( GL_TEXTURE_2D );
	glPopMatrix();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemExitDoorBase::FindExitSignagePoints( void )
{
	if ( !m_bInvalidateSignagePoints || !IsConnectionReady() )
	{
		return;
	}

	m_bInvalidateSignagePoints = false;
	m_stickmanPoint.m_nGroupID = -1;
	m_arrowPoint.m_nGroupID = -1;

	QVector< CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t > availablePoints;
	QVector< int > numPointsInGroup;

	const CEditorItemFactory::ItemTransformedOffsetConnectionPriorities_t &priorities = GetTransformedConnectionPriorities();
	for ( int nPriority = 0; nPriority < priorities.size(); ++nPriority )
	{
		const CEditorItemFactory::ItemTransformedOffsetConnectionPointsVector_t &pointVector = priorities[nPriority];
		for ( int nPointIndex = 0; nPointIndex < pointVector.size(); ++nPointIndex )
		{
			if ( !IsConnectionPointAvailable( nPriority, nPointIndex ) )
			{
				continue;
			}

			const CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &point = pointVector[nPointIndex];
			if ( g_ivSurfaceNormals[point.m_start.m_planeSide].z() == 0 &&
				 point.m_pConnectedItem == NULL &&
				 g_TestChamber.IsValidAntLinePosition( point.m_start.m_ivVoxelPos, point.m_start.m_planeSide, point.m_start.m_vPos ) )
			{
				availablePoints.push_back( point );

				if ( numPointsInGroup.size() <= point.m_nGroupID )
				{
					int nStart = numPointsInGroup.size();
					numPointsInGroup.resize( point.m_nGroupID + 1 );
					for ( int i = nStart; i < numPointsInGroup.size(); ++i )
					{
						numPointsInGroup[i] = 0;
					}
				}

				++numPointsInGroup[point.m_nGroupID];
			}
		}
	}

	int nGroup = -1;
	for ( int i = 0; i < numPointsInGroup.size(); ++i )
	{
		if ( numPointsInGroup[i] >= 2 )
		{
			nGroup = i;
			break;
		}
	}

	if ( nGroup != -1 )
	{
		bool bFoundStickman = false;
		bool bFoundArrow = false;
		for ( int i = 0; i < availablePoints.size() && ( !bFoundStickman || !bFoundArrow ); ++i )
		{
			if ( availablePoints[i].m_nGroupID == nGroup )
			{
				if ( !bFoundStickman )
				{
					m_stickmanPoint = availablePoints[i];
					bFoundStickman = true;
				}
				else if ( !bFoundArrow )
				{
					m_arrowPoint = availablePoints[i];
					bFoundArrow = true;
				}
			}
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemExitDoorBase::InvalidateTransforms( void )
{
	CEditorItemBase::InvalidateTransforms();
	m_bInvalidateSignagePoints = true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemExitDoorBase::OnWorldChanged( void )
{
	CEditorItemBase::OnWorldChanged();
	m_bInvalidateSignagePoints = true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemExitDoorBase::ConnectItemToConnectionPoint( CEditorItemBase *pItem, int nPriority, int nPointIndex )
{
	CEditorItemBase::ConnectItemToConnectionPoint( pItem, nPriority, nPointIndex );
	m_bInvalidateSignagePoints = true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemExitDoorBase::IsConnectionReady( void )
{
	for ( int i = 0; i < m_Inputs.size(); ++i )
	{
		if ( m_Inputs[i]->GetType() == CONNECTION_STANDARD &&
			 !static_cast< CEditorItemConnectionAntLine * >( m_Inputs[i] )->IsReady() )
		{
			return false;
		}
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemExitDoorBase::ExportDoorSignage( ExportLimitData_t &limit, QString *pStrExport )
{
	FindExitSignagePoints();

	if ( m_stickmanPoint.m_nGroupID != -1 )
	{
		QVector3D vCenter = m_stickmanPoint.m_start.m_vPos + ( m_stickmanPoint.m_start.m_vSignageOffset - m_stickmanPoint.m_start.m_vPos ) * 0.5f;

		OverlayData_t overlay;
		overlay.m_strTargetName = "exitdoor_stickman";
		overlay.m_strMaterial = GetAntLineTextureManager()->GetDoorSignageMaterial( DOOR_SIGNAGE_STICKMAN );
		overlay.m_ivCenter = IntVector3D( 0, 0, 0 );
		overlay.m_ivDimensions = IntVector3D( 32, 32, 0 );
		overlay.m_nRotation = 0;

		QVector3D vecOrigin = vCenter * 128.0f;
		IntVector3D ivCenter = IntVector3D::ApproximateQVector3D_Round( vecOrigin );

		IntVector3D ivX, ivY;
		GetXYonPlane( m_stickmanPoint.m_start.m_planeSide, ivX, ivY );

		VMFOverlay( overlay, ivCenter, g_ivSurfaceNormals[m_stickmanPoint.m_start.m_planeSide], ivY, QVector2D( 1.0f, 1.0f ), limit, pStrExport );
	}

	if ( m_arrowPoint.m_nGroupID != -1 )
	{
		QVector3D vCenter = m_arrowPoint.m_start.m_vPos + ( m_arrowPoint.m_start.m_vSignageOffset - m_arrowPoint.m_start.m_vPos ) * 0.5f;

		OverlayData_t overlay;
		overlay.m_strTargetName = "exitdoor_arrow";
		overlay.m_strMaterial = GetAntLineTextureManager()->GetDoorSignageMaterial( DOOR_SIGNAGE_ARROW );
		overlay.m_ivCenter = IntVector3D( 0, 0, 0 );
		overlay.m_ivDimensions = IntVector3D( 32, 32, 0 );
		overlay.m_nRotation = 0;

		QVector3D vecOrigin = vCenter * 128.0f;
		IntVector3D ivCenter = IntVector3D::ApproximateQVector3D_Round( vecOrigin );

		VMFOverlay( overlay, ivCenter, g_ivSurfaceNormals[m_arrowPoint.m_start.m_planeSide], -m_arrowPoint.m_start.m_ivDir, QVector2D( 1.0f, 1.0f ), limit, pStrExport );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemExitDoorBase::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	if ( !IsEnabled() || m_pItemData->m_instances.size() == 0 )
	{
		return;
	}

	int nDoorInstanceID = GetInstanceID();
	VMFEntityInstanceHeader( this, nDoorInstanceID, m_pItemData->m_strTargetName, GetID(), limit, pStrExport );

	if ( pStrExport != NULL )
	{
		*pStrExport += VMFEntityOrigin( this );
		*pStrExport += VMFEntityAngles( this );
		if ( GetOutputs().size() == 0 )
		{
			*pStrExport += VMFEntityOutputs( this );
		}
		*pStrExport += VMFEntityProperties( this );

		QString strNoPlayerStart( g_bIsDevPreview ? "0" : "1" );
		*pStrExport += QString( "\t\"replace03\" \"$no_player_start " ) + strNoPlayerStart + "\"\n";
		*pStrExport += VMFEntityFooter();
	}

	ExportDoorSignage( limit, pStrExport );

	int nFrameInstanceID = GetFrameIndex();
	VMFInstance( this, limit, pStrExport, nFrameInstanceID );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CItemExitDoorBase::GetFrameIndex( void ) const
{
	return m_pItemData->m_instances.size() - ( g_TestChamber.IsPortalableSide( GetVoxelPos(), NormalSurface( m_ivUp ) ) ? 2 : 1 );
}


//=============================================================================
// CItemExitDoor
//=============================================================================

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemExitDoor::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );

	if ( !bDuringLoad && GetInputCountForType( CONNECTION_STANDARD ) == 1 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_OPEN, QString( "0" ) );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemExitDoor::RemoveInput( CEditorItemConnection *pInput )
{
	CEditorItemBase::RemoveInput( pInput );

	if ( GetInputCountForType( CONNECTION_STANDARD ) == 0 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_OPEN, QString( "1" ) );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CItemExitDoor::GetNumDoorInstances( void ) const
{
	return m_pItemData->m_instances.size() - 2;
}


//=============================================================================
// CItemCoopExitDoor
//=============================================================================

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCoopExitDoor::DrawExitSignage( void )
{
	if ( !GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		return;
	}

	glPushMatrix();
	glEnable( GL_TEXTURE_2D );
	glLoadName( RENDER_NAME_NONE );
	glColor4ub( 255, 255, 255, 255 );

	QVector3D vSurfaceOffset = m_ivUp.ToQVector3D() * 0.02f;
	IntVector3D ivX, ivY;
	GetXYonPlane( NormalSurface( m_ivUp ), ivX, ivY );

	QVector3D vDoorRight = GetRight().ToQVector3D();
	QVector3D vUp = GetForward().ToQVector3D() * 0.625f;
	QVector3D vRight = vDoorRight * 0.125f;
	QVector3D vCenter = ( m_ivVoxelPos.ToQVector3D() + QVector3D( 0.5f, 0.5f, 0.5f ) - GetUp().ToQVector3D() * 0.5f ) - vRight + vUp;

	vRight = ivX.ToQVector3D() * 0.11875f;
	vUp = ivY.ToQVector3D() * 0.11875f;

	glBindTexture( GL_TEXTURE_2D, GetAntLineTextureManager()->GetDoorSignageTexture( DOOR_SIGNAGE_COOP_ORANGE ) );
	glBegin( GL_QUADS, 1 );

	glTexCoord2f( 0.0f, 1.0f );
	qglVertex( vCenter - vRight + vUp + vSurfaceOffset );
	glTexCoord2f( 0.0f, 0.0f );
	qglVertex( vCenter - vRight - vUp + vSurfaceOffset );
	glTexCoord2f( 1.0f, 0.0f );
	qglVertex( vCenter + vRight - vUp + vSurfaceOffset );
	glTexCoord2f( 1.0f, 1.0f );
	qglVertex( vCenter + vRight + vUp + vSurfaceOffset );

	glEnd();

	vCenter += vDoorRight * 0.25f;

	glBindTexture( GL_TEXTURE_2D, GetAntLineTextureManager()->GetDoorSignageTexture( DOOR_SIGNAGE_COOP_BLUE ) );
	glBegin( GL_QUADS, 1 );

	glTexCoord2f( 0.0f, 1.0f );
	qglVertex( vCenter - vRight + vUp + vSurfaceOffset );
	glTexCoord2f( 0.0f, 0.0f );
	qglVertex( vCenter - vRight - vUp + vSurfaceOffset );
	glTexCoord2f( 1.0f, 0.0f );
	qglVertex( vCenter + vRight - vUp + vSurfaceOffset );
	glTexCoord2f( 1.0f, 1.0f );
	qglVertex( vCenter + vRight + vUp + vSurfaceOffset );

	glEnd();

	glDisable( GL_TEXTURE_2D );
	glPopMatrix();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCoopExitDoor::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );

	if ( !bDuringLoad && GetInputCountForType( CONNECTION_STANDARD ) == 1 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED, QString( "1" ) );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCoopExitDoor::RemoveInput( CEditorItemConnection *pInput )
{
	CEditorItemBase::RemoveInput( pInput );

	if ( GetInputCountForType( CONNECTION_STANDARD ) == 0 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED, QString( "0" ) );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CItemCoopExitDoor::GetNumDoorInstances( void ) const
{
	return m_pItemData->m_instances.size() - 2;
}


//=============================================================================
// CItemEntranceDoor
//=============================================================================

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemEntranceDoor::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	if ( !IsEnabled() || m_pItemData->m_instances.size() == 0 )
	{
		return;
	}

	int nDoorInstanceID = GetInstanceID();
	VMFEntityInstanceHeader( this, nDoorInstanceID, m_pItemData->m_strTargetName, GetID(), limit, pStrExport );

	if ( pStrExport != NULL )
	{
		*pStrExport += VMFEntityOrigin( this );
		*pStrExport += VMFEntityAngles( this );
		if ( GetOutputs().size() == 0 )
		{
			*pStrExport += VMFEntityOutputs( this );
		}
		*pStrExport += VMFEntityProperties( this );

		QString strNoPlayerStart( g_bIsDevPreview ? "0" : "1" );
		*pStrExport += QString( "\t\"replace01\" \"$no_player_start " ) + strNoPlayerStart + "\"\n";
		*pStrExport += VMFEntityFooter();
	}

	int nFrameInstanceID = GetFrameIndex();
	VMFInstance( this, limit, pStrExport, nFrameInstanceID );
	VMFInstanceElevators( limit, pStrExport );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CItemEntranceDoor::GetNumDoorInstances( void ) const
{
	return m_pItemData->m_instances.size() - 5;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CItemEntranceDoor::GetFrameIndex( void ) const
{
	return m_pItemData->m_instances.size() - ( g_TestChamber.IsPortalableSide( GetVoxelPos(), NormalSurface( m_ivUp ) ) ? 2 : 1 ) - 3;
}


//=============================================================================
// CItemCoopEntranceDoor
//=============================================================================

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCoopEntranceDoor::VMFInstanceElevators( ExportLimitData_t &limit, QString *pStrExport )
{
	int nExitElevatorIndex = m_pItemData->m_instances.size() - 2;
	int nElevatorTransitionEntsIndex = m_pItemData->m_instances.size() - 1;

	VMFEntityInstanceHeader( this, nExitElevatorIndex, QString( "" ), 0, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport += "\t\"fixup_style\" \"0\"\n\t\"origin\" \"-2000 -2000 0\"\n";
		*pStrExport += VMFEntityFooter();
	}

	VMFEntityInstanceHeader( this, nElevatorTransitionEntsIndex, QString( "" ), 0, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport += "\t\"fixup_style\" \"0\"\n\t\"replace01\" \"$arrival_video ???\"\n\t\"replace02\" \"$departure_video ???\"\n\t\"origin\" \"-3000 -3000 0\"\n";
		*pStrExport += VMFEntityFooter();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemCoopEntranceDoor::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	if ( IsEnabled() )
	{
		CEditorItemBase::Export( limit, pStrExport );
		VMFInstanceElevators( limit, pStrExport );
	}
}
