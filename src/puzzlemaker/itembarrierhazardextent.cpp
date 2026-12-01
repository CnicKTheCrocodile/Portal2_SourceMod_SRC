//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Barrier hazard extent handle editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itembarrierhazardextent.h"
#include "itembarrierhazard.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "datamodel.h"
#include "viewport.h"
#include "viewportstate.h"
#include "actionfactory.h"
#include "actions.h"
#include "render_utils.h"
#include "utils.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemBarrierHazardExtent::CItemBarrierHazardExtent( void )
	: m_pHazard( NULL )
	, m_vRenderPos( 0.0f, 0.0f, 0.0f )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemBarrierHazardExtent::~CItemBarrierHazardExtent( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Register incoming connection from parent barrier hazard
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );

	if ( pInput->GetType() == CONNECTION_BARRIER_ANCHOR_TO_EXTENT )
	{
		m_pHazard = static_cast< CItemBarrierHazard * >( pInput->GetSender() );
		UpdateRenderPos();
	}
}

//-----------------------------------------------------------------------------
// Purpose: True once connected to a barrier hazard
//-----------------------------------------------------------------------------
bool CItemBarrierHazardExtent::IsFullyFormed( void ) const
{
	return ( m_pHazard != NULL );
}

//-----------------------------------------------------------------------------
// Purpose: Constrain handle movement along the hazard's valid extent line
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::SetValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal )
{
	if ( m_pHazard == NULL )
	{
		return;
	}

	IntVector3D ivProbeDir = ( IntVector3D::dotProduct( ivPos - m_pHazard->GetVoxelPos(), m_ivForward ) > 0 ) ? m_ivForward : -m_ivForward;
	IntVector3D ivProbePos = m_pHazard->GetVoxelPos();
	bool bPathBlocked = false;

	while ( IntVector3D::dotProduct( m_ivForward, ivProbePos ) != IntVector3D::dotProduct( m_ivForward, ivPos ) && !bPathBlocked )
	{
		if ( !GetPosInAdjacentLine( ivProbePos, ivProbeDir, GetRight(), ivProbePos ) )
		{
			bPathBlocked = true;
		}
	}

	bool bIgnore = false;
	if ( m_selectState == SELECT_STATE_SOLE_SELECTION &&
		 ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK ) )
	{
		if ( IntVector3D::dotProduct( m_pHazard->GetVoxelPos(), m_pHazard->GetForward() ) != IntVector3D::dotProduct( ivProbePos, m_pHazard->GetForward() ) ||
			 IntVector3D::dotProduct( ivProbePos - m_pHazard->GetVoxelPos(), m_ivForward ) < 0 )
		{
			bIgnore = true;
		}
	}

	if ( !bIgnore )
	{
		m_ivVoxelPos -= m_ivForward * IntVector3D::dotProduct( m_ivVoxelPos, m_ivForward );
		m_ivVoxelPos += m_ivForward * IntVector3D::dotProduct( ivProbePos, m_ivForward );
		m_pHazard->InvalidateTransforms();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Clear invalid position flag and refresh cached render position
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::OnUpdate( void )
{
	SetInvalidFlag( INVALID_POSITION, false );
	UpdateRenderPos();
}

//-----------------------------------------------------------------------------
// Purpose: Move carat to handle when starting drag
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::OnMoveStart( void )
{
	Orientation_t side = NormalSurface( GetUp() );
	g_TestChamber.MoveCarat( GetVoxelPos(), side, GetVoxelPos(), side );
}

//-----------------------------------------------------------------------------
// Purpose: Invalidate hazard transforms and update handle render pos after move
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	CEditorItemBase::OnMoved( ivStartPos, vStartLocalPos, ivStartAngles, ivEndPos, vEndLocalPos, ivEndAngles );

	if ( m_pHazard != NULL )
	{
		m_pHazard->InvalidateTransforms();
	}

	UpdateRenderPos();
}

//-----------------------------------------------------------------------------
// Purpose: Re-select parent hazard when finishing drag
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::OnMoveEnd( void )
{
	if ( m_pHazard != NULL )
	{
		g_ItemManager.SetSelectedItem( m_pHazard );
		Orientation_t side = NormalSurface( m_pHazard->GetUp() );
		g_TestChamber.MoveCarat( m_pHazard->GetVoxelPos(), side, m_pHazard->GetVoxelPos(), side );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Re-clamp extent handle when chamber geometry changes
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::OnWorldChanged( void )
{
	CEditorItemBase::OnWorldChanged();
	UpdateRenderPos();

	CMoveObject *pMove = new CMoveObject( this, true );
	pMove->SetStartData();
	SetValidPos( m_ivVoxelPos, IntVector3D( 0, 0, 0 ) );
	pMove->SetEndData();
	CActionFactory::Get()->AddAction( pMove );
}

//-----------------------------------------------------------------------------
// Purpose: Compute visual midpoint of the hazard span shifted to this extent
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::UpdateRenderPos( void )
{
	if ( m_pHazard != NULL )
	{
		IntVector3D ivTop, ivBottom;
		m_pHazard->GetExtentsInLine( m_pHazard->GetVoxelPos(), ivTop, ivBottom );
		m_vRenderPos = ( ivBottom + ivTop ).ToQVector3D() * 0.5f;
		m_vRenderPos += ( m_ivForward * IntVector3D::dotProduct( m_ivVoxelPos - m_pHazard->GetVoxelPos(), m_ivForward ) ).ToQVector3D();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render opaque pass (selection picking only)
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::RenderOpaque( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_SELECTION ) )
	{
		RenderModel();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render translucent pass
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::RenderTranslucent( void )
{
	RenderModel();
}

//-----------------------------------------------------------------------------
// Purpose: Render ghost pass
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::RenderGhost( void )
{
	RenderModel();
}

//-----------------------------------------------------------------------------
// Purpose: Render the extent handle model
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::RenderModel( void )
{
	if ( m_pHazard != NULL && m_pHazard->ShouldRenderHandles() )
	{
		QColor renderColor( 255, 255, 255, GetRenderAlphaForItem( this ) );
		IntVector3D ivAngles;
		VectorAngles( -m_ivForward, m_ivUp, ivAngles );
		QVector3D vPos = m_vRenderPos + m_pHazard->GetLocalPos() - m_ivForward.ToQVector3D() * 0.5f + m_ivUp.ToQVector3D() * 0.16f;
		GetViewport()->DrawDisplayListModel( GetModel( 0 ), renderColor, vPos, ivAngles, RENDER_NAME_GHOST_MODEL, m_ID );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render invisible picking planes along the handle drag axis
//-----------------------------------------------------------------------------
void CItemBarrierHazardExtent::RenderPickingHelpers( void )
{
	GetViewport();
	if ( m_selectState == SELECT_STATE_SOLE_SELECTION &&
		 ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK ) )
	{
		QVector3D vForward = m_ivForward.ToQVector3D();

		glLoadName( RENDER_NAME_ITEM_SURFACE );
		glDepthFunc( GL_ALWAYS );

		const float flDeadZone = 0.6f;

		// Current handle position deadzone plane
		{
			QVector3D vRight = GetRight().ToQVector3D();
			QVector3D vOffset = m_vRenderPos;
			QColor renderColor( 255, 255, 255, 255 );

			QVector3D v0 = vOffset + vForward * flDeadZone + vRight * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pHazard->GetLocalPos() + vForward * 0.25f;
			QVector3D v1 = vOffset - vForward * flDeadZone + vRight * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pHazard->GetLocalPos() + vForward * 0.25f;
			QVector3D v2 = vOffset - vForward * flDeadZone - vRight * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pHazard->GetLocalPos() + vForward * 0.25f;
			QVector3D v3 = vOffset + vForward * flDeadZone - vRight * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pHazard->GetLocalPos() + vForward * 0.25f;

			glPushName( NormalSurface( m_ivUp ) );
			glPushName( (unsigned int)(int)vOffset.x() );
			glPushName( (unsigned int)(int)vOffset.y() );
			glPushName( (unsigned int)(int)vOffset.z() );
			glBegin( GL_QUADS, 2 );
			qglColor( renderColor );
			glVertex3f( v0.x(), v0.y(), v0.z() );
			glVertex3f( v1.x(), v1.y(), v1.z() );
			glVertex3f( v2.x(), v2.y(), v2.z() );
			glVertex3f( v3.x(), v3.y(), v3.z() );
			glVertex3f( v0.x(), v0.y(), v0.z() );
			glVertex3f( v3.x(), v3.y(), v3.z() );
			glVertex3f( v2.x(), v2.y(), v2.z() );
			glVertex3f( v1.x(), v1.y(), v1.z() );
			glEnd();
			glPopName();
			glPopName();
			glPopName();
			glPopName();
		}

		// Adjacent forward / backward step planes
		{
			for ( int i = 0; i < 2; ++i )
			{
				QVector3D vDir = ( i == 0 ) ? vForward : QVector3D( -vForward );
				QVector3D vPos = m_vRenderPos + vDir;
				QVector3D vOffset = QVector3D::crossProduct( vDir, m_ivUp.ToQVector3D() );
				QColor renderColor( 255, 255, 255, 255 );

				QVector3D v0 = vPos + vDir * 100.0f + vOffset * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pHazard->GetLocalPos() + vForward * 0.25f;
				QVector3D v1 = vPos - vDir * ( 1.0f - flDeadZone ) + vOffset * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pHazard->GetLocalPos() + vForward * 0.25f;
				QVector3D v2 = vPos - vDir * ( 1.0f - flDeadZone ) - vOffset * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pHazard->GetLocalPos() + vForward * 0.25f;
				QVector3D v3 = vPos + vDir * 100.0f - vOffset * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pHazard->GetLocalPos() + vForward * 0.25f;

				glPushName( NormalSurface( m_ivUp ) );
				glPushName( (unsigned int)(int)vPos.x() );
				glPushName( (unsigned int)(int)vPos.y() );
				glPushName( (unsigned int)(int)vPos.z() );
				glBegin( GL_QUADS, 2 );
				qglColor( renderColor );
				glVertex3f( v0.x(), v0.y(), v0.z() );
				glVertex3f( v1.x(), v1.y(), v1.z() );
				glVertex3f( v2.x(), v2.y(), v2.z() );
				glVertex3f( v3.x(), v3.y(), v3.z() );
				glVertex3f( v0.x(), v0.y(), v0.z() );
				glVertex3f( v3.x(), v3.y(), v3.z() );
				glVertex3f( v2.x(), v2.y(), v2.z() );
				glVertex3f( v1.x(), v1.y(), v1.z() );
				glEnd();
				glPopName();
				glPopName();
				glPopName();
				glPopName();
			}
		}

		glDepthFunc( GL_LESS );
	}
}
