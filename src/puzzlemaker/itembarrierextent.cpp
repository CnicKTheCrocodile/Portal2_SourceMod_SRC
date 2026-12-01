//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Glass / grating barrier extent handle editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itembarrierextent.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "datamodel.h"
#include "viewport.h"
#include "viewportstate.h"
#include "render_utils.h"
#include "utils.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemBarrierExtent::CItemBarrierExtent( void )
	: m_pAnchor( NULL )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemBarrierExtent::~CItemBarrierExtent( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Register incoming connection from parent barrier anchor
//-----------------------------------------------------------------------------
void CItemBarrierExtent::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );

	if ( pInput->GetType() == CONNECTION_BARRIER_ANCHOR_TO_EXTENT )
	{
		m_pAnchor = pInput->GetSender();
	}
}

//-----------------------------------------------------------------------------
// Purpose: True once connected to a barrier anchor
//-----------------------------------------------------------------------------
bool CItemBarrierExtent::IsFullyFormed( void ) const
{
	return ( m_pAnchor != NULL );
}

//-----------------------------------------------------------------------------
// Purpose: Constrain handle movement along its forward axis from the anchor
//-----------------------------------------------------------------------------
void CItemBarrierExtent::SetValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal )
{
	IntVector3D ivTestPos( m_pAnchor->GetVoxelPos() );
	IntVector3D ivDir = ivPos - ivTestPos;

	if ( IntVector3D::dotProduct( ivDir, m_ivUp ) == 0 &&
		 IntVector3D::dotProduct( ivDir, GetRight() ) == 0 &&
		 IntVector3D::dotProduct( ivDir, m_ivForward ) >= 0 )
	{
		m_ivVoxelPos = ivPos;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Clear invalid flags (extent handles are validated by the anchor)
//-----------------------------------------------------------------------------
void CItemBarrierExtent::OnUpdate( void )
{
	SetInvalidFlag( INVALID_POSITION, false );
	SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, false );
}

//-----------------------------------------------------------------------------
// Purpose: Render the extent handle model
//-----------------------------------------------------------------------------
void CItemBarrierExtent::RenderModel( void )
{
	if ( m_pAnchor != NULL &&
		 ( m_selectState == SELECT_STATE_SOLE_SELECTION || m_pAnchor->GetSelectState() == SELECT_STATE_SOLE_SELECTION ) )
	{
		QColor color( 255, 255, 255, GetRenderAlphaForItem( this ) );
		IntVector3D ivAngles;
		VectorAngles( -m_ivForward, m_ivUp, ivAngles );
		QVector3D vPos = GetPos() + m_ivForward.ToQVector3D() * -0.25f + m_ivUp.ToQVector3D() * -0.25f;
		GetViewport()->DrawDisplayListModel( GetModel( 0 ), color, vPos, ivAngles, RENDER_NAME_GHOST_MODEL, m_ID );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render opaque pass (selection picking only)
//-----------------------------------------------------------------------------
void CItemBarrierExtent::RenderOpaque( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_SELECTION ) )
	{
		RenderModel();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render translucent pass
//-----------------------------------------------------------------------------
void CItemBarrierExtent::RenderTranslucent( void )
{
	RenderModel();
}

//-----------------------------------------------------------------------------
// Purpose: Render ghost pass
//-----------------------------------------------------------------------------
void CItemBarrierExtent::RenderGhost( void )
{
	RenderModel();
}

//-----------------------------------------------------------------------------
// Purpose: Render invisible picking planes along the handle drag axis
//-----------------------------------------------------------------------------
void CItemBarrierExtent::RenderPickingHelpers( void )
{
	CQP2EditorViewport *pViewport = GetViewport();
	if ( m_selectState == SELECT_STATE_SOLE_SELECTION &&
		 ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK ) )
	{
		QVector3D vForward = m_ivForward.ToQVector3D();

		glLoadName( RENDER_NAME_ITEM_SURFACE );
		glDepthFunc( GL_ALWAYS );

		// Current handle position deadzone plane
		{
			QColor renderColor( 0, 0, 0 );
			QVector3D vPos = m_ivVoxelPos.ToQVector3D();
			QVector3D vPerp = QVector3D::crossProduct( pViewport->GetMainCamera()->vForward, vForward );

			QVector3D v0 = vPos + vForward * 0.75f + vPerp * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pAnchor->GetLocalPos() + vForward * 0.25f;
			QVector3D v1 = vPos - vForward * 0.75f + vPerp * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pAnchor->GetLocalPos() + vForward * 0.25f;
			QVector3D v2 = vPos - vForward * 0.75f - vPerp * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pAnchor->GetLocalPos() + vForward * 0.25f;
			QVector3D v3 = vPos + vForward * 0.75f - vPerp * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pAnchor->GetLocalPos() + vForward * 0.25f;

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

		// Adjacent forward / backward step planes
		{
			QColor renderColor( 255, 0, 255 );
			for ( int i = 0; i < 2; ++i )
			{
				QVector3D vDir = ( i == 0 ) ? vForward : QVector3D( -vForward );
				QVector3D vPos = m_ivVoxelPos.ToQVector3D() + vDir;
				QVector3D vPerp = QVector3D::crossProduct( pViewport->GetMainCamera()->vForward, vForward );

				QVector3D v0 = vPos + vDir * 100.0f + vPerp * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pAnchor->GetLocalPos() + vForward * 0.25f;
				QVector3D v1 = vPos - vDir * 0.25f + vPerp * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pAnchor->GetLocalPos() + vForward * 0.25f;
				QVector3D v2 = vPos - vDir * 0.25f - vPerp * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pAnchor->GetLocalPos() + vForward * 0.25f;
				QVector3D v3 = vPos + vDir * 100.0f - vPerp * 100.0f + QVector3D( 0.5f, 0.5f, 0.5f ) + m_pAnchor->GetLocalPos() + vForward * 0.25f;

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

//-----------------------------------------------------------------------------
// Purpose: Move carat to handle when starting drag
//-----------------------------------------------------------------------------
void CItemBarrierExtent::OnMoveStart( void )
{
	Orientation_t side = NormalSurface( GetUp() );
	g_TestChamber.MoveCarat( GetVoxelPos(), side, GetVoxelPos(), side );
}

//-----------------------------------------------------------------------------
// Purpose: Notify world changed when extent handle is moved
//-----------------------------------------------------------------------------
void CItemBarrierExtent::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	CEditorItemBase::OnMoved( ivStartPos, vStartLocalPos, ivStartAngles, ivEndPos, vEndLocalPos, ivEndAngles );
	g_ItemManager.WorldChanged();
}

//-----------------------------------------------------------------------------
// Purpose: Re-select parent anchor when finishing drag
//-----------------------------------------------------------------------------
void CItemBarrierExtent::OnMoveEnd( void )
{
	CEditorItemBase::OnMoveEnd();

	if ( m_pAnchor != NULL )
	{
		g_ItemManager.SetSelectedItem( m_pAnchor );
		Orientation_t side = NormalSurface( m_pAnchor->GetUp() );
		g_TestChamber.MoveCarat( m_pAnchor->GetVoxelPos(), side, m_pAnchor->GetVoxelPos(), side );
	}
}
