//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Hard Light Bridge editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itemlightbridge.h"
#include "datamodel.h"
#include "editoritemfactory.h"
#include "render_utils.h"
#include "utils.h"
#include "viewport.h"

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CItemLightBridge::CItemLightBridge( void )
	: m_ivAcrossPos( m_ivVoxelPos )
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CItemLightBridge::~CItemLightBridge( void )
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemLightBridge::OnDeleted( void )
{
	g_ItemManager.WorldChanged();
	CEditorItemBase::OnDeleted();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemLightBridge::OnUnDeleted( void )
{
	g_ItemManager.WorldChanged();
	CEditorItemBase::OnUnDeleted();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemLightBridge::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles,
								const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngle )
{
	g_ItemManager.WorldChanged();
	CEditorItemBase::OnMoved( ivStartPos, vStartLocalPos, ivStartAngles, ivEndPos, vEndLocalPos, ivEndAngle );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemLightBridge::RenderTranslucent( void )
{
	glLoadName( RENDER_NAME_ITEM_SURFACE );
	RenderBridgeSurface();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemLightBridge::RenderPickingHelpers( void )
{
	glLoadName( RENDER_NAME_ITEM_SURFACE );
	RenderBridgeSurface();
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemLightBridge::RenderBridgeSurface( void ) const
{
	CQP2EditorViewport *pViewport = GetViewport();
	float flDot = QVector3D::dotProduct( pViewport->GetMainCamera()->vForward, m_ivForward.ToQVector3D() );
	IntVector3D ivSide = ( flDot <= 0.0f ) ? m_ivForward : -m_ivForward;

	CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
	bool bEnabled = ( GetPropertyValue( ITEM_PROPERTY_START_ENABLED ) == "1" );
	bool bAnchorableItemSelected = false;
	if ( pSelectedItem )
	{
		if ( pSelectedItem->m_pItemData->m_bCanAnchorOnBarriers &&
			 m_ivForward.z() != 0 &&
			 pSelectedItem->IsValidNormal( ivSide ) &&
			 ( g_nOpState == VWPT_PRESS_PIECE_LOCK || g_nOpState == VWPT_PRESS_PIECE ) &&
			 bEnabled )
		{
			bAnchorableItemSelected = true;
		}
	}

	if ( !pViewport->IsGeometryEnabled( GEOMETRY_SELECTION ) || bAnchorableItemSelected )
	{
		glDepthMask( false );

		IntVector3D ivStartPos( m_ivVoxelPos );
		IntVector3D ivOppositePos;
		g_TestChamber.PieceAcrossFrom( this, &ivOppositePos, COLLIDE_GLASS, false );

		QVector3D vQuaterRight = GetRight().ToQVector3D() * 0.25f;
		QVector3D vHalfUp = m_ivUp.ToQVector3D() * 0.5f;

		while ( ivStartPos != ( ivOppositePos + m_ivUp ) )
		{
			GetPos();
			IntVector3D ivAcrossPos;
			g_TestChamber.PieceAcrossFrom( this, &ivAcrossPos, COLLIDE_GLASS, false );

			float flSelectedScale = ( m_selectState != SELECT_STATE_UNSELECTED || bAnchorableItemSelected ) ? 1.0f : 0.5f;

			QVector3D vCurrentPos = ivStartPos.ToQVector3D() + QVector3D( 0.5f, 0.5f, 0.5f ) + m_vecLocalPos;
			QVector3D v0 = vCurrentPos + vHalfUp + vQuaterRight;
			QVector3D v1 = vCurrentPos + vHalfUp - vQuaterRight;
			QVector3D v2 = vCurrentPos - vHalfUp - vQuaterRight;
			QVector3D v3 = vCurrentPos - vHalfUp + vQuaterRight;

			QColor renderColor( 255, 255, 255, 255 );

			glPushName( NormalSurface( ivSide ) );

			IntVector3D ivWrittenPos( ivStartPos );
			int nOffset = (int)( GetSurfaceOffset() * 128.0f );
			if ( ivSide.z() == 1 && m_vecLocalPos.z() > 0.0f )
			{
				ivWrittenPos += ivSide;
			}

			glPushName( ivWrittenPos.x() );
			glPushName( ivWrittenPos.y() );
			glPushName( ivWrittenPos.z() );
			glPushName( nOffset );

			if ( bEnabled )
			{
				glBegin( GL_QUADS, 2 );
				renderColor.setRgb( 103, 228, 228, (int)( flSelectedScale * 120.0f ) );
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

				glBeginLines( 2, 1 );
				renderColor.setRgb( 98, 183, 183, (int)( flSelectedScale * 200.0f ) );
				DrawLine( v0, v3, renderColor );
				DrawLine( v1, v2, renderColor );
				glEnd();

				if ( ivStartPos == ivAcrossPos )
				{
					glBeginLines( 1, 7 );
					renderColor.setRgb( 255, 255, 255, (int)( flSelectedScale * 170.0f ) );
					DrawLine( v0, v1, renderColor );
					glEnd();
				}
			}
			else
			{
				glBeginLines( 2, 2 );
				renderColor.setRgb( 113, 158, 161, (int)( flSelectedScale * 200.0f ) );
				DrawLine( v0, v3, renderColor );
				DrawLine( v1, v2, renderColor );
				glEnd();

				if ( ivStartPos == ivAcrossPos )
				{
					glBeginLines( 1, 7 );
					renderColor.setRgb( 255, 255, 255, (int)( flSelectedScale * 170.0f ) );
					DrawLine( v0, v1, renderColor );
					glEnd();
				}
			}

			glPopName();
			glPopName();
			glPopName();
			glPopName();
			glPopName();

			ivStartPos += m_ivUp;
		}

		glDepthMask( true );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemLightBridge::AddInput( CEditorItemConnection *pInput, bool bDuringLoad )
{
	CEditorItemBase::AddInput( pInput, bDuringLoad );
	if ( !bDuringLoad && GetInputCount() == 1 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_ENABLED, QString( "0" ) );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemLightBridge::RemoveInput( CEditorItemConnection *pInput )
{
	CEditorItemBase::RemoveInput( pInput );
	if ( GetInputCount() == 0 )
	{
		g_ItemManager.SetItemProperty( this, ITEM_PROPERTY_START_ENABLED, QString( "1" ) );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemLightBridge::OnUpdate( void )
{
	InvalidateTransforms();
	CEditorItemBase::OnUpdate();
	g_TestChamber.PieceAcrossFrom( this, &m_ivAcrossPos, COLLIDE_GLASS, false );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemLightBridge::OnWorldChanged( void )
{
	InvalidateTransforms();
	CEditorItemBase::OnWorldChanged();
	g_TestChamber.PieceAcrossFrom( this, &m_ivAcrossPos, COLLIDE_GLASS, false );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemLightBridge::Validate( void )
{
	CEditorItemBase::Validate();
	if ( !g_TestChamber.IsGoo( m_ivVoxelPos ) )
	{
		SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, false );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CItemLightBridge::ItemSurfaceBetweenVoxels( const IntVector3D &ivPos1, const IntVector3D &ivPos2, float &flOffset, int fCollisionFlags ) const
{
	if ( ( fCollisionFlags & COLLIDE_BRIDGE ) == 0 || m_ivForward.z() == 0 )
		return false;

	if ( IntVector3D::dotProduct( ivPos1 - m_ivVoxelPos, m_ivUp ) >= 0 &&
		 IntVector3D::dotProduct( ivPos2 - m_ivAcrossPos, m_ivUp ) <= 0 )
	{
		IntVector3D ivRight = GetRight();
		if ( IntVector3D::dotProduct( ivPos1 - m_ivVoxelPos, ivRight ) == 0 &&
			 IntVector3D::dotProduct( ivPos2 - m_ivVoxelPos, ivRight ) == 0 )
		{
			IntVector3D vOffset = ( m_vecLocalPos.z() > 0.0f ) ? IntVector3D( 0, 0, 1 ) : IntVector3D( 0, 0, -1 );
			flOffset = GetSurfaceOffset();

			if ( ivPos2.z() == m_ivVoxelPos.z() && ivPos1.z() == ( m_ivVoxelPos + vOffset ).z() )
			{
				return true;
			}

			if ( ivPos1.z() == m_ivVoxelPos.z() && ivPos2.z() == ( m_ivVoxelPos + vOffset ).z() )
			{
				return true;
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CItemLightBridge::RecomputeCollisionVoxels( void )
{
	g_TestChamber.PieceAcrossFrom( this, &m_ivAcrossPos, COLLIDE_GLASS, false );

	CEditorItemFactory::OccupiedVoxelVector vOccupiedVoxels;
	QVector< IntVector3D > slices;

	IntVector3D ivAbsForward = ( IntVector3D::dotProduct( m_ivForward, IntVector3D( 1, 1, 1 ) ) >= 0 ) ? m_ivForward : -m_ivForward;
	float flLocalPosDotForward = QVector3D::dotProduct( ( GetLocalPos() + QVector3D( 0.5f, 0.5f, 0.5f ) ) * 2.0f, ivAbsForward.ToQVector3D() ) * 0.5f;

	for ( int i = 0; i < 4; ++i )
	{
		if ( qAbs( flLocalPosDotForward - ( (float)i * 0.25f + 0.125f ) ) <= 0.15f )
		{
			slices.push_back( ivAbsForward * i );
		}
	}

	CEditorItemFactory::OccupiedVoxel anchorVox;
	anchorVox.Init( m_ivVoxelPos, COLLIDE_SOLID, COLLIDE_EVERYTHING, true, false );
	for ( int i = 0; i < slices.size(); ++i )
	{
		anchorVox.MarkPartialSlice( slices[i], m_ivForward, m_ivUp, 1 );
	}
	vOccupiedVoxels.push_back( anchorVox );

	int nDist = qAbs( IntVector3D::dotProduct( m_ivAcrossPos - m_ivVoxelPos, m_ivUp ) );
	IntVector3D ivTraversalVec( m_ivVoxelPos );
	for ( int i = 0; i <= nDist; ++i )
	{
		CEditorItemFactory::OccupiedVoxel vox;
		vox.Init( ivTraversalVec, COLLIDE_NOTHING, COLLIDE_NOTHING, false, false );
		for ( int j = 0; j < slices.size(); ++j )
		{
			vox.MarkSlice( slices[j], m_ivForward );
		}
		vOccupiedVoxels.push_back( vox );
		ivTraversalVec += m_ivUp;
	}

	SetTransformedCollisionVoxels( vOccupiedVoxels );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
float CItemLightBridge::GetSurfaceOffset( void ) const
{
	float flOffset = 0.5f;
	if ( m_vecLocalPos.z() != 0.0f )
	{
		flOffset = 0.5f - qAbs( m_vecLocalPos.z() );
		if ( m_ivForward.z() < 0 )
		{
			flOffset = -flOffset;
		}
	}
	return flOffset;
}
