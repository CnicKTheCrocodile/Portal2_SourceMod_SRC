//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Track (rail) platform extent handle editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemrailplatformextent.h"
#include "itemrailplatform.h"
#include "actionfactory.h"
#include "actions.h"
#include "datamodel.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "render_utils.h"
#include "utils.h"
#include "viewport.h"


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemRailPlatformExtent::CItemRailPlatformExtent( void )
	: m_pPlatform( NULL )
	, m_bEnd( false )
{
}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemRailPlatformExtent::~CItemRailPlatformExtent( void )
{
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatformExtent::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );

	if ( pInput->GetType() == CONNECTION_BARRIER_ANCHOR_TO_EXTENT )
	{
		m_pPlatform = static_cast< CItemRailPlatform * >( pInput->GetSender() );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemRailPlatformExtent::IsFullyFormed( void ) const
{
	return ( m_pPlatform != NULL );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatformExtent::OnMoveStart( void )
{
	Orientation_t side = NormalSurface( GetUp() );
	g_TestChamber.MoveCarat( GetVoxelPos(), side, GetVoxelPos(), side );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatformExtent::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	CEditorItemBase::OnMoved( ivStartPos, vStartLocalPos, ivStartAngles, ivEndPos, vEndLocalPos, ivEndAngles );
	m_pPlatform->InvalidateTransforms();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatformExtent::OnMoveEnd( void )
{
	g_ItemManager.SetSelectedItem( m_pPlatform );
	Orientation_t side = NormalSurface( m_pPlatform->GetUp() );
	g_TestChamber.MoveCarat( m_pPlatform->GetVoxelPos(), side, m_pPlatform->GetVoxelPos(), side );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatformExtent::SetValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal )
{
	IntVector3D ivTestPos = m_pPlatform->GetVoxelPos();
	IntVector3D ivDir = ivPos - ivTestPos;

	if ( IntVector3D::dotProduct( ivDir, m_ivUp ) == 0 &&
		 IntVector3D::dotProduct( ivDir, GetRight() ) == 0 &&
		 IntVector3D::dotProduct( ivDir, m_ivForward ) >= 0 )
	{
		IntVector3D ivFinalPos = ivTestPos;
		if ( !ivDir.isNull() )
		{
			ivDir.normalizeInPlace();
			bool bInvalid = false;
			while ( ivTestPos != ( ivPos + ivDir ) && !bInvalid )
			{
				bInvalid = InvalidVoxel( ivTestPos ) || !g_TestChamber.IsSolid( ivTestPos - m_ivUp );
				if ( !bInvalid )
				{
					ivFinalPos = ivTestPos;
				}
				ivTestPos += ivDir;
			}
		}

		m_ivVoxelPos = ivFinalPos;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemRailPlatformExtent::InvalidVoxel( const IntVector3D &ivPos ) const
{
	return g_TestChamber.IsSolid( ivPos );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatformExtent::OnWorldChanged( void )
{
	CEditorItemBase::OnWorldChanged();

	if ( !CActionFactory::Get()->IsUndoingOrRedoing() )
	{
		CMoveObject *pNewMove = new CMoveObject( this, true );
		SetValidPos( m_ivVoxelPos, IntVector3D( 0, 0, 0 ) );
		pNewMove->SetEndData();
		CActionFactory::Get()->AddAction( pNewMove );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatformExtent::Validate( void )
{
	CEditorItemBase::Validate();
	SetInvalidFlag( INVALID_POSITION, false );
	SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, false );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatformExtent::RenderOpaque( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_SELECTION ) )
	{
		RenderModel();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatformExtent::RenderTranslucent( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		RenderModel();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatformExtent::RenderGhost( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		RenderModel();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatformExtent::RenderModel( void )
{
	if ( m_pPlatform == NULL || !m_pPlatform->AnyPartOfPlatformSelected() )
	{
		return;
	}

	IntVector3D ivExtendedDir = m_pPlatform->GetExtendedAxis();
	int nDirDot = IntVector3D::dotProduct( m_ivForward, ivExtendedDir );

	bool bIgnore = false;
	if ( !ivExtendedDir.isNull() )
	{
		if ( nDirDot == 0 || ( nDirDot < 0 && m_pPlatform->GetPropertyValue( ITEM_PROPERTY_RAIL_OSCILLATE ) == "0" ) )
		{
			bIgnore = true;
		}
	}

	if ( !bIgnore &&
		 m_pPlatform->AnyPartOfPlatformSelected() &&
		 ( IntVector3D::dotProduct( m_ivForward, ivExtendedDir ) != 0 || ivExtendedDir.isNull() ) )
	{
		if ( m_pPlatform->GetVoxelPos() != m_ivVoxelPos || !g_TestChamber.IsSolid( m_ivVoxelPos + m_ivForward ) )
		{
			IntVector3D ivAngles;
			VectorAngles( -m_ivForward, m_ivUp, ivAngles );

			float flForwardOffset = ( m_ivVoxelPos == m_pPlatform->GetVoxelPos() ) ? 0.0f : 0.5f;
			QColor color( 255, 255, 255, GetRenderAlphaForItem( this ) );
			QVector3D vPos = GetPos() - m_ivForward.ToQVector3D() * flForwardOffset;

			GetViewport()->DrawDisplayListModel( GetModel( 0 ), color, vPos, ivAngles, RENDER_NAME_GHOST_MODEL, m_ID );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemRailPlatformExtent::RenderPickingHelpers( void )
{
	CQP2EditorViewport *pViewport = GetViewport();
	if ( m_selectState == SELECT_STATE_SOLE_SELECTION &&
		 ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK ) )
	{
		QVector3D vForward = m_ivForward.ToQVector3D();

		glLoadName( RENDER_NAME_ITEM_SURFACE );
		glDepthFunc( GL_ALWAYS );

		QVector3D vSide = QVector3D::crossProduct( pViewport->GetMainCamera()->vForward, vForward ) * 100.0f;
		QVector3D vPos = m_ivVoxelPos.ToQVector3D();
		QVector3D vCenterOffset = QVector3D( 0.5f, 0.5f, 0.5f ) + m_pPlatform->GetLocalPos() + vForward * 0.25f;

		QVector3D v0 = vPos + vForward * 0.75f + vSide + vCenterOffset;
		QVector3D v1 = vPos - vForward * 0.75f + vSide + vCenterOffset;
		QVector3D v2 = vPos - vForward * 0.75f - vSide + vCenterOffset;
		QVector3D v3 = vPos + vForward * 0.75f - vSide + vCenterOffset;

		glPushName( NormalSurface( m_ivUp ) );
		glPushName( (int)vPos.x() );
		glPushName( (int)vPos.y() );
		glPushName( (int)vPos.z() );

		glBegin( GL_QUADS, 2 );
		qglColor( QColor( 0, 0, 0, 255 ) );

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

		QColor renderColor( 255, 0, 255, 255 );
		for ( int i = 0; i < 2; ++i )
		{
			QVector3D vDir = ( i == 0 ) ? vForward : QVector3D( -vForward );
			QVector3D vSideDir = QVector3D::crossProduct( pViewport->GetMainCamera()->vForward, vForward ) * 100.0f;
			QVector3D vAdjPos = m_ivVoxelPos.ToQVector3D() + vDir;

			QVector3D vA = vAdjPos + vDir * 100.0f + vSideDir + vCenterOffset;
			QVector3D vB = vAdjPos - vDir * 0.25f + vSideDir + vCenterOffset;
			QVector3D vC = vAdjPos - vDir * 0.25f - vSideDir + vCenterOffset;
			QVector3D vD = vAdjPos + vDir * 100.0f - vSideDir + vCenterOffset;

			glPushName( NormalSurface( m_ivUp ) );
			glPushName( (int)vAdjPos.x() );
			glPushName( (int)vAdjPos.y() );
			glPushName( (int)vAdjPos.z() );

			glBegin( GL_QUADS, 2 );
			qglColor( renderColor );

			glVertex3f( vA.x(), vA.y(), vA.z() );
			glVertex3f( vB.x(), vB.y(), vB.z() );
			glVertex3f( vC.x(), vC.y(), vC.z() );
			glVertex3f( vD.x(), vD.y(), vD.z() );

			glVertex3f( vA.x(), vA.y(), vA.z() );
			glVertex3f( vD.x(), vD.y(), vD.z() );
			glVertex3f( vC.x(), vC.y(), vC.z() );
			glVertex3f( vB.x(), vB.y(), vB.z() );

			glEnd();

			glPopName();
			glPopName();
			glPopName();
			glPopName();
		}

		glDepthFunc( GL_LESS );
	}
}
