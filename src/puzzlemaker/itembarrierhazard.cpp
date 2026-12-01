//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Fizzler / laser field barrier hazard editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itembarrierhazard.h"
#include "itembarrierhazardextent.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "datamodel.h"
#include "viewport.h"
#include "viewportstate.h"
#include "actionfactory.h"
#include "actions.h"
#include "render_utils.h"
#include "brushcreation.h"
#include "exportsolid.h"
#include "itemvmfexport.h"
#include "utils.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemBarrierHazard::CItemBarrierHazard( void )
	: m_nUpDist( 0 )
	, m_nDownDist( 0 )
	, m_bIsMoving( false )
	, m_eHazardType( HAZARD_FIZZLER )
	, m_pUpExtent( NULL )
	, m_pDownExtent( NULL )
{
	m_nConfig = 4;
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemBarrierHazard::~CItemBarrierHazard( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Return canonical positive-direction right vector along hazard span
//-----------------------------------------------------------------------------
IntVector3D CItemBarrierHazard::GetAbsRight( void )
{
	IntVector3D ivRight = GetRight();
	return ( IntVector3D::dotProduct( ivRight, IntVector3D( 1, 1, 1 ) ) > 0 ) ? ivRight : -ivRight;
}

//-----------------------------------------------------------------------------
// Purpose: Copy hazard type and extent distances from another barrier hazard
//-----------------------------------------------------------------------------
void CItemBarrierHazard::CopyItemData( const CEditorItemBase *pOther )
{
	CEditorItemBase::CopyItemData( pOther );

	const CItemBarrierHazard *pOtherHazard = static_cast< const CItemBarrierHazard * >( pOther );
	m_eHazardType = pOtherHazard->m_eHazardType;
	pOtherHazard->UpdateExtentDistances( m_nUpDist, m_nDownDist, pOtherHazard->GetVoxelPos() );
	UpdateExtentPositions( m_nUpDist, m_nDownDist, false );
}

//-----------------------------------------------------------------------------
// Purpose: Create the two opposing extent handle sub-items
//-----------------------------------------------------------------------------
void CItemBarrierHazard::CreateSubItems( void )
{
	IntVector3D ivAngles;

	// Create up extent handle
	{
		CEditorItemBase *pNewItem = g_ItemManager.CreateItem( "ITEM_BARRIER_HAZARD_EXTENT", g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos, IntVector3D( 0, 0, 0 ) );
		m_pUpExtent = static_cast< CItemBarrierHazardExtent * >( pNewItem );
		VectorAngles( GetRight(), m_ivForward, ivAngles );
		m_pUpExtent->SetAngles( ivAngles );

		CAddObject *pAddObject = new CAddObject( true, m_pUpExtent );
		CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( this, m_pUpExtent, CONNECTION_BARRIER_ANCHOR_TO_EXTENT, false, true );
		CPlaceConnection *pPlaceConnection = new CPlaceConnection( pConnection, true );

		CActionFactory::Get()->AddAction( pAddObject );
		CActionFactory::Get()->AddAction( pPlaceConnection );
	}

	// Create down extent handle
	{
		CEditorItemBase *pNewItem = g_ItemManager.CreateItem( "ITEM_BARRIER_HAZARD_EXTENT", g_TestChamber.m_carat.GetCurrentCarat().m_ivVoxelPos, IntVector3D( 0, 0, 0 ) );
		m_pDownExtent = static_cast< CItemBarrierHazardExtent * >( pNewItem );
		VectorAngles( -GetRight(), m_ivForward, ivAngles );
		m_pDownExtent->SetAngles( ivAngles );

		CAddObject *pAddObject = new CAddObject( true, m_pDownExtent );
		CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( this, m_pDownExtent, CONNECTION_BARRIER_ANCHOR_TO_EXTENT, false, true );
		CPlaceConnection *pPlaceConnection = new CPlaceConnection( pConnection, true );

		CActionFactory::Get()->AddAction( pAddObject );
		CActionFactory::Get()->AddAction( pPlaceConnection );
	}

	UpdateExtentPositions( 0, 0, false );
	UpdateExtentDistances( m_nUpDist, m_nDownDist, m_ivVoxelPos );
}

//-----------------------------------------------------------------------------
// Purpose: True once both extent handles are attached
//-----------------------------------------------------------------------------
bool CItemBarrierHazard::IsFullyFormed( void ) const
{
	return ( m_pUpExtent != NULL && m_pDownExtent != NULL );
}

//-----------------------------------------------------------------------------
// Purpose: Initialize hazard type from default properties on creation
//-----------------------------------------------------------------------------
void CItemBarrierHazard::OnCreated( void )
{
	SetHazardType( m_Properties[ITEM_PROPERTY_BARRIER_HAZARD_TYPE] );
}

//-----------------------------------------------------------------------------
// Purpose: Register outgoing extent handle connection
//-----------------------------------------------------------------------------
void CItemBarrierHazard::AddOutput( CEditorItemConnection *pOutput )
{
	CEditorItemBase::AddOutput( pOutput );

	if ( pOutput->GetType() == CONNECTION_BARRIER_ANCHOR_TO_EXTENT )
	{
		CItemBarrierHazardExtent *pReceiver = static_cast< CItemBarrierHazardExtent * >( pOutput->GetReceiver() );
		if ( m_pUpExtent == NULL && IntVector3D::dotProduct( pReceiver->GetForward(), GetAbsRight() ) < 0 )
		{
			m_pUpExtent = pReceiver;
		}
		else if ( m_pDownExtent == NULL )
		{
			m_pDownExtent = pReceiver;
		}

		if ( m_pUpExtent != NULL && m_pDownExtent != NULL )
		{
			UpdateExtentDistances( m_nUpDist, m_nDownDist, m_ivVoxelPos );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Delete both extent handles when hazard is deleted
//-----------------------------------------------------------------------------
void CItemBarrierHazard::OnDeleted( void )
{
	CEditorItemBase::OnDeleted();

	if ( m_pUpExtent != NULL )
	{
		CAddObject *pRemoveObject = new CAddObject( false, m_pUpExtent );
		CActionFactory::Get()->AddAction( pRemoveObject );
	}

	if ( m_pDownExtent != NULL )
	{
		CAddObject *pRemoveObject = new CAddObject( false, m_pDownExtent );
		CActionFactory::Get()->AddAction( pRemoveObject );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Compute distances from ivVoxelPos to the up and down extent handles
//-----------------------------------------------------------------------------
void CItemBarrierHazard::UpdateExtentDistances( int &nUpDist, int &nDownDist, const IntVector3D &ivVoxelPos ) const
{
	IntVector3D ivRight = GetRight();

	if ( m_pUpExtent != NULL && m_pDownExtent != NULL )
	{
		nUpDist = qAbs( IntVector3D::dotProduct( m_pUpExtent->GetVoxelPos() - ivVoxelPos, ivRight ) );
		nDownDist = qAbs( IntVector3D::dotProduct( m_pDownExtent->GetVoxelPos() - ivVoxelPos, ivRight ) );
	}
	else
	{
		nUpDist = 0;
		nDownDist = 0;
	}
}

//-----------------------------------------------------------------------------
// Purpose: True when extent drag handles should be visible
//-----------------------------------------------------------------------------
bool CItemBarrierHazard::ShouldRenderHandles( void )
{
	if ( m_pUpExtent == NULL || m_pDownExtent == NULL )
	{
		return false;
	}

	return ( m_selectState == SELECT_STATE_SOLE_SELECTION ||
			 m_pUpExtent->GetSelectState() == SELECT_STATE_SOLE_SELECTION ||
			 m_pDownExtent->GetSelectState() == SELECT_STATE_SOLE_SELECTION );
}

//-----------------------------------------------------------------------------
// Purpose: Reset StartEnabled to 1 when last input connection is removed
//-----------------------------------------------------------------------------
void CItemBarrierHazard::RemoveInput( CEditorItemConnection *pInput )
{
	CEditorItemBase::RemoveInput( pInput );

	if ( GetInputCount() == 0 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_ENABLED, QString( "1" ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Update extent handle render positions whenever hazard position changes
//-----------------------------------------------------------------------------
void CItemBarrierHazard::SetValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal )
{
	CEditorItemBase::SetValidPos( ivPos, ivNormal );

	if ( m_pUpExtent != NULL )
	{
		m_pUpExtent->UpdateRenderPos();
	}

	if ( m_pDownExtent != NULL )
	{
		m_pDownExtent->UpdateRenderPos();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Preserve extent distances when changing config orientation
//-----------------------------------------------------------------------------
void CItemBarrierHazard::SetConfig( int nConfig )
{
	int nUpDist, nDownDist;
	UpdateExtentDistances( nUpDist, nDownDist, m_ivVoxelPos );
	CEditorItemBase::SetConfig( nConfig );
	UpdateExtentPositions( nUpDist, nDownDist, true );
}

//-----------------------------------------------------------------------------
// Purpose: Cache extent distances when starting a move
//-----------------------------------------------------------------------------
void CItemBarrierHazard::OnMoveStart( void )
{
	CEditorItemBase::OnMoveStart();
	UpdateExtentDistances( m_nUpDist, m_nDownDist, m_ivVoxelPos );
	m_bIsMoving = true;
}

//-----------------------------------------------------------------------------
// Purpose: Reposition extent handles after hazard moves
//-----------------------------------------------------------------------------
void CItemBarrierHazard::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	int nUpDist = m_nUpDist;
	int nDownDist = m_nDownDist;
	if ( !m_bIsMoving )
	{
		UpdateExtentDistances( nUpDist, nDownDist, ivStartPos );
	}

	CEditorItemBase::OnMoved( ivStartPos, vStartLocalPos, ivStartAngles, ivEndPos, vEndLocalPos, ivEndAngles );

	if ( !CActionFactory::Get()->IsUndoingOrRedoing() )
	{
		UpdateExtentPositions( nUpDist, nDownDist, true );
	}

	if ( m_pUpExtent != NULL )
	{
		m_pUpExtent->UpdateRenderPos();
	}

	if ( m_pDownExtent != NULL )
	{
		m_pDownExtent->UpdateRenderPos();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Clear moving state on move end
//-----------------------------------------------------------------------------
void CItemBarrierHazard::OnMoveEnd( void )
{
	CEditorItemBase::OnMoveEnd();
	m_bIsMoving = false;
}

//-----------------------------------------------------------------------------
// Purpose: Orient, place, and clamp both extent handles around the hazard
//-----------------------------------------------------------------------------
void CItemBarrierHazard::UpdateExtentPositions( int nUpDist, int nDownDist, bool bUseActions )
{
	if ( m_pUpExtent == NULL || m_pDownExtent == NULL )
	{
		return;
	}

	IntVector3D ivAngles;
	IntVector3D ivAbsRight = GetAbsRight();

	CMoveObject *pUpMove = NULL;
	CMoveObject *pDownMove = NULL;
	if ( bUseActions )
	{
		pUpMove = new CMoveObject( m_pUpExtent, true );
		pDownMove = new CMoveObject( m_pDownExtent, true );
	}

	VectorAngles( -ivAbsRight, m_ivForward, ivAngles );
	m_pUpExtent->SetAngles( ivAngles );
	m_pUpExtent->SetPos( m_ivVoxelPos - ivAbsRight * nUpDist, QVector3D( 0.0f, 0.0f, 0.0f ) );

	VectorAngles( ivAbsRight, m_ivForward, ivAngles );
	m_pDownExtent->SetAngles( ivAngles );
	m_pDownExtent->SetPos( m_ivVoxelPos + ivAbsRight * nDownDist, QVector3D( 0.0f, 0.0f, 0.0f ) );

	m_pDownExtent->SetValidPos( m_ivVoxelPos + ivAbsRight * nDownDist, IntVector3D( 0, 0, 0 ) );
	m_pUpExtent->SetValidPos( m_ivVoxelPos - ivAbsRight * nUpDist, IntVector3D( 0, 0, 0 ) );

	if ( bUseActions )
	{
		pUpMove->SetEndData();
		pDownMove->SetEndData();
		CActionFactory::Get()->AddAction( pUpMove );
		CActionFactory::Get()->AddAction( pDownMove );
	}

	InvalidateTransforms();
}

//-----------------------------------------------------------------------------
// Purpose: Update cached hazard type enum when property changes
//-----------------------------------------------------------------------------
void CItemBarrierHazard::OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue )
{
	if ( propertyType == ITEM_PROPERTY_BARRIER_HAZARD_TYPE )
	{
		SetHazardType( strNewValue );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Parse hazard type from string property value
//-----------------------------------------------------------------------------
void CItemBarrierHazard::SetHazardType( const QString &strType )
{
	m_eHazardType = (BarrierHazardType_t)strType.toInt();
}

//-----------------------------------------------------------------------------
// Purpose: Restore hazard type after loading serialized item data
//-----------------------------------------------------------------------------
void CItemBarrierHazard::LoadExtraData( CKeyValues *pItemKey )
{
	SetHazardType( m_Properties[ITEM_PROPERTY_BARRIER_HAZARD_TYPE] );
	CEditorItemBase::LoadExtraData( pItemKey );
}

//-----------------------------------------------------------------------------
// Purpose: Validate hazard placement including goo checks on horizontal hazards
//-----------------------------------------------------------------------------
void CItemBarrierHazard::Validate( void )
{
	CEditorItemBase::Validate();

	if ( m_pUpExtent != NULL && m_pDownExtent != NULL && m_ivForward.z() == 0 )
	{
		bool bGoo = GetInvalidFlag( INVALID_SUBMERGED_IN_GOO );
		bGoo = g_TestChamber.IsGoo( m_pUpExtent->GetVoxelPos() ) || bGoo;
		bGoo = g_TestChamber.IsGoo( m_pUpExtent->GetVoxelPos() ) || bGoo;
		SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, bGoo );
	}
}

//-----------------------------------------------------------------------------
// Purpose: True if hazard or either extent handle is the sole selection
//-----------------------------------------------------------------------------
bool CItemBarrierHazard::AnyPartOfBarrierHazardSelected( void ) const
{
	if ( m_selectState == SELECT_STATE_SOLE_SELECTION )
	{
		return true;
	}

	if ( m_pUpExtent != NULL && m_pUpExtent->GetSelectState() == SELECT_STATE_SOLE_SELECTION )
	{
		return true;
	}

	if ( m_pDownExtent != NULL && m_pDownExtent->GetSelectState() == SELECT_STATE_SOLE_SELECTION )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Highlight when hazard or either extent handle is selected
//-----------------------------------------------------------------------------
bool CItemBarrierHazard::ShouldHighlight( void ) const
{
	return AnyPartOfBarrierHazardSelected();
}

//-----------------------------------------------------------------------------
// Purpose: Render ghosted handle lines and hazard planes when selected
//-----------------------------------------------------------------------------
void CItemBarrierHazard::RenderGhost( void )
{
	if ( ShouldRenderHandles() )
	{
		RenderHandleLines( true );
		RenderPlanes( true );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render translucent fizzler / laserfield planes, edge bands, and lines
//-----------------------------------------------------------------------------
void CItemBarrierHazard::RenderPlanes( bool bGhost )
{
	CQP2EditorViewport *pViewport = GetViewport();
	if ( pViewport->IsGeometryEnabled( GEOMETRY_SELECTION ) )
	{
		return;
	}

	bool bEnabled = ( GetPropertyValue( ITEM_PROPERTY_START_ENABLED ) == "1" );
	bool bUpSelected = false;
	bool bDownSelected = false;
	int nDist = 0;

	if ( m_pUpExtent != NULL && m_pDownExtent != NULL )
	{
		nDist = qAbs( IntVector3D::dotProduct( m_pUpExtent->GetVoxelPos() - m_pDownExtent->GetVoxelPos(), GetRight() ) );
		bUpSelected = ( m_pUpExtent->GetSelectState() == SELECT_STATE_SOLE_SELECTION );
		bDownSelected = ( m_pDownExtent->GetSelectState() == SELECT_STATE_SOLE_SELECTION );
	}

	bool bSelectHighlight = ( m_selectState != SELECT_STATE_UNSELECTED || bUpSelected || bDownSelected );

	QColor startColor[2];
	QColor barrierColor;
	QColor bandColor;
	QColor lineColor[2];
	QColor disabledLineColor;

	if ( m_eHazardType == HAZARD_FIZZLER )
	{
		startColor[0] = QColor( 58, 141, 204, 0 );
		startColor[1] = QColor( 58, 141, 204, 180 );
		bandColor = QColor( 58, 164, 240, 75 );
		lineColor[0] = QColor( 193, 240, 255, 60 );
		barrierColor = QColor( 58, 164, 240, 24 );
		lineColor[1] = QColor( 59, 102, 139, 30 );
		if ( bSelectHighlight )
		{
			disabledLineColor = QColor( 142, 156, 172, 240 );
		}
		else
		{
			disabledLineColor = QColor( 132, 147, 174, 128 );
		}
	}
	else if ( m_eHazardType == HAZARD_LASER_FIELD )
	{
		startColor[0] = QColor( 255, 0, 0, 0 );
		startColor[1] = QColor( 255, 0, 0, 180 );
		bandColor = QColor( 255, 64, 64, 75 );
		lineColor[0] = QColor( 255, 64, 32, 60 );
		barrierColor = QColor( 255, 96, 32, 24 );
		lineColor[1] = QColor( 255, 102, 139, 30 );
		if ( bSelectHighlight )
		{
			disabledLineColor = QColor( 255, 156, 172, 240 );
		}
		else
		{
			disabledLineColor = QColor( 255, 147, 174, 128 );
		}
	}

	if ( bGhost )
	{
		bandColor.setAlpha( 23 );
	}

	QVector3D v0, v1, v2, v3;
	IntVector3D ivAbsRight = GetAbsRight();
	IntVector3D ivRight = GetRight();
	IntVector3D ivPos = GetVoxelPos();
	IntVector3D ivEdgeDir = ( IntVector3D::dotProduct( ivPos + m_ivVoxelPos, ivRight ) > 0 ) ? ivRight : -ivRight;

	glDepthMask( false );

	QVector3D vstartPos = AddCenterVoxelOffset( ivPos.ToQVector3D() ) + GetLocalPos();
	if ( bEnabled )
	{
		v0 = vstartPos + ( -ivEdgeDir + m_ivUp ).ToQVector3D() * 0.45f;
		v1 = vstartPos + ( ivEdgeDir + m_ivUp ).ToQVector3D() * 0.45f;
		v2 = vstartPos + ( ivEdgeDir - m_ivUp ).ToQVector3D() * 0.45f;
		v3 = vstartPos + ( -ivEdgeDir - m_ivUp ).ToQVector3D() * 0.45f;

		glBegin( GL_QUADS, 2 );
		qglColor( startColor[0] );
		glVertex3f( v0.x(), v0.y(), v0.z() );
		glVertex3f( v1.x(), v1.y(), v1.z() );
		qglColor( startColor[1] );
		glVertex3f( v2.x(), v2.y(), v2.z() );
		glVertex3f( v3.x(), v3.y(), v3.z() );

		qglColor( startColor[1] );
		glVertex3f( v3.x(), v3.y(), v3.z() );
		glVertex3f( v2.x(), v2.y(), v2.z() );
		qglColor( startColor[0] );
		glVertex3f( v1.x(), v1.y(), v1.z() );
		glVertex3f( v0.x(), v0.y(), v0.z() );
		glEnd();
	}

	int nUpDist, nDownDist;
	UpdateExtentDistances( nUpDist, nDownDist, m_ivVoxelPos );
	for ( int i = 0; i < nUpDist; ++i )
	{
		GetPosInAdjacentLine( ivPos, -ivAbsRight, m_ivUp, ivPos );
	}

	for ( int i = 0; i <= nDist; ++i )
	{
		IntVector3D ivBottom, ivTop;
		GetExtentsInLine( ivPos, ivBottom, ivTop );

		QVector3D vStartCenter = AddCenterVoxelOffset( ivBottom.ToQVector3D() ) + GetLocalPos() - m_ivUp.ToQVector3D() * 0.48f;
		QVector3D vEndCenter = AddCenterVoxelOffset( ivTop.ToQVector3D() ) + GetLocalPos() + m_ivUp.ToQVector3D() * 0.48f;

		if ( ShouldRenderHandles() )
		{
			if ( i == 0 )
			{
				ivEdgeDir = ( IntVector3D::dotProduct( ivPos + m_ivVoxelPos, ivRight ) > 0 ) ? -ivRight : ivRight;
				v0 = vStartCenter + ivEdgeDir.ToQVector3D() * 0.45f;
				v1 = vStartCenter + ivEdgeDir.ToQVector3D() * 0.45f * 0.75f;
				v2 = vEndCenter + ivEdgeDir.ToQVector3D() * 0.45f * 0.75f;
				v3 = vEndCenter + ivEdgeDir.ToQVector3D() * 0.45f;

				glBegin( GL_QUADS, 2 );
				qglColor( bandColor );
				glVertex3f( v0.x(), v0.y(), v0.z() );
				glVertex3f( v1.x(), v1.y(), v1.z() );
				glVertex3f( v2.x(), v2.y(), v2.z() );
				glVertex3f( v3.x(), v3.y(), v3.z() );
				glVertex3f( v0.x(), v0.y(), v0.z() );
				glVertex3f( v3.x(), v3.y(), v3.z() );
				glVertex3f( v2.x(), v2.y(), v2.z() );
				glVertex3f( v1.x(), v1.y(), v1.z() );
				glEnd();
			}

			if ( i == nDist )
			{
				ivEdgeDir = ( IntVector3D::dotProduct( ivPos + m_ivVoxelPos, ivRight ) > 0 ) ? ivRight : -ivRight;
				v0 = vStartCenter + ivEdgeDir.ToQVector3D() * 0.45f;
				v1 = vStartCenter + ivEdgeDir.ToQVector3D() * 0.45f * 0.75f;
				v2 = vEndCenter + ivEdgeDir.ToQVector3D() * 0.45f * 0.75f;
				v3 = vEndCenter + ivEdgeDir.ToQVector3D() * 0.45f;

				glBegin( GL_QUADS, 2 );
				qglColor( bandColor );
				glVertex3f( v0.x(), v0.y(), v0.z() );
				glVertex3f( v1.x(), v1.y(), v1.z() );
				glVertex3f( v2.x(), v2.y(), v2.z() );
				glVertex3f( v3.x(), v3.y(), v3.z() );
				glVertex3f( v0.x(), v0.y(), v0.z() );
				glVertex3f( v3.x(), v3.y(), v3.z() );
				glVertex3f( v2.x(), v2.y(), v2.z() );
				glVertex3f( v1.x(), v1.y(), v1.z() );
				glEnd();
			}
		}

		v0 = vStartCenter + ivRight.ToQVector3D() * 0.45f;
		v1 = vStartCenter - ivRight.ToQVector3D() * 0.45f;
		v2 = vEndCenter - ivRight.ToQVector3D() * 0.45f;
		v3 = vEndCenter + ivRight.ToQVector3D() * 0.45f;

		if ( bEnabled )
		{
			glBegin( GL_QUADS, 2 );
			qglColor( barrierColor );
			glVertex3f( v0.x(), v0.y(), v0.z() );
			glVertex3f( v1.x(), v1.y(), v1.z() );
			glVertex3f( v2.x(), v2.y(), v2.z() );
			glVertex3f( v3.x(), v3.y(), v3.z() );
			glVertex3f( v0.x(), v0.y(), v0.z() );
			glVertex3f( v3.x(), v3.y(), v3.z() );
			glVertex3f( v2.x(), v2.y(), v2.z() );
			glVertex3f( v1.x(), v1.y(), v1.z() );
			glEnd();

			g_glLineWidth = 1;
			glBegin( GL_LINES, 2 );
			DrawLine( v0, v3, lineColor[0] );
			DrawLine( v1, v2, lineColor[0] );
			glEnd();

			g_glLineWidth = 5;
			glBegin( GL_QUADS, 2 );
			DrawLine( v0, v3, lineColor[1] );
			DrawLine( v1, v2, lineColor[1] );
			glEnd();
		}
		else
		{
			g_glLineWidth = 2;
			glBegin( GL_QUADS, 2 );
			DrawLine( v0, v3, disabledLineColor );
			DrawLine( v1, v2, disabledLineColor );
			glEnd();
		}

		GetPosInAdjacentLine( ivPos, ivAbsRight, m_ivUp, ivPos );
	}

	RenderHandleLines( false );
	glDepthMask( true );
}

//-----------------------------------------------------------------------------
// Purpose: Render selection guide line connecting the two extent handles
//-----------------------------------------------------------------------------
void CItemBarrierHazard::RenderHandleLines( bool bGhost )
{
	if ( m_pUpExtent == NULL || m_pDownExtent == NULL )
	{
		return;
	}

	bool bUpSelected = ( m_pUpExtent->GetSelectState() == SELECT_STATE_SOLE_SELECTION );
	bool bDownSelected = ( m_pDownExtent->GetSelectState() == SELECT_STATE_SOLE_SELECTION );
	if ( m_selectState == SELECT_STATE_SOLE_SELECTION || bUpSelected || bDownSelected )
	{
		QVector3D v0 = m_pUpExtent->GetRenderPos() + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pUpExtent->GetForward().ToQVector3D() * 0.3f + GetLocalPos();
		QVector3D v1 = m_pDownExtent->GetRenderPos() + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pDownExtent->GetForward().ToQVector3D() * 0.3f + GetLocalPos();

		QColor extentsColor;
		QColor extentsHighlightColor;
		QColor midlineColor;
		if ( m_eHazardType == HAZARD_LASER_FIELD )
		{
			extentsColor = QColor( 236, 111, 98, 115 );
			extentsHighlightColor = QColor( 253, 231, 231, 225 );
			midlineColor = QColor( 233, 184, 179, 145 );
		}
		else
		{
			extentsColor = QColor( 97, 190, 237, 115 );
			extentsHighlightColor = QColor( 224, 239, 246, 225 );
			midlineColor = QColor( 178, 216, 234, 185 );
		}

		glLoadName( RENDER_NAME_NONE );
		if ( bGhost )
		{
			midlineColor.setAlpha( 70 );
			g_glLineWidth = 2;
			glBegin( GL_QUADS, 1 );
			DrawLine( v0, v1, midlineColor );
			glEnd();
		}
		else
		{
			g_glLineWidth = 4;
			glBegin( GL_QUADS, 1 );
			DrawLine( v0, v1, extentsColor );
			glEnd();

			g_glLineWidth = 1;
			glBegin( GL_LINES, 1 );
			DrawLine( v0, v1, extentsHighlightColor );
			glEnd();
		}

		IntVector3D ivBottom, ivTop;
		GetExtentsInLine( m_ivVoxelPos, ivBottom, ivTop );
		QVector3D vMidPoint = ( ivBottom + ivTop ).ToQVector3D() * 0.5f;
		v0 = vMidPoint - m_ivUp.ToQVector3D() * 0.25f + QVector3D( 0.5f, 0.5f, 0.5f ) + GetLocalPos();
		v1 = vMidPoint + m_ivUp.ToQVector3D() * 0.25f + QVector3D( 0.5f, 0.5f, 0.5f ) + GetLocalPos();

		g_glLineWidth = 1;
		glBegin( GL_LINES, 1 );
		DrawLine( v0, v1, midlineColor );
		glEnd();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Gather all span lines (bottom -> top) across the hazard width
//-----------------------------------------------------------------------------
void CItemBarrierHazard::GetAllExtents( QVector< ExtentsInLine_t > &extentsvec )
{
	int nUpDist = 0;
	int nDownDist = 0;
	UpdateExtentDistances( nUpDist, nDownDist, m_ivVoxelPos );

	int nDist = 0;
	IntVector3D ivPos = GetVoxelPos();
	IntVector3D ivAbsRight = GetAbsRight();

	for ( int i = 0; i < nUpDist; ++i )
	{
		GetPosInAdjacentLine( ivPos, -ivAbsRight, m_ivUp, ivPos );
	}

	if ( m_pUpExtent != NULL && m_pDownExtent != NULL )
	{
		nDist = qAbs( IntVector3D::dotProduct( m_pUpExtent->GetVoxelPos() - m_pDownExtent->GetVoxelPos(), GetRight() ) );
	}

	QColor colorGhost = GetRenderColor();
	colorGhost.setAlpha( 100 );

	for ( int i = 0; i <= nDist; ++i )
	{
		IntVector3D ivBottom, ivTop;
		GetExtentsInLine( ivPos, ivBottom, ivTop );

		ExtentsInLine_t extents;
		extents.m_ivBottom = ivBottom;
		extents.m_ivTop = ivTop;
		extentsvec.push_back( extents );

		GetPosInAdjacentLine( ivPos, ivAbsRight, m_ivUp, ivPos );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render hazard planes and ghosted emitter models at all span ends
//-----------------------------------------------------------------------------
void CItemBarrierHazard::RenderTranslucent( void )
{
	RenderPlanes( false );

	CQP2EditorViewport *pViewport = GetViewport();
	QVector< ExtentsInLine_t > extentsvec;
	GetAllExtents( extentsvec );

	QColor colorGhost = GetRenderColor();
	colorGhost.setAlpha( 100 );

	for ( int i = 0; i < extentsvec.size(); ++i )
	{
		if ( extentsvec[i].m_ivBottom != m_ivVoxelPos )
		{
			QVector3D vPos = extentsvec[i].m_ivBottom.ToQVector3D() + GetLocalPos();
			pViewport->DrawDisplayListModel( GetModel( 0 ), colorGhost, vPos, m_ivAng, RENDER_NAME_NO_MOVE_MODEL, m_ID, m_animation.GetSequence(), m_animation.GetCycle() );
		}

		IntVector3D ivAcrossAngles;
		VectorAngles( m_ivForward, -m_ivUp, ivAcrossAngles );
		QVector3D vPos = extentsvec[i].m_ivTop.ToQVector3D() + GetLocalPos();
		pViewport->DrawDisplayListModel( GetModel( 0 ), colorGhost, vPos, ivAcrossAngles, RENDER_NAME_NO_MOVE_MODEL, m_ID );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Rebuild partial-slice collision voxels for emitters and beam field
//-----------------------------------------------------------------------------
void CItemBarrierHazard::RecomputeCollisionVoxels( void )
{
	IntVector3D ivAbsRight = GetAbsRight();
	int nDist = 0;
	if ( m_pUpExtent != NULL && m_pDownExtent != NULL )
	{
		nDist = qAbs( IntVector3D::dotProduct( m_pUpExtent->GetVoxelPos() - m_pDownExtent->GetVoxelPos(), GetRight() ) );
	}

	int nUpDist, nDownDist;
	UpdateExtentDistances( nUpDist, nDownDist, m_ivVoxelPos );

	IntVector3D ivPos = GetVoxelPos();
	for ( int i = 0; i < nUpDist; ++i )
	{
		GetPosInAdjacentLine( ivPos, -ivAbsRight, m_ivUp, ivPos );
	}

	CEditorItemFactory::OccupiedVoxelVector vOccupiedVoxels;
	QVector< IntVector3D > slices;

	IntVector3D ivAbsForward = ( IntVector3D::dotProduct( m_ivForward, IntVector3D( 1, 1, 1 ) ) >= 0 ) ? m_ivForward : -m_ivForward;
	float flLocalPosDotForward = QVector3D::dotProduct( ( GetLocalPos() + QVector3D( 0.5f, 0.5f, 0.5f ) ) * 2.0f, ivAbsForward.ToQVector3D() ) * 0.5f;

	for ( int i = 0; i < 4; ++i )
	{
		if ( qAbs( flLocalPosDotForward - ( i * 0.25f + 0.125f ) ) <= 0.15f )
		{
			slices.push_back( ivAbsForward * i );
		}
	}

	for ( int i = 0; i <= nDist; ++i )
	{
		IntVector3D ivBottom, ivTop;
		GetExtentsInLine( ivPos, ivBottom, ivTop );

		for ( IntVector3D ivTraversalVec = ivBottom; ivTraversalVec != ( ivTop + m_ivUp ); ivTraversalVec += m_ivUp )
		{
			bool bExtent = ( ivTraversalVec == ivTop || ivTraversalVec == ivBottom );
			bool bAnchor = ( ivTraversalVec == m_ivVoxelPos );

			CEditorItemFactory::OccupiedVoxel vox;
			CEditorItemFactory::OccupiedVoxel extentVox;

			for ( int j = 0; j < slices.size(); ++j )
			{
				IntVector3D ivNormal = ( ivTraversalVec == ivBottom ) ? m_ivUp : -m_ivUp;

				if ( bExtent )
				{
					extentVox.Init( ivTraversalVec, COLLIDE_SOLID, COLLIDE_EVERYTHING, bAnchor, false );
					extentVox.MarkPartialSlice( slices[j], m_ivForward, ivNormal, 1 );
				}

				vox.Init( ivTraversalVec, COLLIDE_FIZZLER, COLLIDE_SOLID | COLLIDE_GLASS, false, false );
				vox.MarkPartialSlice( slices[j], m_ivForward, -ivNormal, bExtent ? 3 : 4 );
			}

			if ( bExtent )
			{
				vOccupiedVoxels.push_back( extentVox );
			}
			vOccupiedVoxels.push_back( vox );
		}

		GetPosInAdjacentLine( ivPos, ivAbsRight, m_ivUp, ivPos );
	}

	SetTransformedCollisionVoxels( vOccupiedVoxels );
}

//-----------------------------------------------------------------------------
// Purpose: Export hazard logic instance, field brushes, and emitter model pairs
//-----------------------------------------------------------------------------
void CItemBarrierHazard::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	QString strBrushName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "_brush";
	QString strModelStartName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "_modelStart";
	QString strModelEndName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "_modelEnd";

	VMFEntityInstanceHeader( this, 0, m_pItemData->m_strTargetName, GetID(), limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport += VMFEntityOrigin( this );
		*pStrExport += VMFEntityAngles( this );

		QString strHazardOutputActivated = m_pItemData->m_outputStrings[CONNECTION_HAZARD].m_strActivate;
		QString strHazardOutputDeactivated = m_pItemData->m_outputStrings[CONNECTION_HAZARD].m_strDeactivate;
		QString strModelInputActivated = m_pItemData->m_inputStrings[CONNECTION_HAZARD_MODEL].m_strActivate;
		QString strModelInputDeactivated = m_pItemData->m_inputStrings[CONNECTION_HAZARD_MODEL].m_strDeactivate;
		QString strBrushInputActivated = m_pItemData->m_inputStrings[CONNECTION_HAZARD_BRUSH].m_strActivate;
		QString strBrushInputDeactivated = m_pItemData->m_inputStrings[CONNECTION_HAZARD_BRUSH].m_strDeactivate;

		*pStrExport += QString( "\tconnections\n\t{\n\t\t" ) +
			CreateConnectionString( strHazardOutputActivated, strModelStartName, strModelInputActivated ) + "\n\t\t" +
			CreateConnectionString( strHazardOutputDeactivated, strModelStartName, strModelInputDeactivated ) + "\n\t\t" +
			CreateConnectionString( strHazardOutputActivated, strModelEndName, strModelInputActivated ) + "\n\t\t" +
			CreateConnectionString( strHazardOutputDeactivated, strModelEndName, strModelInputDeactivated ) + "\n\t\t" +
			CreateConnectionString( strHazardOutputActivated, strBrushName, strBrushInputActivated ) + "\n\t\t" +
			CreateConnectionString( strHazardOutputDeactivated, strBrushName, strBrushInputDeactivated ) + "\n\t}\n";

		*pStrExport += VMFEntityProperties( this );
		*pStrExport += VMFEntityFooter();
	}

	QVector< ExtentsInLine_t > extentsvec;
	GetAllExtents( extentsvec );

	QColor colorNormal = GetRenderColor();
	QColor colorGhost = GetRenderColor();
	colorGhost.setAlpha( 100 );

	const IntVector3D &ivHazardRight = m_ivUp;
	const IntVector3D &ivHazardNormal = m_ivForward;
	IntVector3D ivHazardForward = IntVector3D::crossProduct( ivHazardRight, ivHazardNormal );

	for ( int i = 0; i < extentsvec.size(); ++i )
	{
		CreateHazardEntities( strBrushName, extentsvec[i].m_ivBottom, extentsvec[i].m_ivTop, ivHazardRight, ivHazardNormal, ivHazardForward, limit, pStrExport );

		QVector3D vStartPropPos = ( extentsvec[i].m_ivBottom.ToQVector3D() + GetLocalPos() ) * 128.0f + m_pItemData->m_ivExportOffset.ToQVector3D();
		QVector3D vEndPropPos = ( extentsvec[i].m_ivTop.ToQVector3D() + GetLocalPos() ) * 128.0f + m_pItemData->m_ivExportOffset.ToQVector3D();

		IntVector3D ivOppositeAngles;
		VectorAngles( m_ivForward, -m_ivUp, ivOppositeAngles );

		CreateHazardModel( strModelStartName, vStartPropPos, GetAngles(), limit, pStrExport );
		CreateHazardModel( strModelEndName, vEndPropPos, ivOppositeAngles, limit, pStrExport );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Compute Hammer endpoints and dispatch fizzler or laserfield export
//-----------------------------------------------------------------------------
void CItemBarrierHazard::CreateHazardEntities( const QString &strBrushName, const IntVector3D &ivStartPos, const IntVector3D &ivEndPos, const IntVector3D &ivHazardRight, const IntVector3D &ivHazardNormal, const IntVector3D &ivHazardForward, ExportLimitData_t &limit, QString *pStrExport )
{
	QVector3D vecStart = ( AddCenterVoxelOffset( ivStartPos.ToQVector3D() ) + GetLocalPos() - ivHazardRight.ToQVector3D() * 0.5f ) * 128.0f;
	IntVector3D ivStart = IntVector3D::ApproximateQVector3D_Round( vecStart );

	QVector3D vecEnd = ( AddCenterVoxelOffset( ivEndPos.ToQVector3D() ) + GetLocalPos() + ivHazardRight.ToQVector3D() * 0.5f ) * 128.0f;
	IntVector3D ivEnd = IntVector3D::ApproximateQVector3D_Round( vecEnd );

	if ( m_eHazardType == HAZARD_FIZZLER )
	{
		CreateFizzlerEntities( strBrushName, ivStart, ivEnd, ivHazardNormal, ivHazardForward, ivHazardRight, limit, pStrExport );
	}
	else if ( m_eHazardType == HAZARD_LASER_FIELD )
	{
		CreateLaserFieldEntities( strBrushName, ivStart, ivEnd, ivHazardNormal, ivHazardForward, ivHazardRight, limit, pStrExport );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export trigger_portal_cleanser entity and 1- or 3-part brush solids
//-----------------------------------------------------------------------------
void CItemBarrierHazard::CreateFizzlerEntities( const QString &strBrushName, const IntVector3D &ivStart, const IntVector3D &ivEnd, const IntVector3D &ivFizzlerNormal, const IntVector3D &ivFizzlerForward, const IntVector3D &ivFizzlerRight, ExportLimitData_t &limit, QString *pStrExport )
{
	int nFizzlerLength = IntVector3D::dotProduct( ivEnd - ivStart, ivFizzlerRight );
	IntVector3D ivOrigin = ivStart + ivFizzlerRight * ( nFizzlerLength / 2 );

	VMFEntityGenericHeader( "trigger_portal_cleanser", strBrushName, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport +=
			"\t\"drawinfastreflection\" \"0\"\n"
			"\t\"spawnflags\" \"4105\"\n"
			"\t\"StartDisabled\" \"0\"\n"
			"\t\"UseScanline\" \"1\"\n"
			"\t\"Visible\" \"1\"\n";
		*pStrExport += VMFIntVector3D( "origin", ivOrigin, 1 );
	}

	bool bLongFizzler = ( nFizzlerLength > 128 );
	if ( bLongFizzler )
	{
		IntVector3D ivMidDimensions( nFizzlerLength - 128, 128, 2 );
		IntVector3D ivEndsDimensions( 64, 128, 2 );
		int nMidHalfLength = ( nFizzlerLength - 128 ) / 2;

		IntVector3D ivStartCenterPos = ivStart + ivFizzlerRight * 32 + ivFizzlerNormal * ( ivEndsDimensions.z() / 2 );
		IntVector3D ivMidCenterPos = ivStartCenterPos + ivFizzlerRight * ( nMidHalfLength + 32 );
		IntVector3D ivEndCenterPos = ivEnd - ivFizzlerRight * 32 + ivFizzlerNormal * ( ivEndsDimensions.z() / 2 );

		QString strFizzlerTextures[2] = { "EFFECTS/FIZZLER_L", "EFFECTS/FIZZLER_R" };
		Orientation_t fizzlerAlong = NormalSurface( ivFizzlerRight );
		if ( fizzlerAlong == ORIENTATION_X_NEG || fizzlerAlong == ORIENTATION_Y_NEG || fizzlerAlong == ORIENTATION_Z_POS )
		{
			QString strTemp = strFizzlerTextures[0];
			strFizzlerTextures[0] = strFizzlerTextures[1];
			strFizzlerTextures[1] = strTemp;
		}

		CExportSolid fizzlerStart;
		CExportSolid fizzlerMid;
		CExportSolid fizzlerEnd;

		GenerateFizzlerSolid( ivStartCenterPos, ivFizzlerNormal, ivFizzlerForward, ivEndsDimensions, strFizzlerTextures[0], fizzlerStart );
		GenerateFizzlerSolid( ivMidCenterPos, ivFizzlerNormal, ivFizzlerForward, ivMidDimensions, "EFFECTS/FIZZLER_CENTER", fizzlerMid );
		GenerateFizzlerSolid( ivEndCenterPos, ivFizzlerNormal, ivFizzlerForward, ivEndsDimensions, strFizzlerTextures[1], fizzlerEnd );

		fizzlerStart.Export( limit, pStrExport );
		fizzlerMid.Export( limit, pStrExport );
		fizzlerEnd.Export( limit, pStrExport );
	}
	else
	{
		IntVector3D ivMidDimensions( nFizzlerLength, 128, 2 );
		IntVector3D ivMidCenterPos = ivOrigin + ivFizzlerNormal * ( ivMidDimensions.z() / 2 );

		CExportSolid fizzlerSolid;
		GenerateFizzlerSolid( ivMidCenterPos, ivFizzlerNormal, ivFizzlerForward, ivMidDimensions, "EFFECTS/FIZZLER", fizzlerSolid );
		fizzlerSolid.Export( limit, pStrExport );
	}

	if ( pStrExport != NULL )
	{
		*pStrExport += "}\n";
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export trigger_hurt and func_brush entities for a laser field span
//-----------------------------------------------------------------------------
void CItemBarrierHazard::CreateLaserFieldEntities( const QString &strBrushName, const IntVector3D &ivStart, const IntVector3D &ivEnd, const IntVector3D &ivLaserFieldNormal, const IntVector3D &ivLaserFieldForward, const IntVector3D &ivLaserFieldRight, ExportLimitData_t &limit, QString *pStrExport )
{
	int nSolidLength = IntVector3D::dotProduct( ivEnd - ivStart, ivLaserFieldRight );
	IntVector3D ivOrigin = ivStart + ivLaserFieldRight * ( nSolidLength / 2 );
	IntVector3D ivSolidDimensions( nSolidLength, 128, 2 );

	CExportSolid triggerHurtSolid;
	CExportSolid funcBrushSolid;

	IntVector3D ivCenterPos = ivOrigin + ivLaserFieldNormal * ( ivSolidDimensions.z() / 2 );

	GenerateLaserFieldSolid( ivCenterPos, ivLaserFieldNormal, ivLaserFieldForward, ivSolidDimensions, "effects/laserplane", funcBrushSolid, false );
	GenerateLaserFieldSolid( ivCenterPos, ivLaserFieldNormal, ivLaserFieldForward, ivSolidDimensions, "tools/toolstrigger", triggerHurtSolid, true );

	VMFEntityGenericHeader( "trigger_hurt", strBrushName, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport +=
			"\t\"damage\" \"500\"\n"
			"\t\"damagecap\" \"500\"\n"
			"\t\"damagemodel\" \"0\"\n"
			"\t\"damagetype\" \"256\"\n"
			"\t\"nodmgforce\" \"1\"\n"
			"\t\"spawnflags\" \"1\"\n"
			"\t\"StartDisabled\" \"0\"\n";
		*pStrExport += VMFIntVector3D( "origin", ivOrigin, 1 );
	}

	triggerHurtSolid.Export( limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport += "}\n";
	}

	VMFEntityGenericHeader( "func_brush", strBrushName, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport +=
			"\t\"disablereceiveshadows\" \"0\"\n"
			"\t\"disableshadows\" \"0\"\n"
			"\t\"InputFilter\" \"0\"\n"
			"\t\"invert_exclusion\" \"0\"\n"
			"\t\"renderamt\" \"255\"\n"
			"\t\"rendercolor\" \"255 255 255\"\n"
			"\t\"renderfx\" \"14\"\n"
			"\t\"rendermode\" \"0\"\n"
			"\t\"solidbsp\" \"0\"\n"
			"\t\"Solidity\" \"1\"\n"
			"\t\"spawnflags\" \"2\"\n"
			"\t\"StartDisabled\" \"0\"\n"
			"\t\"vrad_brush_cast_shadows\" \"0\"\n";
		*pStrExport += VMFIntVector3D( "origin", ivOrigin, 1 );
	}

	funcBrushSolid.Export( limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport += "}\n";
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export emitter prop instance with fizzler (0) or laserfield (2) skin
//-----------------------------------------------------------------------------
void CItemBarrierHazard::CreateHazardModel( const QString &strModelName, const QVector3D &vPos, const IntVector3D &ivAngles, ExportLimitData_t &limit, QString *pStrExport )
{
	VMFEntityInstanceHeader( this, 1, strModelName, GetID(), limit, pStrExport );
	if ( pStrExport != NULL )
	{
		*pStrExport += VMFQVector3D( "origin", vPos, 1 );
		*pStrExport += VMFIntVector3D( "angles", ivAngles, 1 );

		QString strSkin = ( m_eHazardType == HAZARD_FIZZLER ) ? "0" : "2";
		*pStrExport += QString( "\t\"replace01\" \"$skin " ) + strSkin + "\"\n";
		*pStrExport += VMFEntityFooter();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Trace along +/- m_ivUp until hitting solid chamber walls
//-----------------------------------------------------------------------------
void CItemBarrierHazard::GetExtentsInLine( const IntVector3D &ivStartPos, IntVector3D &ivPos1, IntVector3D &ivPos2 )
{
	IntVector3D vUpOffset( 0, 0, 0 );
	IntVector3D vDownOffset( 0, 0, 0 );
	ivPos1 = ivStartPos;
	ivPos2 = ivStartPos;

	bool bBase = ( ivStartPos == m_ivVoxelPos );
	while ( !g_TestChamber.IsSolid( ivStartPos + vUpOffset ) && !bBase )
	{
		ivPos1 = ivStartPos + vUpOffset;
		vUpOffset -= GetUp();
	}

	while ( !g_TestChamber.IsSolid( ivStartPos + vDownOffset ) )
	{
		ivPos2 = ivStartPos + vDownOffset;
		vDownOffset += GetUp();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Test whether a voxel + normal coincides with any emitter endpoint
//-----------------------------------------------------------------------------
bool CItemBarrierHazard::IsPosOnExtents( const IntVector3D &ivVoxPos, IntVector3D &ivNormal )
{
	int nDist = 0;
	IntVector3D ivPos = GetVoxelPos();
	if ( m_pUpExtent != NULL && m_pDownExtent != NULL )
	{
		nDist = qAbs( IntVector3D::dotProduct( m_pUpExtent->GetVoxelPos() - m_pDownExtent->GetVoxelPos(), GetRight() ) );
		ivPos = m_pUpExtent->GetVoxelPos();
	}

	IntVector3D ivAbsRight = GetAbsRight();
	for ( int i = 0; i <= nDist; ++i )
	{
		IntVector3D ivStartPropPos, ivEndPropPos;
		GetExtentsInLine( ivPos, ivStartPropPos, ivEndPropPos );

		if ( ( ivStartPropPos == ivVoxPos && ivNormal == m_ivUp ) ||
			 ( ivEndPropPos == ivVoxPos && ivNormal == -m_ivUp ) )
		{
			return true;
		}

		GetPosInAdjacentLine( ivPos, ivAbsRight, m_ivUp, ivPos );
	}

	return false;
}
