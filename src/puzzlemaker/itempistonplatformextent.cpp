//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Piston platform extent handle editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itempistonplatformextent.h"
#include "itempistonplatform.h"
#include "actionfactory.h"
#include "actions.h"
#include "datamodel.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "keyvalues_qt.h"
#include "render_utils.h"
#include "utils.h"
#include "viewport.h"


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemPistonPlatformExtent::CItemPistonPlatformExtent( void )
	: m_pPlatform( NULL )
	, m_bEnd( false )
{
}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemPistonPlatformExtent::~CItemPistonPlatformExtent( void )
{
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );

	if ( pInput->GetType() == CONNECTION_BARRIER_ANCHOR_TO_EXTENT )
	{
		m_pPlatform = static_cast< CItemPistonPlatform * >( pInput->GetSender() );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemPistonPlatformExtent::IsFullyFormed( void ) const
{
	return ( m_pPlatform != NULL );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::OnMoveStart( void )
{
	Orientation_t side = NormalSurface( GetUp() );
	g_TestChamber.MoveCarat( GetVoxelPos(), side, GetVoxelPos(), side );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	CEditorItemBase::OnMoved( ivStartPos, vStartLocalPos, ivStartAngles, ivEndPos, vEndLocalPos, ivEndAngles );
	m_pPlatform->InvalidateTransforms();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::OnMoveEnd( void )
{
	g_ItemManager.SetSelectedItem( m_pPlatform );
	Orientation_t side = NormalSurface( m_pPlatform->GetUp() );
	g_TestChamber.MoveCarat( m_pPlatform->GetVoxelPos(), side, m_pPlatform->GetVoxelPos(), side );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::SetValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal )
{
	IntVector3D ivTestPos = m_pPlatform->GetVoxelPos();
	IntVector3D ivDir = ivPos - ivTestPos;

	if ( QVector3D::dotProduct( ivDir.ToQVector3D(), m_ivForward.ToQVector3D() ) == 0.0f &&
		 QVector3D::dotProduct( ivDir.ToQVector3D(), GetRight().ToQVector3D() ) == 0.0f )
	{
		IntVector3D ivFinalPos = ivTestPos;
		if ( !ivDir.isNull() )
		{
			ivDir.normalizeInPlace();
			bool bInvalid = false;
			while ( ivTestPos != ( ivPos + ivDir ) && !bInvalid )
			{
				bInvalid = InvalidVoxel( ivTestPos );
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
bool CItemPistonPlatformExtent::InvalidVoxel( const IntVector3D ivPos ) const
{
	bool bIgnore = g_TestChamber.IsSolid( ivPos );
	bool bTopSolid = g_TestChamber.IsSolid( ivPos + m_ivUp ) && m_bEnd;
	int nMaxHeight = m_bEnd ? 3 : 4;
	int nHeight = IntVector3D::dotProduct( ivPos, m_ivUp ) - IntVector3D::dotProduct( m_pPlatform->GetVoxelPos(), m_ivUp );
	return bIgnore || bTopSolid || ( nHeight > nMaxHeight );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::OnWorldChanged( void )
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
void CItemPistonPlatformExtent::Validate( void )
{
	CEditorItemBase::Validate();
	SetInvalidFlag( INVALID_POSITION, false );
	SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, false );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::RenderOpaque( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_SELECTION ) )
	{
		RenderModel();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::RenderTranslucent( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		RenderModel();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::RenderGhost( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		RenderModel();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::RenderModel( void )
{
	if ( m_pPlatform == NULL || !m_pPlatform->AnyPartOfPlatformSelected() )
	{
		return;
	}

	QVector3D vDiagOffset( 0.0f, 0.0f, 0.0f );
	if ( m_pPlatform->IsEndBelowStart() )
	{
		vDiagOffset = m_ivForward.ToQVector3D() * 0.25f + GetRight().ToQVector3D() * 0.25f;
	}

	QColor color( 255, 255, 255, GetRenderAlphaForItem( this ) );

	if ( !m_bEnd )
	{
		QVector3D vPos = GetPos() + vDiagOffset + m_ivUp.ToQVector3D() * g_flPlatformHandleOffset;
		GetViewport()->DrawDisplayListModel( GetModel( 0 ), color, vPos, m_ivAng, RENDER_NAME_GHOST_MODEL, m_ID );
	}
	else
	{
		QVector3D vPos = GetPos() + vDiagOffset;
		IntVector3D vUp = m_ivUp;
		if ( m_pPlatform->IsEndBelowStart() )
		{
			vUp = -m_ivUp;
			vPos -= m_ivUp.ToQVector3D() * 0.75f;
		}
		else
		{
			vPos += m_ivUp.ToQVector3D() * 0.75f;
		}

		IntVector3D ivAngles;
		VectorAngles( m_ivForward, vUp, ivAngles );
		GetViewport()->DrawDisplayListModel( GetModel( 1 ), color, vPos, ivAngles, RENDER_NAME_GHOST_MODEL, m_ID );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::RenderPickingHelpers( void )
{
	CQP2EditorViewport *pViewport = GetViewport();
	if ( m_selectState == SELECT_STATE_SOLE_SELECTION &&
		 ( g_nOpState == VWPT_PRESS_PIECE || g_nOpState == VWPT_PRESS_PIECE_LOCK ) &&
		 m_pPlatform != NULL )
	{
		QVector3D vForward = m_ivUp.ToQVector3D();
		QVector3D vOffset( 0.0f, 0.0f, 0.0f );
		if ( m_pPlatform->IsEndBelowStart() || !m_bEnd )
		{
			vOffset = m_ivUp.ToQVector3D() * -0.5f;
		}

		glLoadName( RENDER_NAME_ITEM_SURFACE );
		glDepthFunc( GL_ALWAYS );

		QVector3D vSide = QVector3D::crossProduct( pViewport->GetMainCamera()->vForward, vForward ) * 100.0f;
		QVector3D vPos = m_ivVoxelPos.ToQVector3D();
		QVector3D vCenterOffset = QVector3D( 0.5f, 0.5f, 0.5f ) + m_pPlatform->GetLocalPos() + vForward * 0.25f;

		QVector3D v0 = vPos + vOffset + vForward * 0.75f + vSide + vCenterOffset;
		QVector3D v1 = vPos + vOffset - vForward * 0.75f + vSide + vCenterOffset;
		QVector3D v2 = vPos + vOffset - vForward * 0.75f - vSide + vCenterOffset;
		QVector3D v3 = vPos + vOffset + vForward * 0.75f - vSide + vCenterOffset;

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

			QVector3D vA = vAdjPos + vOffset + vDir * 100.0f + vSideDir + vCenterOffset;
			QVector3D vB = vAdjPos + vOffset - vDir * 0.25f + vSideDir + vCenterOffset;
			QVector3D vC = vAdjPos + vOffset - vDir * 0.25f - vSideDir + vCenterOffset;
			QVector3D vD = vAdjPos + vOffset + vDir * 100.0f - vSideDir + vCenterOffset;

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


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::SaveExtraData( CKeyValues *pItemKey ) const
{
	CEditorItemBase::SaveExtraData( pItemKey );
	pItemKey->SetInt( "EndHandle", m_bEnd ? 1 : 0 );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatformExtent::LoadExtraData( CKeyValues *pItemKey )
{
	CEditorItemBase::LoadExtraData( pItemKey );
	m_bEnd = ( pItemKey->GetInt( "EndHandle", 0 ) != 0 );
}
