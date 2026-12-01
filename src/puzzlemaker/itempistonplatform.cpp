//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Piston platform editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itempistonplatform.h"
#include "itempistonplatformextent.h"
#include "actionfactory.h"
#include "actions.h"
#include "datamodel.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "render_utils.h"
#include "utils.h"
#include "viewport.h"


extern const float g_flPlatformHandleOffset = -0.2f;


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemPistonPlatform::CItemPistonPlatform( void )
	: m_bIsMoving( false )
	, m_nStartOffset( 0 )
	, m_nEndOffset( 0 )
	, m_pStartHandle( NULL )
	, m_pEndHandle( NULL )
{
}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemPistonPlatform::~CItemPistonPlatform( void )
{
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::CopyItemData( const CEditorItemBase *pOther )
{
	CEditorItemBase::CopyItemData( pOther );

	const CItemPistonPlatform *pOtherPlatform = static_cast< const CItemPistonPlatform * >( pOther );
	pOtherPlatform->UpdateExtentDistances( m_nStartOffset, m_nEndOffset, pOtherPlatform->GetVoxelPos(), pOtherPlatform->GetUp() );
	UpdateExtentPosition( m_nStartOffset, m_nEndOffset, false );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::CreateSubItems( void )
{
	if ( m_pStartHandle != NULL )
	{
		delete m_pStartHandle;
	}
	if ( m_pEndHandle != NULL )
	{
		delete m_pEndHandle;
	}

	m_pStartHandle = static_cast< CItemPistonPlatformExtent * >( g_ItemManager.CreateItem( QString( "ITEM_PISTON_PLATFORM_EXTENT" ), m_ivVoxelPos, IntVector3D( 0, 0, 0 ) ) );
	m_pStartHandle->SetAngles( m_ivAng );

	CAddObject *pAddObject = new CAddObject( true, m_pStartHandle );
	CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( this, m_pStartHandle, CONNECTION_BARRIER_ANCHOR_TO_EXTENT, false, true );
	CPlaceConnection *pPlaceConnection = new CPlaceConnection( pConnection, true );

	CActionFactory::Get()->AddAction( pAddObject );
	CActionFactory::Get()->AddAction( pPlaceConnection );

	m_pEndHandle = static_cast< CItemPistonPlatformExtent * >( g_ItemManager.CreateItem( QString( "ITEM_PISTON_PLATFORM_EXTENT" ), m_ivVoxelPos, IntVector3D( 0, 0, 0 ) ) );
	m_pEndHandle->SetEnd( true );
	m_pEndHandle->SetAngles( m_ivAng );

	pAddObject = new CAddObject( true, m_pEndHandle );
	pConnection = g_ItemManager.CreateConnection( this, m_pEndHandle, CONNECTION_BARRIER_ANCHOR_TO_EXTENT, false, true );
	pPlaceConnection = new CPlaceConnection( pConnection, true );

	CActionFactory::Get()->AddAction( pAddObject );
	CActionFactory::Get()->AddAction( pPlaceConnection );

	m_pStartHandle->SetValidPos( m_ivVoxelPos + m_ivUp, m_ivUp );
	m_pEndHandle->SetValidPos( m_ivVoxelPos + m_ivUp + m_ivUp, m_ivUp );

	UpdateExtentPosition( 0, 0, false );
	UpdateExtentDistances( m_nStartOffset, m_nEndOffset, m_ivVoxelPos, m_ivUp );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemPistonPlatform::IsFullyFormed( void ) const
{
	return ( m_pStartHandle != NULL && m_pEndHandle != NULL );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::OnDeleted( void )
{
	CEditorItemBase::OnDeleted();

	if ( m_pStartHandle != NULL )
	{
		CAddObject *pRemoveObject = new CAddObject( false, m_pStartHandle );
		CActionFactory::Get()->AddAction( pRemoveObject );
	}

	if ( m_pEndHandle != NULL )
	{
		CAddObject *pRemoveObject = new CAddObject( false, m_pEndHandle );
		CActionFactory::Get()->AddAction( pRemoveObject );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::AddOutput( CEditorItemConnection *pOutput )
{
	CEditorItemBase::AddOutput( pOutput );

	if ( pOutput->GetType() == CONNECTION_BARRIER_ANCHOR_TO_EXTENT )
	{
		CItemPistonPlatformExtent *pReceiver = static_cast< CItemPistonPlatformExtent * >( pOutput->GetReceiver() );
		if ( pReceiver->IsEnd() )
		{
			m_pEndHandle = pReceiver;
		}
		else
		{
			m_pStartHandle = pReceiver;
		}
	}

	if ( m_pEndHandle != NULL && m_pStartHandle != NULL )
	{
		UpdateExtentDistances( m_nStartOffset, m_nEndOffset, m_ivVoxelPos, m_ivUp );
		InvalidateTransforms();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::OnMoveStart( void )
{
	CEditorItemBase::OnMoveStart();
	m_bIsMoving = true;
	UpdateExtentDistances( m_nStartOffset, m_nEndOffset, m_ivVoxelPos, m_ivUp );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	int nStartOffset = m_nStartOffset;
	int nEndOffset = m_nEndOffset;
	IntVector3D ivUp( m_ivUp );

	if ( !m_bIsMoving )
	{
		AngleVectors( ivStartAngles, NULL, NULL, &ivUp );
		UpdateExtentDistances( nStartOffset, nEndOffset, ivStartPos, ivUp );
	}

	CEditorItemBase::OnMoved( ivStartPos, vStartLocalPos, ivStartAngles, ivEndPos, vEndLocalPos, ivEndAngles );

	if ( !CActionFactory::Get()->IsUndoingOrRedoing() )
	{
		UpdateExtentPosition( nStartOffset, nEndOffset, true );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::OnMoveEnd( void )
{
	CEditorItemBase::OnMoveEnd();
	m_bIsMoving = false;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::Validate( void )
{
	CEditorItemBase::Validate();

	bool bInvalidPos = GetInvalidFlag( INVALID_POSITION ) || g_TestChamber.IsSolid( m_ivVoxelPos + m_ivUp );
	SetInvalidFlag( INVALID_POSITION, bInvalidPos );

	const CEditorItemFactory::OccupiedVoxelVector *pVoxels = GetTransformedCollisionVoxels();
	bool bInGoo = true;
	for ( int i = 0; i < pVoxels->size() && bInGoo; ++i )
	{
		if ( !pVoxels->at( i ).IsEmbedded() )
		{
			if ( !g_TestChamber.IsGoo( pVoxels->at( i ).m_ivPos + m_ivUp ) )
			{
				bInGoo = false;
			}
		}
	}

	SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, bInGoo );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::RecomputeCollisionVoxels( void )
{
	int nMin, nMax;
	GetMinAndMaxHeight( nMin, nMax );

	IntVector3D ivMin( m_ivVoxelPos );
	CEditorItemFactory::OccupiedVoxelVector vOccupiedVoxels;
	TransformCollisionVoxelStandard( vOccupiedVoxels );

	CEditorItemFactory::OccupiedVoxel occupiedVox;
	occupiedVox.Init( m_ivVoxelPos, COLLIDE_SOLID, COLLIDE_SOLID | COLLIDE_GLASS | COLLIDE_GRATING, true, false );
	vOccupiedVoxels.push_back( occupiedVox );

	CEditorItemFactory::OccupiedVoxel antlineVox;
	antlineVox.Init( m_ivVoxelPos, COLLIDE_NOTHING, COLLIDE_ANTLINES, false, false );
	antlineVox.MarkEntireSurface( m_ivUp );
	vOccupiedVoxels.push_back( antlineVox );

	IntVector3D ivTraversingVox( m_ivVoxelPos );
	for ( int i = 1; i <= nMax; ++i )
	{
		int nCollision = COLLIDE_SOLID | COLLIDE_GLASS | COLLIDE_GRATING;
		if ( i <= nMin )
		{
			nCollision |= COLLIDE_PHYSICS;
		}

		occupiedVox.Init( ivTraversingVox, COLLIDE_SOLID, nCollision, false, false );
		vOccupiedVoxels.push_back( occupiedVox );
		ivTraversingVox += m_ivUp;
	}

	SetTransformedCollisionVoxels( vOccupiedVoxels );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::UpdateExtentDistances( int &nStartOffset, int &nEndOffset, const IntVector3D &ivVoxelPos, const IntVector3D &ivUp ) const
{
	if ( m_pStartHandle != NULL && m_pEndHandle != NULL )
	{
		nStartOffset = IntVector3D::dotProduct( m_pStartHandle->GetVoxelPos() - ivVoxelPos, ivUp );
		nEndOffset = IntVector3D::dotProduct( m_pEndHandle->GetVoxelPos() - ivVoxelPos, ivUp );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemPistonPlatform::IsEndBelowStart( void ) const
{
	return ( IntVector3D::dotProduct( m_pEndHandle->GetVoxelPos(), m_ivUp ) - IntVector3D::dotProduct( m_pStartHandle->GetVoxelPos(), m_ivUp ) ) < 0;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemPistonPlatform::AnyPartOfPlatformSelected( void ) const
{
	bool bSelected = ( m_selectState == SELECT_STATE_SOLE_SELECTION );
	if ( m_pStartHandle != NULL && m_pEndHandle != NULL )
	{
		bSelected = bSelected || ( m_pStartHandle->GetSelectState() == SELECT_STATE_SOLE_SELECTION );
		bSelected = bSelected || ( m_pEndHandle->GetSelectState() == SELECT_STATE_SOLE_SELECTION );
	}

	return bSelected;
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::UpdateExtentPosition( int nStartDist, int nEndDist, bool bUseActions )
{
	if ( m_pStartHandle != NULL && m_pEndHandle != NULL )
	{
		CMoveObject *pStartMove = NULL;
		CMoveObject *pEndMove = NULL;

		if ( bUseActions )
		{
			pStartMove = new CMoveObject( m_pStartHandle, true );
			pEndMove = new CMoveObject( m_pEndHandle, true );
		}

		m_pStartHandle->SetAngles( m_ivAng );
		m_pEndHandle->SetAngles( m_ivAng );

		m_pStartHandle->SetValidPos( m_ivVoxelPos + m_ivUp * nStartDist, m_ivUp );
		m_pEndHandle->SetValidPos( m_ivVoxelPos + m_ivUp * nEndDist, m_ivUp );

		if ( bUseActions )
		{
			pStartMove->SetEndData();
			pEndMove->SetEndData();
			CActionFactory::Get()->AddAction( pStartMove );
			CActionFactory::Get()->AddAction( pEndMove );
		}

		InvalidateTransforms();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemPistonPlatform::ShouldHighlight( void ) const
{
	return AnyPartOfPlatformSelected();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::RenderOpaque( void )
{
	CEditorItemBase::RenderOpaque();

	if ( m_pStartHandle == NULL || m_pEndHandle == NULL )
	{
		return;
	}

	CQP2EditorViewport *pViewport = GetViewport();
	QVector3D qvUp = m_ivUp.ToQVector3D();
	QVector3D qvPos = m_ivVoxelPos.ToQVector3D();
	unsigned int renderName = RENDER_NAME_MODEL;

	QVector3D vPlatPos = m_pStartHandle->GetVoxelPos().ToQVector3D();
	int nDist = IntVector3D::dotProduct( m_ivUp, m_pStartHandle->GetVoxelPos() ) - IntVector3D::dotProduct( m_ivUp, m_ivVoxelPos );
	if ( nDist > 0 )
	{
		if ( pViewport->IsGeometryEnabled( GEOMETRY_HIGHLIGHT ) )
		{
			return;
		}

		vPlatPos -= qvUp * 0.22f;
		renderName = RENDER_NAME_NO_MOVE_MODEL;

		if ( nDist > 1 )
		{
			pViewport->DrawDisplayListModel( GetModel( 6 ), GetRenderColor(), vPlatPos, m_ivAng, RENDER_NAME_NO_MOVE_MODEL, m_ID );
		}
	}

	pViewport->DrawDisplayListModel( GetModel( 4 ), GetRenderColor(), vPlatPos, m_ivAng, renderName, m_ID );

	if ( !pViewport->IsGeometryEnabled( GEOMETRY_HIGHLIGHT ) )
	{
		for ( int i = 0; i < nDist && i < 3; ++i )
		{
			QVector3D vPistonPos = qvPos + qvUp * (float)( i + 1 ) + qvUp * 0.3f - qvUp * 0.05f * (float)i;
			if ( i == nDist - 1 )
			{
				vPistonPos -= qvUp * 0.25f * (float)i;
			}

			pViewport->DrawDisplayListModel( GetModel( i + 1 ), GetRenderColor(), vPistonPos, m_ivAng, RENDER_NAME_NO_MOVE_MODEL, m_ID );
		}

		QVector3D vModelEndOffset = IsEndBelowStart() ? QVector3D( 0.0f, 0.0f, 0.0f ) : m_pStartHandle->GetUp().ToQVector3D();
		QVector3D vPos = m_pEndHandle->GetVoxelPos().ToQVector3D() + vModelEndOffset;
		pViewport->DrawDisplayListModel( GetModel( 5 ), QColor( 255, 255, 255, 255 ), vPos, m_ivAng, RENDER_NAME_NONE, m_ID );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::RenderGhost( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) && AnyPartOfPlatformSelected() )
	{
		RenderHandles();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::RenderTranslucent( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		RenderHandles();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::RenderHandles( void )
{
	if ( m_pStartHandle == NULL || m_pEndHandle == NULL )
	{
		return;
	}

	bool bAnyPartSelected = AnyPartOfPlatformSelected();
	bool bGhostPass = GetViewport()->IsGeometryEnabled( GEOMETRY_GHOST );

	glLoadName( RENDER_NAME_NONE );

	QColor renderColor = bGhostPass ? QColor( 255, 255, 255, 100 ) : QColor( 255, 255, 255, 255 );
	int nNumLines = 1;
	if ( !bAnyPartSelected )
	{
		renderColor.setAlpha( 128 );
		nNumLines = 5;
	}

	QVector3D vDiagOffset( 0.0f, 0.0f, 0.0f );
	if ( IsEndBelowStart() )
	{
		vDiagOffset = m_ivForward.ToQVector3D() * 0.25f + GetRight().ToQVector3D() * 0.25f;
	}

	QVector3D vEndUp = m_pEndHandle->GetUp().ToQVector3D();
	QVector3D vStartUp = m_pEndHandle->GetUp().ToQVector3D();

	QVector3D vStartOffset = vStartUp * ( IsEndBelowStart() ? -( g_flPlatformHandleOffset + 0.55f ) : ( g_flPlatformHandleOffset + 0.15f ) );
	QVector3D vEndOffset = vEndUp * ( IsEndBelowStart() ? -0.25f : 0.25f );

	QVector3D v0 = m_pStartHandle->GetVoxelPos().ToQVector3D() + vStartOffset + QVector3D( 0.5f, 0.5f, 0.5f ) + GetLocalPos() + vDiagOffset;
	QVector3D v1 = m_pEndHandle->GetVoxelPos().ToQVector3D() + vEndOffset + QVector3D( 0.5f, 0.5f, 0.5f ) + GetLocalPos() + vDiagOffset;

	QVector3D vSmallRight = GetRight().ToQVector3D() * 0.1f;
	QVector3D vSmallForward = GetForward().ToQVector3D() * 0.1f;

	glBeginLines( nNumLines, 4 );
	DrawLine( v0, v1, renderColor );

	if ( nNumLines > 1 )
	{
		DrawLine( v0 + vSmallRight + vSmallForward, v0 - vSmallRight - vSmallForward, renderColor );
		DrawLine( v0 - vSmallRight + vSmallForward, v0 + vSmallRight - vSmallForward, renderColor );
		DrawLine( v1 + vSmallRight + vSmallForward, v1 - vSmallRight - vSmallForward, renderColor );
		DrawLine( v1 - vSmallRight + vSmallForward, v1 + vSmallRight - vSmallForward, renderColor );
	}

	glEnd();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::RenderPickingHelpers( void )
{
	CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
	if ( m_pStartHandle != NULL && pSelectedItem != NULL && pSelectedItem->m_pItemData->m_bCanAnchorOnBarriers )
	{
		IntVector3D ivVoxelAbovePos( m_pStartHandle->GetVoxelPos() );
		IntVector3D ivPlatPos = ivVoxelAbovePos - IntVector3D( 0, 0, 1 );

		QVector3D vHalfRight = GetRight().ToQVector3D() * 0.5f;
		QVector3D vHalfForward = m_ivForward.ToQVector3D() * 0.5f;
		QVector3D vSurfaceCenter( (float)ivPlatPos.x() + 0.5f, (float)ivPlatPos.y() + 0.5f, (float)ivPlatPos.z() + 1.0f );

		QVector3D v0 = vSurfaceCenter + vHalfForward + vHalfRight;
		QVector3D v1 = vSurfaceCenter + vHalfForward - vHalfRight;
		QVector3D v2 = vSurfaceCenter - vHalfForward - vHalfRight;
		QVector3D v3 = vSurfaceCenter - vHalfForward + vHalfRight;

		glLoadName( RENDER_NAME_ITEM_SURFACE );
		glPushName( ORIENTATION_Z_POS );
		glPushName( ivVoxelAbovePos.x() );
		glPushName( ivVoxelAbovePos.y() );
		glPushName( ivVoxelAbovePos.z() );

		glBegin( GL_QUADS, 1 );
		glVertex3f( v0.x(), v0.y(), v0.z() );
		glVertex3f( v1.x(), v1.y(), v1.z() );
		glVertex3f( v2.x(), v2.y(), v2.z() );
		glVertex3f( v3.x(), v3.y(), v3.z() );
		glEnd();

		glPopName();
		glPopName();
		glPopName();
		glPopName();
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CItemPistonPlatform::ItemSurfaceBetweenVoxels( const IntVector3D &ivPos1, const IntVector3D &ivPos2, float &flOffset, int fCollisionFlags ) const
{
	if ( m_pStartHandle == NULL )
	{
		return false;
	}

	return ( ( m_pStartHandle->GetVoxelPos() - IntVector3D( 0, 0, 1 ) ) == ivPos2 ) && ( ( fCollisionFlags & COLLIDE_SOLID ) != 0 );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::GetMinAndMaxHeight( int &nMin, int &nMax )
{
	if ( m_pEndHandle != NULL && m_pStartHandle != NULL )
	{
		IntVector3D ivEndPos( m_pEndHandle->GetVoxelPos() );
		if ( !IsEndBelowStart() )
		{
			ivEndPos += m_ivUp;
		}

		int nEndHeight = IntVector3D::dotProduct( m_ivUp, ivEndPos );
		int nStartPos = IntVector3D::dotProduct( m_ivUp, m_pStartHandle->GetVoxelPos() );
		int nBaseHeight = IntVector3D::dotProduct( m_ivUp, m_ivVoxelPos );

		nMin = qMin( nEndHeight, nStartPos ) - nBaseHeight;
		nMax = qMax( nEndHeight, nStartPos ) - nBaseHeight;
	}
	else
	{
		nMin = 0;
		nMax = 0;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CItemPistonPlatform::OnPreExport( void )
{
	int nMin, nMax;
	GetMinAndMaxHeight( nMin, nMax );

	bool bUpright = ( m_ivUp == IntVector3D( 0, 0, 1 ) );

	SetPropertyValue( ITEM_PROPERTY_PISTON_LIFT_BOTTOM_LEVEL, QString::number( nMin ), true );
	SetPropertyValue( ITEM_PROPERTY_PISTON_LIFT_TOP_LEVEL, QString::number( nMax ), true );
	SetPropertyValue( ITEM_PROPERTY_PISTON_LIFT_START_UP, QString::number( IsEndBelowStart() ? 1 : 0 ), true );
	SetPropertyValue( ITEM_PROPERTY_PISTON_ALLOW_AUTO_TRIGGER, QString::number( bUpright ? 1 : 0 ), true );
}
