//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Glass / grating barrier anchor editor item
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "itembarrieranchor.h"
#include "itembarrierextent.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "datamodel.h"
#include "viewport.h"
#include "viewportstate.h"
#include "actionfactory.h"
#include "actions.h"
#include "render_utils.h"
#include "render_batch.h"
#include "brushcreation.h"
#include "exportsolid.h"
#include "itemvmfexport.h"
#include "utils.h"

extern const float g_flFrameHalfWidth = 0.05f;
extern const float g_flFrameEdgeInset = 0.03f;

static const QString GLASS_TEXTURE( "glass/glasswindow007a_less_shiny" );
static const QString GRATING_TEXTURE( "metal/metalgrate018" );

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CItemBarrierAnchor::CItemBarrierAnchor( void )
{
	m_pHandles[0] = NULL;
	m_pHandles[1] = NULL;
	m_pHandles[2] = NULL;
	m_ivMins = m_ivMaxs = IntVector3D( 0, 0, 0 );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CItemBarrierAnchor::~CItemBarrierAnchor( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Copy barrier extent distances from another anchor
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::CopyItemData( const CEditorItemBase *pOther )
{
	CEditorItemBase::CopyItemData( pOther );

	const CItemBarrierAnchor *pOtherAnchor = static_cast< const CItemBarrierAnchor * >( pOther );
	int nDists[3];
	pOtherAnchor->GetExtentDistances( nDists, pOtherAnchor->GetVoxelPos() );
	UpdateExtentPositions( nDists, false );
}

//-----------------------------------------------------------------------------
// Purpose: Create the 3 directional extent handles for this barrier
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::CreateSubItems( void )
{
	for ( int i = 0; i < 3; ++i )
	{
		m_pHandles[i] = static_cast< CItemBarrierExtent * >( g_ItemManager.CreateItem( "ITEM_BARRIER_EXTENT", m_ivVoxelPos, IntVector3D( 0, 0, 0 ) ) );

		IntVector3D ivAngles;
		VectorAngles( -m_ivUp, m_ivForward, ivAngles );
		m_pHandles[i]->SetAngles( ivAngles );
		m_pHandles[i]->Rotate( ( i + 1 ) * 90 );

		CAddObject *pAddObject = new CAddObject( true, m_pHandles[i] );
		CEditorItemConnection *pConnection = g_ItemManager.CreateConnection( this, m_pHandles[i], CONNECTION_BARRIER_ANCHOR_TO_EXTENT, false, true );
		CPlaceConnection *pPlaceConnection = new CPlaceConnection( pConnection, true );

		CActionFactory::Get()->AddAction( pAddObject );
		CActionFactory::Get()->AddAction( pPlaceConnection );
	}
}

//-----------------------------------------------------------------------------
// Purpose: True when all 3 extent handles are connected
//-----------------------------------------------------------------------------
bool CItemBarrierAnchor::IsFullyFormed( void ) const
{
	for ( int i = 0; i < 3; ++i )
	{
		if ( m_pHandles[i] == NULL )
		{
			return false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Delete child extent handles when anchor is deleted
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::OnDeleted( void )
{
	CEditorItemBase::OnDeleted();

	for ( int i = 0; i < 3; ++i )
	{
		if ( m_pHandles[i] != NULL )
		{
			CAddObject *pRemoveObject = new CAddObject( false, m_pHandles[i] );
			CActionFactory::Get()->AddAction( pRemoveObject );
		}
	}

	g_ItemManager.WorldChanged();
}

//-----------------------------------------------------------------------------
// Purpose: Invalidate collision transforms when chamber geometry changes
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::OnWorldChanged( void )
{
	CEditorItemBase::OnWorldChanged();
	InvalidateTransforms();
}

//-----------------------------------------------------------------------------
// Purpose: Register outgoing extent handle connection
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::AddOutput( CEditorItemConnection *pOutput )
{
	CEditorItemBase::AddOutput( pOutput );

	if ( pOutput->GetType() == CONNECTION_BARRIER_ANCHOR_TO_EXTENT )
	{
		CItemBarrierExtent *pReceiver = static_cast< CItemBarrierExtent * >( pOutput->GetReceiver() );
		for ( int i = 0; i < 3; ++i )
		{
			if ( m_pHandles[i] == NULL )
			{
				m_pHandles[i] = pReceiver;
				return;
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Compute current extent distances along each handle's forward axis
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::GetExtentDistances( int *nDists, const IntVector3D &ivPos ) const
{
	for ( int i = 0; i < 3; ++i )
	{
		if ( m_pHandles[i] != NULL )
		{
			int nDot = IntVector3D::dotProduct( m_pHandles[i]->GetVoxelPos() - ivPos, m_pHandles[i]->GetForward() );
			nDists[i] = ( nDot >= 0 ) ? nDot : 0;
		}
		else
		{
			nDists[i] = 0;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Reposition and reorient extent handles to match anchor orientation
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::UpdateExtentPositions( int *nDists, bool bUseActions )
{
	if ( !HasExtents() )
	{
		return;
	}

	for ( int i = 0; i < 3; ++i )
	{
		CMoveObject *pNewMove = NULL;
		if ( bUseActions )
		{
			pNewMove = new CMoveObject( m_pHandles[i], false );
			pNewMove->SetStartData();
		}

		IntVector3D ivAngles;
		VectorAngles( -m_ivUp, m_ivForward, ivAngles );
		m_pHandles[i]->SetAngles( ivAngles );
		m_pHandles[i]->Rotate( ( i + 1 ) * 90 );
		m_pHandles[i]->SetValidPos( m_ivVoxelPos + m_pHandles[i]->GetForward() * nDists[i], m_ivUp );

		if ( bUseActions )
		{
			pNewMove->SetEndData();
			CActionFactory::Get()->AddAction( pNewMove );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Rotate barrier config while preserving extent handle distances
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::SetConfig( int nConfig )
{
	int nDists[3];
	GetExtentDistances( nDists, m_ivVoxelPos );
	Rotate( nConfig * 10 );
	UpdateExtentPositions( nDists, true );
}

//-----------------------------------------------------------------------------
// Purpose: Update extent handles when anchor is moved
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles )
{
	int nDists[3];
	GetExtentDistances( nDists, ivStartPos );

	CEditorItemBase::OnMoved( ivStartPos, vStartLocalPos, ivStartAngles, ivEndPos, vEndLocalPos, ivEndAngles );

	if ( !CActionFactory::Get()->IsUndoingOrRedoing() )
	{
		UpdateExtentPositions( nDists, true );
		InvalidateTransforms();
		Validate();
	}

	g_ItemManager.WorldChanged();
}

//-----------------------------------------------------------------------------
// Purpose: Allow downward-facing barriers over top surface of goo (not filled)
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::Validate( void )
{
	CEditorItemBase::Validate();

	if ( GetInvalidFlag( INVALID_SUBMERGED_IN_GOO ) && m_ivForward.z() == -1 )
	{
		const CEditorItemFactory::OccupiedVoxelVector &collisionVoxels = *GetTransformedCollisionVoxels();
		bool bInGoo = false;
		for ( int i = 0; i < collisionVoxels.size() && !bInGoo; ++i )
		{
			if ( !collisionVoxels[i].IsEmbedded() )
			{
				bInGoo = g_TestChamber.IsGoo( collisionVoxels[i].m_ivPos ) &&
						 ( g_TestChamber.GetVoxel( collisionVoxels[i].m_ivPos ).m_gooState == GOO_FILLED );
			}
		}

		SetInvalidFlag( INVALID_SUBMERGED_IN_GOO, bInGoo );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Signed offset for anchoring items onto barrier surfaces
//-----------------------------------------------------------------------------
float CItemBarrierAnchor::GetOffset( void ) const
{
	return ( m_ivForward.z() > 0 ) ? 0.08f : -0.08f;
}

//-----------------------------------------------------------------------------
// Purpose: Check if this barrier separates two adjacent voxels
//-----------------------------------------------------------------------------
bool CItemBarrierAnchor::ItemSurfaceBetweenVoxels( const IntVector3D &ivPos1, const IntVector3D &ivPos2, float &flOffset, int fCollision ) const
{
	int nCollision = ( GetSubType() == BARRIER_GLASS ) ? COLLIDE_GLASS : COLLIDE_GRATING;

	if ( !HasExtents() || ( nCollision & fCollision ) == 0 )
	{
		return false;
	}

	int anchorDot = IntVector3D::dotProduct( m_ivVoxelPos, m_ivForward );
	IntVector3D ivCoplanarPos;
	IntVector3D ivAdjacentPos;

	if ( IntVector3D::dotProduct( ivPos1, m_ivForward ) == anchorDot )
	{
		ivCoplanarPos = ivPos1;
		ivAdjacentPos = ivPos2;
	}
	else if ( IntVector3D::dotProduct( ivPos2, m_ivForward ) == anchorDot )
	{
		ivCoplanarPos = ivPos2;
		ivAdjacentPos = ivPos1;
	}
	else
	{
		return false;
	}

	if ( ( ivAdjacentPos - ivCoplanarPos ) == -m_ivForward && VoxelWithinExtents( ivCoplanarPos ) )
	{
		flOffset = GetOffset();
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Find index of extent handle pointing in the given direction
//-----------------------------------------------------------------------------
int CItemBarrierAnchor::GetHandleIndexWithForward( const IntVector3D &ivDir ) const
{
	for ( int i = 0; i < 3; ++i )
	{
		if ( m_pHandles[i] != NULL && m_pHandles[i]->GetForward() == ivDir )
		{
			return i;
		}
	}

	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: Recompute cached mins/maxs voxel bounds from extent handles
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::UpdateExtentBounds( void )
{
	if ( !HasExtents() )
	{
		m_ivMins = m_ivMaxs = m_ivVoxelPos;
		return;
	}

	IntVector3D ivRight = GetRight();
	int nRightIndex = GetHandleIndexWithForward( ivRight );
	int nUpIndex = GetHandleIndexWithForward( m_ivUp );
	int nLeftIndex = GetHandleIndexWithForward( -ivRight );

	int nDists[3];
	GetExtentDistances( nDists, m_ivVoxelPos );

	IntVector3D ivBottomRight = m_ivVoxelPos + ivRight * nDists[nRightIndex];
	IntVector3D ivTopLeft = m_ivVoxelPos + ( -ivRight ) * nDists[nLeftIndex] + m_ivUp * nDists[nUpIndex];

	m_ivMins = GetMins( ivBottomRight, ivTopLeft );
	m_ivMaxs = GetMaxs( ivBottomRight, ivTopLeft );

	ClampIntVector3D( IntVector3D( 0, 0, 0 ), m_ivMins, g_TestChamber.GetChamberSize() );
	ClampIntVector3D( IntVector3D( 0, 0, 0 ), m_ivMaxs, g_TestChamber.GetChamberSize() );
}

//-----------------------------------------------------------------------------
// Purpose: Return cached voxel mins/maxs bounds
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::GetBarrierExtents( IntVector3D &ivMin, IntVector3D &ivMax ) const
{
	ivMin = m_ivMins;
	ivMax = m_ivMaxs;
}

//-----------------------------------------------------------------------------
// Purpose: Test if a voxel coordinate lies within the barrier extents
//-----------------------------------------------------------------------------
bool CItemBarrierAnchor::VoxelWithinExtents( const IntVector3D &ivPos ) const
{
	if ( !HasExtents() )
	{
		return false;
	}

	IntVector3D ivMins, ivMaxs;
	GetBarrierExtents( ivMins, ivMaxs );

	return ( ivPos.x() >= ivMins.x() && ivPos.x() <= ivMaxs.x() &&
			 ivPos.y() >= ivMins.y() && ivPos.y() <= ivMaxs.y() &&
			 ivPos.z() >= ivMins.z() && ivPos.z() <= ivMaxs.z() );
}

//-----------------------------------------------------------------------------
// Purpose: Highlight whenever anchor or any of its handles is selected
//-----------------------------------------------------------------------------
bool CItemBarrierAnchor::ShouldHighlight( void ) const
{
	return AnyPartOfBarrierSelected();
}

//-----------------------------------------------------------------------------
// Purpose: True if anchor or any extent handle is the sole selection
//-----------------------------------------------------------------------------
bool CItemBarrierAnchor::AnyPartOfBarrierSelected( void ) const
{
	if ( m_selectState == SELECT_STATE_SOLE_SELECTION )
	{
		return true;
	}

	for ( int i = 0; i < 3; ++i )
	{
		if ( m_pHandles[i] != NULL && m_pHandles[i]->GetSelectState() == SELECT_STATE_SOLE_SELECTION )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: True if all 3 extent handles exist and are not deleted
//-----------------------------------------------------------------------------
bool CItemBarrierAnchor::HasExtents( void ) const
{
	for ( int i = 0; i < 3; ++i )
	{
		if ( m_pHandles[i] == NULL || m_pHandles[i]->IsMarkedAsDeleted() )
		{
			return false;
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Rebuild collision voxels across all non-solid barrier cells
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::RecomputeCollisionVoxels( void )
{
	UpdateExtentBounds();

	CEditorItemFactory::OccupiedVoxelVector vOccupiedVoxels;
	bool bGlass = IsGlass();

	if ( HasExtents() )
	{
		IntVector3D ivMins, ivMaxs;
		GetBarrierExtents( ivMins, ivMaxs );

		for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
		{
			for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					IntVector3D ivPos( x, y, z );
					if ( !g_TestChamber.IsSolid( ivPos ) )
					{
						CEditorItemFactory::OccupiedVoxel vox;
						vox.MarkEntireSurface( m_ivForward );
						vox.Init( ivPos, bGlass ? COLLIDE_GLASS : COLLIDE_GRATING, ( bGlass ? COLLIDE_GRATING : COLLIDE_GLASS ) | COLLIDE_SOLID, false, false );
						vOccupiedVoxels.push_back( vox );
					}
				}
			}
		}
	}
	else
	{
		CEditorItemFactory::OccupiedVoxel vox;
		vox.MarkEntireSurface( m_ivForward );
		vox.Init( m_ivVoxelPos, bGlass ? COLLIDE_GLASS : COLLIDE_GRATING, ( bGlass ? COLLIDE_GRATING : COLLIDE_GLASS ) | COLLIDE_SOLID, false, false );
		vOccupiedVoxels.push_back( vox );
	}

	CEditorItemFactory::OccupiedVoxel vox;
	vox.m_ivPos = m_ivVoxelPos;
	vOccupiedVoxels.push_back( vox );

	SetTransformedCollisionVoxels( vOccupiedVoxels );
}

//-----------------------------------------------------------------------------
// Purpose: Check whether any valid barrier covers the given voxel & face
//-----------------------------------------------------------------------------
bool CItemBarrierAnchor::VoxelFaceHasBarrier( const QVector< CEditorItemBase * > &items, const IntVector3D &ivAdjacentVoxel, const IntVector3D &ivFace, VoxelSideBarrierState_t barrierType )
{
	if ( g_TestChamber.IsSolid( ivAdjacentVoxel ) )
	{
		return false;
	}

	for ( int j = 0; j < items.size(); ++j )
	{
		if ( items[j]->IsValid() )
		{
			CItemBarrierAnchor *pBarrier = static_cast< CItemBarrierAnchor * >( items[j] );
			if ( pBarrier->VoxelWithinExtents( ivAdjacentVoxel ) &&
				 pBarrier->m_ivForward == ivFace &&
				 ( pBarrier->GetBarrierType() == barrierType || barrierType == BARRIER_NONE ) )
			{
				return true;
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Render anchor model and barrier border frames
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::RenderOpaque( void )
{
	QVector3D vPos = GetPos() + GetForward().ToQVector3D() * -0.45f;
	GetViewport()->DrawDisplayListModel( GetModel( 0 ), GetRenderColor(), vPos, m_ivAng, RENDER_NAME_MODEL, m_ID );
	RenderFrames();
}

//-----------------------------------------------------------------------------
// Purpose: Render glass/grating surface and extent guide lines
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::RenderTranslucent( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		RenderSurface();
		RenderLines( false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render barrier surface during item-placement picking pass
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::RenderPickingHelpers( void )
{
	RenderSurface();
}

//-----------------------------------------------------------------------------
// Purpose: Render ghosted extent guide lines
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::RenderGhost( void )
{
	if ( GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
	{
		RenderLines( true );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render 3D border frame segments around barrier edges
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::RenderFrames( void )
{
	CQP2EditorViewport *pViewport = GetViewport();
	IntVector3D ivSide = ( QVector3D::dotProduct( m_ivForward.ToQVector3D(), pViewport->GetMainCamera()->vForward ) <= 0.0f ) ? m_ivForward : -m_ivForward;

	QVector< CEditorItemBase * > items;
	g_ItemManager.GetItemsOfDataType( "ITEM_BARRIER", items );

	IntVector3D ivMins, ivMaxs;
	GetBarrierExtents( ivMins, ivMaxs );

	glLoadName( RENDER_NAME_NO_MOVE_MODEL );

	bool bPicking = pViewport->IsGeometryEnabled( GEOMETRY_SELECTION );
	if ( bPicking )
	{
		qglColor( QColor( 255, 255, 255, 255 ) );
	}

	CBatchGeometryQuad quadBatch;

	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				unsigned int nLowestID = INT_MAX;
				for ( int i = 0; i < items.size(); ++i )
				{
					if ( items[i]->IsValid() || items[i] == this )
					{
						CItemBarrierAnchor *pBarrier = static_cast< CItemBarrierAnchor * >( items[i] );
						if ( pBarrier->VoxelWithinExtents( IntVector3D( x, y, z ) ) && pBarrier->GetForward() == m_ivForward )
						{
							if ( pBarrier->GetID() <= nLowestID )
							{
								nLowestID = pBarrier->GetID();
							}
						}
					}
				}

				if ( !g_TestChamber.IsSolid( IntVector3D( x, y, z ) ) && ( nLowestID == GetID() || nLowestID == INT_MAX ) )
				{
					IntVector3D ivPos( x, y, z );
					QVector3D vPos( (float)x, (float)y, (float)z );
					QVector3D vSurfaceOffset = GetForward().ToQVector3D() * ( 0.5f - g_flFrameHalfWidth );

					for ( int i = 0; i < ORIENTATION_COUNT; ++i )
					{
						const IntVector3D &ivDir = g_ivSurfaceNormals[i];
						if ( IntVector3D::dotProduct( ivDir, m_ivForward ) == 0 )
						{
							IntVector3D ivAdjacentVoxel = ivPos + ivDir;
							bool bCoplanarAdjacentBarrier = false;
							bool bOrthoIntersectingBarrier = false;
							bool bOrthoAdjacentIntersectingBarrier = false;

							for ( int j = 0; j < items.size(); ++j )
							{
								if ( items[j]->IsValid() || items[j] == this )
								{
									CItemBarrierAnchor *pBarrier = static_cast< CItemBarrierAnchor * >( items[j] );
									bool bOtherBarrierHere = pBarrier->VoxelWithinExtents( ivAdjacentVoxel );

									if ( items[j]->GetSubType() == GetSubType() )
									{
										if ( bOtherBarrierHere && pBarrier->GetForward() == m_ivForward )
										{
											bCoplanarAdjacentBarrier = true;
										}
									}

									if ( pBarrier->VoxelWithinExtents( ivPos ) &&
										 VoxelWithinExtents( ivAdjacentVoxel ) &&
										 pBarrier->GetForward() == -( ivAdjacentVoxel - ivPos ) )
									{
										bOrthoIntersectingBarrier = true;
									}

									if ( bOtherBarrierHere &&
										 VoxelWithinExtents( ivAdjacentVoxel ) &&
										 pBarrier->GetForward() == ( ivAdjacentVoxel - ivPos ) )
									{
										bOrthoAdjacentIntersectingBarrier = true;
									}
								}
							}

							bool bSolidBorderInDir = ( g_TestChamber.IsSolid( ivAdjacentVoxel ) != g_TestChamber.IsSolid( ivPos ) );
							if ( bOrthoIntersectingBarrier || bOrthoAdjacentIntersectingBarrier || !bCoplanarAdjacentBarrier || bSolidBorderInDir )
							{
								QVector3D vRight = IntVector3D::crossProduct( ivDir, m_ivForward ).ToQVector3D();
								QVector3D vForward = m_ivForward.ToQVector3D();
								QVector3D vDir = ivDir.ToQVector3D();

								float flDirScale = 1.0f;
								if ( bOrthoIntersectingBarrier )
								{
									flDirScale = 0.84f;
								}
								else if ( bOrthoAdjacentIntersectingBarrier )
								{
									flDirScale = 1.16f;
								}

								QVector3D vCenter = vPos + QVector3D( 0.5f, 0.5f, 0.5f );
								QVector3D vScaledDir = vDir * flDirScale;

								QVector3D vPosRBack  = vCenter + vRight * 0.5f + vForward * g_flFrameEdgeInset + vScaledDir * 0.5f - vForward * 0.5f;
								QVector3D vPosRFront = vCenter + vRight * 0.5f + vForward * g_flFrameEdgeInset + vScaledDir * 0.5f - vForward * ( 0.5f - g_flFrameHalfWidth * 2.0f );
								QVector3D vPosRMid   = vCenter + vRight * 0.5f + vForward * g_flFrameEdgeInset + vScaledDir * ( 0.5f - g_flFrameHalfWidth ) - vSurfaceOffset;

								QVector3D vPosLBack  = vCenter - vRight * 0.5f + vForward * g_flFrameEdgeInset + vScaledDir * 0.5f - vForward * 0.5f;
								QVector3D vPosLFront = vCenter - vRight * 0.5f + vForward * g_flFrameEdgeInset + vScaledDir * 0.5f - vForward * ( 0.5f - g_flFrameHalfWidth * 2.0f );
								QVector3D vPosLMid   = vCenter - vRight * 0.5f + vForward * g_flFrameEdgeInset + vScaledDir * ( 0.5f - g_flFrameHalfWidth ) - vSurfaceOffset;

								if ( bPicking )
								{
									glPushName( GetID() );
									glPushName( x );
									glPushName( y );
									glPushName( z );
									glPushName( 0 );
									glPushName( NormalSurface( -ivDir ) );
									glBegin( GL_QUADS, 3 );

									glVertex3f( vPosLMid.x(), vPosLMid.y(), vPosLMid.z() );
									glVertex3f( vPosLBack.x(), vPosLBack.y(), vPosLBack.z() );
									glVertex3f( vPosRBack.x(), vPosRBack.y(), vPosRBack.z() );
									glVertex3f( vPosRMid.x(), vPosRMid.y(), vPosRMid.z() );

									glVertex3f( vPosRMid.x(), vPosRMid.y(), vPosRMid.z() );
									glVertex3f( vPosRFront.x(), vPosRFront.y(), vPosRFront.z() );
									glVertex3f( vPosLFront.x(), vPosLFront.y(), vPosLFront.z() );
									glVertex3f( vPosLMid.x(), vPosLMid.y(), vPosLMid.z() );

									glVertex3f( vPosRFront.x(), vPosRFront.y(), vPosRFront.z() );
									glVertex3f( vPosRBack.x(), vPosRBack.y(), vPosRBack.z() );
									glVertex3f( vPosLBack.x(), vPosLBack.y(), vPosLBack.z() );
									glVertex3f( vPosLFront.x(), vPosLFront.y(), vPosLFront.z() );

									glEnd();
									glPopName();
									glPopName();
									glPopName();
									glPopName();
									glPopName();
									glPopName();
								}
								else
								{
									IntVector3D ivColorBright;
									IntVector3D ivColorDark;
									QColor colorHighlight;

									if ( IsValid() )
									{
										if ( GetBarrierType() != BARRIER_GLASS )
										{
											colorHighlight = QColor( 150, 150, 150, 150 );
											ivColorBright = IntVector3D( 100, 100, 100 );
											ivColorDark = IntVector3D( 75, 75, 75 );
										}
										else
										{
											colorHighlight = QColor( 255, 255, 255, 255 );
											ivColorBright = IntVector3D( 190, 190, 190 );
											ivColorDark = IntVector3D( 150, 150, 150 );
										}
									}
									else
									{
										colorHighlight = QColor( 255, 100, 100, 255 );
										ivColorBright = IntVector3D( 190, 100, 100 );
										ivColorDark = IntVector3D( 150, 100, 100 );
									}

									ivColorBright += IntVector3D( 30, 30, 30 ) * ( i % 3 );
									ivColorDark += IntVector3D( 15, 15, 15 ) * ( i % 3 );

									QColor colorBright( ivColorBright.x(), ivColorBright.y(), ivColorBright.z(), 255 );
									QColor colorDark( ivColorDark.x(), ivColorDark.y(), ivColorDark.z(), 255 );

									QVector3D quad0[4] = { vPosLMid, vPosLBack, vPosRBack, vPosRMid };
									QColor colors0[5] = { colorHighlight, colorBright, colorBright, colorHighlight, colorHighlight };
									quadBatch->Add( quad0, colors0 );

									QVector3D quad1[4] = { vPosRMid, vPosRFront, vPosLFront, vPosLMid };
									QColor colors1[5] = { colorBright, colorDark, colorDark, colorBright, colorBright };
									quadBatch->Add( quad1, colors1 );

									QVector3D quad2[4] = { vPosRFront, vPosRBack, vPosLBack, vPosLFront };
									QColor colors2[5] = { colorDark, colorBright, colorBright, colorDark, colorDark };
									quadBatch->Add( quad2, colors2 );
								}
							}
						}
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render selection crosshairs connecting barrier extent handles
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::RenderLines( bool bGhost )
{
	if ( !HasExtents() )
	{
		return;
	}

	if ( AnyPartOfBarrierSelected() )
	{
		IntVector3D ivRight = GetRight();
		int nRightIndex = GetHandleIndexWithForward( ivRight );
		int nUpIndex = GetHandleIndexWithForward( m_ivUp );
		int nLeftIndex = GetHandleIndexWithForward( -ivRight );

		QVector3D vOffset = QVector3D( 0.5f, 0.5f, 0.5f ) - m_ivForward.ToQVector3D() * ( 0.5f - g_flFrameHalfWidth ) + GetLocalPos();

		QVector3D v0 = m_pHandles[nRightIndex]->GetVoxelPos().ToQVector3D() + vOffset + m_pHandles[nRightIndex]->GetForward().ToQVector3D() * 0.5f;
		QVector3D v1 = m_pHandles[nLeftIndex]->GetVoxelPos().ToQVector3D() + vOffset + m_pHandles[nLeftIndex]->GetForward().ToQVector3D() * 0.5f;
		QVector3D v2 = m_ivVoxelPos.ToQVector3D() + vOffset - m_ivUp.ToQVector3D() * 0.5f;
		QVector3D v3 = m_pHandles[nUpIndex]->GetVoxelPos().ToQVector3D() + vOffset + m_pHandles[nUpIndex]->GetForward().ToQVector3D() * 0.5f;

		QColor extentsColor( 97, 190, 237, 115 );
		QColor extentsHighlightColor( 224, 239, 246, 225 );
		QColor midlineColor( 178, 216, 234, 185 );

		if ( GetSubType() == BARRIER_GRATING )
		{
			extentsColor = QColor( 243, 224, 100, 124 );
			extentsHighlightColor = QColor( 246, 239, 224, 225 );
			midlineColor = QColor( 255, 241, 183, 185 );
		}

		glLoadName( RENDER_NAME_NONE );
		if ( bGhost )
		{
			midlineColor.setAlpha( 70 );
			g_glLineWidth = 2;
			glBegin( GL_QUADS, 2 );
			DrawLine( v0, v1, midlineColor );
			DrawLine( v2, v3, midlineColor );
			glEnd();
		}
		else
		{
			g_glLineWidth = 4;
			glBegin( GL_QUADS, 2 );
			DrawLine( v0, v1, extentsColor );
			DrawLine( v2, v3, extentsColor );
			glEnd();

			g_glLineWidth = 1;
			glBegin( GL_LINES, 2 );
			DrawLine( v0, v1, extentsHighlightColor );
			DrawLine( v2, v3, extentsHighlightColor );
			glEnd();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render translucent glass or textured grating surface panels
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::RenderSurface( void )
{
	CQP2EditorViewport *pViewport = GetViewport();
	bool bPicking = pViewport->IsGeometryEnabled( GEOMETRY_SELECTION );

	IntVector3D ivSide = ( QVector3D::dotProduct( m_ivForward.ToQVector3D(), pViewport->GetMainCamera()->vForward ) <= 0.0f ) ? m_ivForward : -m_ivForward;

	CEditorItemBase *pSelectedItem = g_ItemManager.GetSelectedItem();
	bool bAnchorableItemSelected = ( pSelectedItem != NULL &&
									 pSelectedItem->m_pItemData->m_bCanAnchorOnBarriers &&
									 pSelectedItem->IsValidNormal( ivSide ) &&
									 pSelectedItem != this &&
									 ( g_nOpState == VWPT_PRESS_PIECE_LOCK || g_nOpState == VWPT_PRESS_PIECE ) );

	if ( pViewport->IsGeometryEnabled( GEOMETRY_SELECTION ) && !bAnchorableItemSelected )
	{
		return;
	}

	float flSelectedScale = ( AnyPartOfBarrierSelected() || bAnchorableItemSelected ) ? 1.0f : 0.3f;

	QVector< CEditorItemBase * > items;
	g_ItemManager.GetItemsOfDataType( "ITEM_BARRIER", items );

	IntVector3D ivMins, ivMaxs;
	GetBarrierExtents( ivMins, ivMaxs );

	bool bGlass = IsGlass();
	QColor renderColor( 255, 255, 255, 255 );

	if ( bPicking )
	{
		qglColor( renderColor );
	}
	else if ( bGlass )
	{
		float flSpec = qAbs( QVector3D::dotProduct( m_ivForward.ToQVector3D(), pViewport->GetMainCamera()->vForward ) );
		IntVector3D ivColor( 58, 164, 240 );
		renderColor.setRgb(
			(int)( ivColor.x() * 0.25 * flSpec + ivColor.x() * 0.75 ),
			(int)( ivColor.y() * 0.25 * flSpec + ivColor.y() * 0.75 ),
			(int)( ivColor.z() * 0.25 * flSpec + ivColor.z() * 0.75 ),
			(int)( flSelectedScale * 120.0f ) );
	}

	QColor batchColor[5] = { renderColor, renderColor, renderColor, renderColor, renderColor };

	float frontUVs[4][2] =
	{
		{ 0.0f, 0.0f },
		{ 1.0f, 0.0f },
		{ 1.0f, 1.0f },
		{ 0.0f, 1.0f },
	};
	float backUVs[4][2] =
	{
		{ 0.0f, 0.0f },
		{ 0.0f, 1.0f },
		{ 1.0f, 1.0f },
		{ 1.0f, 0.0f },
	};

	glDepthMask( false );
	glLoadName( RENDER_NAME_ITEM_SURFACE );

	{
		CBatchGeometrySurfaceTexture textureBatch;
		CBatchGeometryQuad quadBatch;

		for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
		{
			for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
			{
				for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
				{
					unsigned int nLowestID = INT_MAX;
					for ( int i = 0; i < items.size(); ++i )
					{
						if ( items[i]->IsValid() || items[i] == this )
						{
							CItemBarrierAnchor *pBarrier = static_cast< CItemBarrierAnchor * >( items[i] );
							if ( pBarrier->VoxelWithinExtents( IntVector3D( x, y, z ) ) && pBarrier->GetForward() == m_ivForward )
							{
								if ( pBarrier->GetID() <= nLowestID )
								{
									nLowestID = pBarrier->GetID();
								}
							}
						}
					}

					if ( !g_TestChamber.IsSolid( IntVector3D( x, y, z ) ) && ( nLowestID == GetID() || nLowestID == INT_MAX ) )
					{
						QVector3D vSurfaceOffset = GetForward().ToQVector3D() * ( 0.5f - g_flFrameHalfWidth );
						QVector3D vForward = m_ivForward.ToQVector3D();
						QVector3D vRight = GetRight().ToQVector3D();
						QVector3D vUp = m_ivUp.ToQVector3D();
						QVector3D vPos( (float)x, (float)y, (float)z );
						QVector3D vCenter = vPos + QVector3D( 0.5f, 0.5f, 0.5f );

						QVector3D v0 = vCenter + vUp * 0.5f + vRight * 0.5f - vSurfaceOffset + vForward * g_flFrameEdgeInset;
						QVector3D v1 = vCenter - vUp * 0.5f + vRight * 0.5f - vSurfaceOffset + vForward * g_flFrameEdgeInset;
						QVector3D v2 = vCenter - vUp * 0.5f - vRight * 0.5f - vSurfaceOffset + vForward * g_flFrameEdgeInset;
						QVector3D v3 = vCenter + vUp * 0.5f - vRight * 0.5f - vSurfaceOffset + vForward * g_flFrameEdgeInset;

						QVector3D frontQuad[4] = { v0, v1, v2, v3 };
						QVector3D backQuad[4] = { v0, v3, v2, v1 };

						if ( bPicking )
						{
							glPushName( NormalSurface( ivSide ) );
							IntVector3D ivWrittenPos = ( ivSide == m_ivForward ) ? IntVector3D( x, y, z ) : ( IntVector3D( x, y, z ) + ivSide );
							glPushName( ivWrittenPos.x() );
							glPushName( ivWrittenPos.y() );
							glPushName( ivWrittenPos.z() );
							glPushName( (unsigned int)(int)( GetOffset() * 128.0f ) );

							glBegin( GL_QUADS, 2 );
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
							glPopName();
						}
						else if ( bGlass )
						{
							quadBatch->Add( frontQuad, batchColor );
							quadBatch->Add( backQuad, batchColor );
						}
						else
						{
							textureBatch->Add( frontQuad, batchColor, &frontUVs, pViewport->GetGratingTexture() );
							textureBatch->Add( backQuad, batchColor, &backUVs, pViewport->GetGratingTexture() );
						}
					}
				}
			}
		}
	}

	glDepthMask( true );
}

//-----------------------------------------------------------------------------
// Purpose: Export barrier anchor instances and surface brushes to VMF
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::Export( ExportLimitData_t &limit, QString *pStrExport )
{
	if ( m_pItemData->m_instances.size() == 0 )
	{
		return;
	}

	IntVector3D ivMins, ivMaxs;
	GetBarrierExtents( ivMins, ivMaxs );

	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				if ( !g_TestChamber.IsSolid( IntVector3D( x, y, z ) ) )
				{
					VMFEntityInstanceHeader( this, 0, m_pItemData->m_strTargetName, GetID(), limit, pStrExport );
					if ( pStrExport != NULL )
					{
						IntVector3D ivPos = IntVector3D( x, y, z ) * 128 + m_pItemData->m_ivExportOffset;
						*pStrExport += VMFIntVector3D( "origin", ivPos, 1 );
						*pStrExport += VMFEntityAngles( this );
						if ( GetOutputs().size() != 0 )
						{
							*pStrExport += VMFEntityOutputs( this );
						}
						*pStrExport += VMFEntityProperties( this );
						*pStrExport += VMFEntityFooter();
					}
				}
			}
		}
	}

	ExportSurfaceBrushes( limit, pStrExport );
}

//-----------------------------------------------------------------------------
// Purpose: Export deduplicated glass/grating surface brushes for each cell
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::ExportSurfaceBrushes( ExportLimitData_t &limit, QString *pStrExport )
{
	IntVector3D ivMins, ivMaxs;
	GetBarrierExtents( ivMins, ivMaxs );

	QVector< CEditorItemBase * > items;
	g_ItemManager.GetItemsOfDataType( "ITEM_BARRIER", items );

	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				IntVector3D ivPos( x, y, z );
				unsigned int nLowestID = INT_MAX;
				for ( int i = 0; i < items.size(); ++i )
				{
					if ( items[i]->IsValid() )
					{
						CItemBarrierAnchor *pBarrier = static_cast< CItemBarrierAnchor * >( items[i] );
						if ( pBarrier->VoxelWithinExtents( ivPos ) && pBarrier->GetForward() == m_ivForward )
						{
							if ( pBarrier->GetID() <= nLowestID )
							{
								nLowestID = pBarrier->GetID();
							}
						}
					}
				}

				if ( !g_TestChamber.IsSolid( ivPos ) && nLowestID == GetID() )
				{
					ExportIndividualBrush( ivPos, limit, pStrExport );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export one glass (func_detail) or grating (func_brush) panel solid
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::ExportIndividualBrush( const IntVector3D &ivPos, ExportLimitData_t &limit, QString *pStrExport )
{
	if ( GetBarrierType() == BARRIER_GRATING )
	{
		QVector3D vOrigin = ( m_ivVoxelPos.ToQVector3D() + QVector3D( 0.5f, 0.5f, 0.5f ) + m_ivForward.ToQVector3D() * 0.95f ) * 128.0f;
		VMFEntityGenericHeader( "func_brush", "", limit, pStrExport );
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
			*pStrExport += VMFIntVector3D( "origin", IntVector3D::ApproximateQVector3D_Round( vOrigin ), 1 );
		}
	}
	else if ( GetBarrierType() == BARRIER_GLASS )
	{
		VMFEntityGenericHeader( "func_detail", "", limit, pStrExport );
	}

	static const IntVector3D ivHalfVoxel( 64.0f, 64.0f, 64.0f );
	IntVector3D ivCenterPos = ivPos * 128 + ivHalfVoxel - m_ivForward * 63;
	const IntVector3D &ivPlaneForward = GetForwardForEmbeddingHullPlane( m_ivForward );
	QString strMaterial = ( GetBarrierType() == BARRIER_GLASS ) ? GLASS_TEXTURE : GRATING_TEXTURE;

	CExportSolid glassSolid;
	GenerateBarrierSolid( ivCenterPos, m_ivForward, ivPlaneForward, QVector3D( 128.0f, 128.0f, 0.5f ), strMaterial, glassSolid, ( GetBarrierType() == BARRIER_GLASS ) ? ALIGN_GLASS : ALIGN_GRATING );
	glassSolid.Export( limit, pStrExport );

	if ( pStrExport != NULL )
	{
		*pStrExport += "}\n";
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export frame edge instances for all barriers in the test chamber
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::ExportAllFrames( QString *pStrExport )
{
	QVector< CEditorItemBase * > items;
	g_ItemManager.GetItemsOfDataType( "ITEM_BARRIER", items );

	QVector< EdgeVoxel * > edgeVoxels;
	for ( int i = 0; i < items.size(); ++i )
	{
		CItemBarrierAnchor *pBarrier = static_cast< CItemBarrierAnchor * >( items[i] );
		ExportLimitData_t &limit = g_ExportLimitDetailedData.GetItemExportLimit( pBarrier->m_pItemData->m_nItemDataIndex );
		pBarrier->ExportFrame( items, edgeVoxels, limit, pStrExport );
	}

	while ( !edgeVoxels.isEmpty() )
	{
		delete edgeVoxels.last();
		edgeVoxels.pop_back();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export frame edge pieces and info_lighting origin for one barrier
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::ExportFrame( const QVector< CEditorItemBase * > &items, QVector< EdgeVoxel * > &edgeVoxels, ExportLimitData_t &limit, QString *pStrExport ) const
{
	IntVector3D ivMins, ivMaxs;
	GetBarrierExtents( ivMins, ivMaxs );

	QVector3D vPerfectCenterPoint = ivMins.ToQVector3D() + ( ivMaxs.ToQVector3D() - ivMins.ToQVector3D() ) * 0.5f;
	IntVector3D ivBestValidVoxelForLighting( m_ivVoxelPos );

	for ( int x = ivMins.x(); x <= ivMaxs.x(); ++x )
	{
		for ( int y = ivMins.y(); y <= ivMaxs.y(); ++y )
		{
			for ( int z = ivMins.z(); z <= ivMaxs.z(); ++z )
			{
				IntVector3D ivPos( x, y, z );
				if ( !g_TestChamber.IsSolid( ivPos ) )
				{
					if ( ( vPerfectCenterPoint - ivBestValidVoxelForLighting.ToQVector3D() ).lengthSquared() >
						 ( vPerfectCenterPoint - ivPos.ToQVector3D() ).lengthSquared() )
					{
						ivBestValidVoxelForLighting = ivPos;
					}

					EdgeVoxel *edgeVoxel = NULL;
					bool bFound = false;
					for ( int i = 0; i < edgeVoxels.size(); ++i )
					{
						EdgeVoxel *compareVoxel = edgeVoxels[i];
						if ( compareVoxel->m_ivPos == ivPos )
						{
							edgeVoxel = compareVoxel;
							bFound = true;
						}
					}

					if ( !bFound )
					{
						edgeVoxel = new EdgeVoxel( ivPos );
						edgeVoxels.push_back( edgeVoxel );
					}

					unsigned int nLowestID = INT_MAX;
					for ( int i = 0; i < items.size(); ++i )
					{
						if ( items[i]->IsValid() )
						{
							CItemBarrierAnchor *pBarrier = static_cast< CItemBarrierAnchor * >( items[i] );
							if ( pBarrier->VoxelWithinExtents( ivPos ) && pBarrier->GetForward() == m_ivForward )
							{
								if ( pBarrier->GetID() <= nLowestID )
								{
									nLowestID = pBarrier->GetID();
								}
							}
						}
					}

					if ( nLowestID == GetID() )
					{
						QMatrix4x4 mtxAxisAngle;
						mtxAxisAngle.rotate( 90.0f, m_ivForward.ToQVector3D() );
						IntVector3D ivUp( m_ivUp );

						for ( int i = 0; i < 4; ++i )
						{
							Edge *edge = edgeVoxel->GetEdge( ivUp, -m_ivForward );
							if ( !edge->m_bOccupied )
							{
								IntVector3D ivRight = IntVector3D::crossProduct( m_ivForward, ivUp );

								bool bLeftCornerOccupied = ( edgeVoxel->GetEdge( ivUp, -ivRight )->m_bOccupied ||
															 edgeVoxel->GetEdge( -m_ivForward, -ivRight )->m_bOccupied );
								bool bRightCornerOccupied = ( edgeVoxel->GetEdge( ivUp, ivRight )->m_bOccupied ||
															  edgeVoxel->GetEdge( -m_ivForward, ivRight )->m_bOccupied );

								bool bForwardHasBarrier = VoxelFaceHasBarrier( items, ivPos + ivUp, m_ivForward, GetBarrierType() );
								bool bLeftHasBarrier = VoxelFaceHasBarrier( items, ivPos - ivRight, m_ivForward, GetBarrierType() );
								bool bRightHasBarrier = VoxelFaceHasBarrier( items, ivPos + ivRight, m_ivForward, GetBarrierType() );

								bool bOrthogonalOccupiyingHasBarrier = VoxelFaceHasBarrier( items, ivPos, -ivUp, BARRIER_NONE );
								bool bOrthogonalLeftHasBarrier = VoxelFaceHasBarrier( items, ivPos, ivRight, BARRIER_NONE );
								bool bOrthogonalRightHasBarrier = VoxelFaceHasBarrier( items, ivPos, -ivRight, BARRIER_NONE );
								bool bOrthogonalForwardHasBarrier = VoxelFaceHasBarrier( items, ivPos + m_ivForward, -ivUp, BARRIER_NONE );
								bool bOrthogonalLeftVoxelHasBarrier = VoxelFaceHasBarrier( items, ivPos - ivRight, -ivUp, BARRIER_NONE );
								bool bOrthogonalRightVoxelHasBarrier = VoxelFaceHasBarrier( items, ivPos + ivRight, -ivUp, BARRIER_NONE );

								bool bLeftCornerSolid = g_TestChamber.IsSolid( ivPos + ivUp - ivRight );
								bool bRightCornerSolid = g_TestChamber.IsSolid( ivPos + ivUp + ivRight );
								bool bLeftForwardCornerSolid = g_TestChamber.IsSolid( ivPos - ivRight + m_ivForward );
								bool bRightForwardCornerSolid = g_TestChamber.IsSolid( ivPos + ivRight + m_ivForward );

								IntVector3D ivAngles;
								VectorAngles( ivUp, m_ivForward, ivAngles );

								if ( !bForwardHasBarrier || bOrthogonalOccupiyingHasBarrier )
								{
									int nRightIndex;
									if ( bRightCornerOccupied )
									{
										nRightIndex = 7;
									}
									else if ( !bRightHasBarrier ||
											  bOrthogonalRightHasBarrier ||
											  ( bOrthogonalForwardHasBarrier && bOrthogonalRightVoxelHasBarrier && bRightForwardCornerSolid ) )
									{
										nRightIndex = 5;
									}
									else
									{
										nRightIndex = 6;
									}

									int nLeftIndex;
									if ( bLeftCornerOccupied )
									{
										nLeftIndex = 3;
									}
									else if ( !bLeftHasBarrier ||
											  bOrthogonalLeftHasBarrier ||
											  ( bOrthogonalForwardHasBarrier && bOrthogonalLeftVoxelHasBarrier && bLeftForwardCornerSolid ) )
									{
										nLeftIndex = 1;
									}
									else
									{
										nLeftIndex = 2;
									}

									ExportFrameEdge( nLeftIndex, ivPos, ivAngles, limit, pStrExport );
									ExportFrameEdge( nRightIndex, ivPos, ivAngles, limit, pStrExport );
									edge->m_bOccupied = true;
								}
								else if ( bRightHasBarrier && bRightCornerSolid && !bRightCornerOccupied )
								{
									ExportFrameEdge( 8, ivPos, ivAngles, limit, pStrExport );
								}
								else if ( bLeftHasBarrier && bLeftCornerSolid && !bLeftCornerOccupied )
								{
									ExportFrameEdge( 4, ivPos, ivAngles, limit, pStrExport );
								}
							}

							ivUp = mtxAxisAngle * ivUp;
						}
					}
				}
			}
		}
	}

	QString strTargetName = m_pItemData->m_strTargetName + QString::number( GetID() ) + "-lighting";
	VMFEntityGenericHeader( "info_lighting", strTargetName, limit, pStrExport );
	if ( pStrExport != NULL )
	{
		QVector3D vTargetPos = ( ivBestValidVoxelForLighting.ToQVector3D() + QVector3D( 0.5f, 0.5f, 0.5f ) - m_ivForward.ToQVector3D() * ( 0.5f - g_flFrameHalfWidth ) ) * 128.0f;
		*pStrExport += VMFQVector3D( "origin", vTargetPos, 1 );
		*pStrExport += VMFEntityFooter();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export a single frame edge instance at voxel pos and orientation
//-----------------------------------------------------------------------------
void CItemBarrierAnchor::ExportFrameEdge( int nInstanceIndex, const IntVector3D &ivPos, const IntVector3D &ivAngles, ExportLimitData_t &limit, QString *pStrExport ) const
{
	VMFEntityInstanceHeader( this, nInstanceIndex, m_pItemData->m_strTargetName, GetID(), limit, pStrExport );
	if ( pStrExport != NULL )
	{
		IntVector3D ivHammerPos = ivPos * 128 + m_pItemData->m_ivExportOffset;
		*pStrExport += VMFIntVector3D( "origin", ivHammerPos, 1 );
		*pStrExport += VMFIntVector3D( "angles", ivAngles, 1 );
		*pStrExport += VMFEntityFooter();
	}
}
