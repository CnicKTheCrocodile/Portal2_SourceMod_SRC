//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Visual antline and indicator signage connection between items
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoritemconnectionantline.h"
#include "viewport.h"
#include "render_utils.h"

static const QColor ANTLINE_NORMAL_COLOR( 77, 238, 255, 225 );
static const QColor ANTLINE_HIGHLIGHT_COLOR( 255, 148, 0, 225 );

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorItemConnectionAntLine::CEditorItemConnectionAntLine( void )
{
	SetType( CONNECTION_STANDARD );
	m_bHighlight = false;
	ResetAntLine();
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorItemConnectionAntLine::~CEditorItemConnectionAntLine( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Mark this antline for recomputation
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::OnUpdate( void )
{
	ResetAntLine();
}

//-----------------------------------------------------------------------------
// Purpose: Returns true while antline pathfinding is still in progress
//-----------------------------------------------------------------------------
bool CEditorItemConnectionAntLine::ShouldFrameUpdate( void ) const
{
	return !m_bDoneFloodMap;
}

//-----------------------------------------------------------------------------
// Purpose: Step antline pathfinding across frames and build render path on completion
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::FrameUpdate( void )
{
	if ( !g_TestChamber.IsAntLineMapReady() )
		return;

	if ( m_bNeedsRecomputeAntLine )
	{
		RecomputeAntLine();
	}

	bool bDoneFloodMap = m_bDoneFloodMap;
	while ( !m_bDoneFloodMap && g_TestChamber.CanUpdateAntLine() )
	{
		FloodMap();
	}

	if ( bDoneFloodMap != m_bDoneFloodMap )
	{
		g_TestChamber.SetMaxAntLineCost( m_queueVector.size() - 1 );
		ComputeAntLinePath();
		ComputeRenderPath();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render the antline path and indicator signage/panels
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::Render( void )
{
	if ( !GetViewport()->IsGeometryEnabled( GEOMETRY_DECORATOR ) )
		return;

	QColor pathColor = m_bHighlight ? ANTLINE_HIGHLIGHT_COLOR : ANTLINE_NORMAL_COLOR;
	if ( m_RenderPath.size() == 0 &&
		 m_senderPanel.m_indicatorSignageType == INDICATOR_SIGNAGE_NONE &&
		 m_receiverPanel.m_indicatorSignageType == INDICATOR_SIGNAGE_NONE &&
		 m_receiverPanel.m_indicatorPanelType == INDICATOR_PANEL_NONE &&
		 ( GetSender()->GetSelectState() != SELECT_STATE_UNSELECTED ||
		   GetReceiver()->GetSelectState() != SELECT_STATE_UNSELECTED ) )
	{
		DrawConnectionLine( GetSender(), GetReceiver(), pathColor );
	}
	else
	{
		for ( int i = 0; i < m_RenderPath.size(); ++i )
		{
			DrawAntLine( m_RenderPath[i], pathColor );
		}

		DrawSignage( m_senderPanel );
		DrawSignage( m_receiverPanel );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Highlight or unhighlight this antline
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::Highlight( bool bHighlight )
{
	m_bHighlight = bHighlight;
}

//-----------------------------------------------------------------------------
// Purpose: Draw a single antline path segment (front solid/corner and back hollow)
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::DrawAntLine( const AntLinePath_t &path, const QColor &color )
{
	glColor4ub( color.red(), color.green(), color.blue(), color.alpha() );

	const QVector3D &vNormal = g_vSurfaceNormals[path.m_surfaceSide];
	QVector3D vecDir = path.m_vEnd - path.m_vStart;
	int nCircles = qRound( vecDir.length() * 8.0f );
	vecDir.normalize();

	QVector3D vHalfCircleOffset = QVector3D::crossProduct( vNormal, vecDir ) * 0.0625f;
	QVector3D vSurfaceOffset = vNormal * 0.01f;

	QVector3D v0 = path.m_vStart - vHalfCircleOffset + vSurfaceOffset;
	QVector3D v1 = path.m_vStart + vHalfCircleOffset + vSurfaceOffset;
	QVector3D v2 = path.m_vEnd + vHalfCircleOffset + vSurfaceOffset;
	QVector3D v3 = path.m_vEnd - vHalfCircleOffset + vSurfaceOffset;

	glPushMatrix();
	glEnable( GL_TEXTURE_2D );

	glBindTexture( GL_TEXTURE_2D, GetAntLineTextureManager()->GetIndicatorDotTexture( path.m_indicatorDotType ) );
	glBegin( GL_QUADS, 1 );
	glTexCoord2f( 0.0f, (float)nCircles );
	qglVertex( v3 );
	glTexCoord2f( 1.0f, (float)nCircles );
	qglVertex( v2 );
	glTexCoord2f( 1.0f, 0.0f );
	qglVertex( v1 );
	glTexCoord2f( 0.0f, 0.0f );
	qglVertex( v0 );
	glEnd();

	glBindTexture( GL_TEXTURE_2D, GetAntLineTextureManager()->GetIndicatorDotTexture( INDICATOR_DOT_HOLLOW ) );
	glBegin( GL_QUADS, 1 );
	glTexCoord2f( 0.0f, (float)nCircles );
	qglVertex( v0 );
	glTexCoord2f( 1.0f, (float)nCircles );
	qglVertex( v1 );
	glTexCoord2f( 1.0f, 0.0f );
	qglVertex( v2 );
	glTexCoord2f( 0.0f, 0.0f );
	qglVertex( v3 );
	glEnd();

	glDisable( GL_TEXTURE_2D );
	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Draw indicator check/timer panel and symbol signage quads
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::DrawSignage( const SignagePanel_t &panel )
{
	glPushMatrix();
	glEnable( GL_TEXTURE_2D );
	glColor4ub( 255, 255, 255, 255 );

	if ( panel.m_indicatorPanelType != INDICATOR_PANEL_NONE )
	{
		glBindTexture( GL_TEXTURE_2D, GetAntLineTextureManager()->GetIndicatorPanelTexture( panel.m_indicatorPanelType ) );
		QVector3D vSurfaceOffset = g_vSurfaceNormals[panel.m_panelPlane] * 0.02f;

		glBegin( GL_QUADS, 1 );
		glTexCoord2f( 0.0f, 1.0f );
		qglVertex( panel.m_panelQuad[0] + vSurfaceOffset );
		glTexCoord2f( 0.0f, 0.0f );
		qglVertex( panel.m_panelQuad[1] + vSurfaceOffset );
		glTexCoord2f( 1.0f, 0.0f );
		qglVertex( panel.m_panelQuad[2] + vSurfaceOffset );
		glTexCoord2f( 1.0f, 1.0f );
		qglVertex( panel.m_panelQuad[3] + vSurfaceOffset );
		glEnd();
	}

	if ( panel.m_indicatorSignageType != INDICATOR_SIGNAGE_NONE )
	{
		glBindTexture( GL_TEXTURE_2D, GetAntLineTextureManager()->GetIndicatorSignageTexture( panel.m_indicatorSignageType ) );
		QVector3D vSurfaceOffset = g_vSurfaceNormals[panel.m_SignagePlane] * 0.02f;

		glBegin( GL_QUADS, 1 );
		glTexCoord2f( 0.0f, 1.0f );
		qglVertex( panel.m_signageQuad[0] + vSurfaceOffset );
		glTexCoord2f( 0.0f, 0.0f );
		qglVertex( panel.m_signageQuad[1] + vSurfaceOffset );
		glTexCoord2f( 1.0f, 0.0f );
		qglVertex( panel.m_signageQuad[2] + vSurfaceOffset );
		glTexCoord2f( 1.0f, 1.0f );
		qglVertex( panel.m_signageQuad[3] + vSurfaceOffset );
		glEnd();
	}

	glDisable( GL_TEXTURE_2D );
	glPopMatrix();
}

//-----------------------------------------------------------------------------
// Purpose: Find the neighbor array index (0..3) matching a direction on a node's plane
//-----------------------------------------------------------------------------
int GetAntLineDirectionIndexToNeighborFromDir( AntLineNode_t *pNode, Orientation_t fromDir )
{
	int neighborDirectionIndex = -1;
	IntVector3D ivX, ivY;
	GetXYonPlane( pNode->m_pParentSurface->m_surfaceSide, ivX, ivY );
	ivX = GetPositiveNormal( ivX );
	ivY = GetPositiveNormal( ivY );

	IntVector3D ivToNeighborDir[4] =
	{
		ivX,
		ivY,
		-ivX,
		-ivY,
	};

	for ( int j = 0; j < 4; ++j )
	{
		if ( ivToNeighborDir[j] == g_ivSurfaceNormals[fromDir] )
		{
			neighborDirectionIndex = j;
		}
	}

	return neighborDirectionIndex;
}

//-----------------------------------------------------------------------------
// Purpose: Initialize flood-fill search or fallback to signage-only connection
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::RecomputeAntLine( void )
{
	g_TestChamber.ResetAntLineTempData();
	m_queueVector.clear();
	m_nCurrentQueueIndex = INT_MAX;
	m_nIteration = 0;
	m_bDoneFloodMap = false;

	ConnectionVisibility_t visibility = GetConnectionVisibility();
	CEditorItemBase *pReceiver = GetReceiver();
	CEditorItemBase *pSender = GetSender();

	if ( pSender->IsCollidingWith( pReceiver ) || visibility == CONNECTION_VISIBILITY_NONE )
	{
		m_AntLinePath.clear();
		m_RenderPath.clear();
		m_bNeedsRecomputeAntLine = false;
		m_bDoneFloodMap = true;
		m_senderPanel.Reset();
		m_receiverPanel.Reset();
		return;
	}

	bool bFoundSender = false;
	bool bFoundReceiver = false;

	const CEditorItemFactory::ItemTransformedOffsetConnectionPriorities_t &senderPriorities = pSender->GetTransformedConnectionPriorities();
	const CEditorItemFactory::ItemTransformedOffsetConnectionPriorities_t &receiverPriorities = pReceiver->GetTransformedConnectionPriorities();

	if ( visibility == CONNECTION_VISIBILITY_ANTLINE )
	{
		for ( int nSenderPriority = 0; nSenderPriority < senderPriorities.size(); ++nSenderPriority )
		{
			const CEditorItemFactory::ItemTransformedOffsetConnectionPointsVector_t &senderPointVector = senderPriorities[nSenderPriority];
			for ( int nSenderPointIndex = 0; nSenderPointIndex < senderPointVector.size(); ++nSenderPointIndex )
			{
				const CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &senderPoint = senderPointVector[nSenderPointIndex];
				if ( pSender->IsConnectionPointAvailable( nSenderPriority, nSenderPointIndex ) && senderPoint.IsValidPosition() )
				{
					AntLineNode_t *pSenderStartNode = g_TestChamber.GetAntLineNode( senderPoint.m_start.m_ivVoxelPos, senderPoint.m_start.m_planeSide, senderPoint.m_start.m_vPos );
					AntLineNode_t *pSenderOffsetNode = g_TestChamber.GetAntLineNode( senderPoint.m_offset.m_ivVoxelPos, senderPoint.m_offset.m_planeSide, senderPoint.m_offset.m_vPos );
					if ( pSenderStartNode != NULL && pSenderOffsetNode != NULL )
					{
						Orientation_t dirToNeighbor = NormalSurface( -senderPoint.m_start.m_ivDir );
						int neighborDirectionIndex = GetAntLineDirectionIndexToNeighborFromDir( pSenderStartNode, dirToNeighbor );
						Orientation_t fromDir = GetOppositeSide( dirToNeighbor );

						AntLineNode_t *pNode = pSenderStartNode;
						while ( pNode != pSenderOffsetNode && g_TestChamber.IsValidAntLineNode( pNode ) )
						{
							pNode->m_bProcessed = true;
							pNode->m_nCost = 0;
							pNode->m_fromDir = fromDir;
							pNode->m_pFrom = pNode->m_neighborNodes[neighborDirectionIndex];
							pNode = pNode->m_pFrom;
						}

						if ( pNode == pSenderOffsetNode )
						{
							bFoundSender = true;
						}
					}
				}
			}
		}

		if ( bFoundSender )
		{
			while ( m_nCurrentPriority < receiverPriorities.size() && !bFoundReceiver )
			{
				const CEditorItemFactory::ItemTransformedOffsetConnectionPointsVector_t &receiverPointVector = receiverPriorities[m_nCurrentPriority];
				for ( int i = 0; i < receiverPointVector.size(); ++i )
				{
					const CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &receiverPoint = receiverPointVector[i];
					if ( pReceiver->IsConnectionPointAvailable( m_nCurrentPriority, i ) && receiverPoint.IsValidPosition() )
					{
						AntLineNode_t *pReceiverStartNode = g_TestChamber.GetAntLineNode( receiverPoint.m_start.m_ivVoxelPos, receiverPoint.m_start.m_planeSide, receiverPoint.m_start.m_vPos );
						AntLineNode_t *pReceiverOffsetNode = g_TestChamber.GetAntLineNode( receiverPoint.m_offset.m_ivVoxelPos, receiverPoint.m_offset.m_planeSide, receiverPoint.m_offset.m_vPos );
						if ( pReceiverStartNode != NULL && pReceiverOffsetNode != NULL )
						{
							Orientation_t dirToNeighbor = NormalSurface( -receiverPoint.m_start.m_ivDir );
							pReceiverStartNode->m_nCost = 0;
							int neighborDirectionIndex = GetAntLineDirectionIndexToNeighborFromDir( pReceiverStartNode, dirToNeighbor );

							AntLineNode_t *pNode = pReceiverStartNode;
							bool bAlreadyProcessed = false;
							while ( pNode != pReceiverOffsetNode )
							{
								if ( !g_TestChamber.IsValidAntLineNode( pNode ) )
									break;

								bAlreadyProcessed = pNode->m_bProcessed;
								pNode = pNode->m_neighborNodes[neighborDirectionIndex];
								if ( bAlreadyProcessed )
									break;
							}

							if ( pNode == pReceiverOffsetNode )
							{
								if ( !bAlreadyProcessed )
								{
									while ( pReceiverStartNode != pReceiverOffsetNode )
									{
										pReceiverStartNode->m_bProcessed = true;
										pReceiverStartNode->m_fromDir = dirToNeighbor;
										AntLineNode_t *pNextNode = pReceiverStartNode->m_neighborNodes[neighborDirectionIndex];
										pNextNode->m_pFrom = pReceiverStartNode;
										pNextNode->m_nCost = pReceiverStartNode->m_nCost + 1;
										pReceiverStartNode = pNextNode;
									}

									pReceiverStartNode->m_fromDir = NormalSurface( -receiverPoint.m_offset.m_ivDir );
								}

								if ( m_queueVector.size() <= pReceiverStartNode->m_nCost )
								{
									m_queueVector.resize( pReceiverStartNode->m_nCost + 1 );
								}

								if ( pReceiverStartNode->m_nCost < m_nCurrentQueueIndex )
								{
									m_nCurrentQueueIndex = pReceiverStartNode->m_nCost;
								}

								m_queueVector[pReceiverStartNode->m_nCost].push_back( pReceiverStartNode );
								bFoundReceiver = true;
							}
						}
					}
				}

				if ( !bFoundReceiver )
				{
					++m_nCurrentPriority;
				}
			}
		}
	}

	if ( !bFoundSender || !bFoundReceiver )
	{
		m_bDoneFloodMap = true;
		m_AntLinePath.clear();
		m_RenderPath.clear();
		m_receiverPanel.Reset();
		m_senderPanel.Reset();

		bool bFoundReceiverPoint = false;
		int nReceiverPriority = -1;
		int nReceiverPointIndex = -1;
		for ( int nPriority = 0; nPriority < receiverPriorities.size() && !bFoundReceiverPoint; ++nPriority )
		{
			const CEditorItemFactory::ItemTransformedOffsetConnectionPointsVector_t &pointVec = receiverPriorities[nPriority];
			for ( int nPointIndex = 0; nPointIndex < pointVec.size() && !bFoundReceiverPoint; ++nPointIndex )
			{
				if ( pReceiver->IsConnectionPointAvailable( nPriority, nPointIndex ) )
				{
					const CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &pt = pointVec[nPointIndex];
					bFoundReceiverPoint = g_TestChamber.IsValidAntLinePosition( pt.m_start.m_ivVoxelPos, pt.m_start.m_planeSide, pt.m_start.m_vPos );
					if ( bFoundReceiverPoint )
					{
						nReceiverPriority = nPriority;
						nReceiverPointIndex = nPointIndex;
					}
				}
			}
		}

		bool bFoundSenderPoint = false;
		int nSenderPriority = -1;
		int nSenderPointIndex = -1;
		for ( int nPriority = 0; nPriority < senderPriorities.size() && !bFoundSenderPoint; ++nPriority )
		{
			const CEditorItemFactory::ItemTransformedOffsetConnectionPointsVector_t &pointVec = senderPriorities[nPriority];
			for ( int nPointIndex = 0; nPointIndex < pointVec.size() && !bFoundSenderPoint; ++nPointIndex )
			{
				if ( pSender->IsConnectionPointAvailable( nPriority, nPointIndex ) )
				{
					const CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &pt = pointVec[nPointIndex];
					bFoundSenderPoint = g_TestChamber.IsValidAntLinePosition( pt.m_start.m_ivVoxelPos, pt.m_start.m_planeSide, pt.m_start.m_vPos );
					if ( bFoundSenderPoint )
					{
						nSenderPriority = nPriority;
						nSenderPointIndex = nPointIndex;
					}
				}
			}
		}

		if ( bFoundReceiverPoint || bFoundSenderPoint )
		{
			IndicatorPanelType_t panelType = GetIndicatorPanelType();
			IndicatorSignageType_t signageType = GetAntLineTextureManager()->GetIndicatorSignageType();

			if ( bFoundReceiverPoint )
			{
				const CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &receiverPt = receiverPriorities[nReceiverPriority][nReceiverPointIndex];
				m_receiverPanel.Init( signageType, panelType, receiverPt.m_start.m_vPos, receiverPt.m_start.m_vSignageOffset, receiverPt.m_start.m_ivVoxelPos, receiverPt.m_start.m_planeSide, receiverPt.m_start.m_ivDir );
				pReceiver->ConnectItemToConnectionPoint( pSender, nReceiverPriority, nReceiverPointIndex );
			}

			if ( bFoundSenderPoint )
			{
				const CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &senderPt = senderPriorities[nSenderPriority][nSenderPointIndex];
				m_senderPanel.Init( signageType, INDICATOR_PANEL_NONE, senderPt.m_start.m_vPos, senderPt.m_start.m_vSignageOffset, senderPt.m_start.m_ivVoxelPos, senderPt.m_start.m_planeSide, senderPt.m_start.m_ivDir );
				pSender->ConnectItemToConnectionPoint( pReceiver, nSenderPriority, nSenderPointIndex );
			}
		}
	}

	m_bNeedsRecomputeAntLine = false;
}

//-----------------------------------------------------------------------------
// Purpose: Prepend an antline path segment expanded by half a dot on each end
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::AddAntLinePathSegment( const QVector3D &vStart, const QVector3D &vEnd, Orientation_t side, IndicatorDotType_t indicatorType )
{
	QVector3D vDir;
	if ( NearEnough( vStart, vEnd, 0.01f ) )
	{
		IntVector3D ivX, ivY;
		GetXYonPlane( side, ivX, ivY );
		vDir = ivX.ToQVector3D();
	}
	else
	{
		vDir = ( vEnd - vStart ).normalized();
	}

	QVector3D vHalfDot = vDir * 0.0625f;
	m_AntLinePath.push_front( AntLinePath_t( vStart - vHalfDot, vEnd + vHalfDot, side, indicatorType ) );
}

//-----------------------------------------------------------------------------
// Purpose: Get the indicator panel type at the receiver end
//-----------------------------------------------------------------------------
IndicatorPanelType_t CEditorItemConnectionAntLine::GetEndPanelIndicatorType( void ) const
{
	return m_receiverPanel.m_indicatorPanelType;
}

//-----------------------------------------------------------------------------
// Purpose: Determine the indicator panel type based on sender timer and receiver inputs
//-----------------------------------------------------------------------------
IndicatorPanelType_t CEditorItemConnectionAntLine::GetIndicatorPanelType( void )
{
	CEditorItemBase *pSender = GetSender();
	CEditorItemBase *pReceiver = GetReceiver();
	QString strTimer = pSender->GetPropertyValue( ITEM_PROPERTY_TIMER_DELAY );

	if ( strTimer.length() == 0 || strTimer == "0" )
	{
		if ( pReceiver->GetInputCountForType( GetType() ) >= 2 ||
			 pReceiver->m_pItemData->m_strType == "ITEM_EXIT_DOOR" ||
			 pReceiver->m_pItemData->m_strType == "ITEM_COOP_EXIT_DOOR" )
		{
			return INDICATOR_PANEL_UNCHECKED;
		}
		return INDICATOR_PANEL_NONE;
	}
	else
	{
		if ( pReceiver->m_pItemData->m_strType == "ITEM_DROPPER_CUBE" &&
			 pReceiver->GetInputCountForType( CONNECTION_STANDARD ) == 1 )
		{
			return INDICATOR_PANEL_NONE;
		}
		return INDICATOR_PANEL_TIMER;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Reconstruct the antline segment list from the completed flood map
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::ComputeAntLinePath( void )
{
	m_AntLinePath.clear();

	CEditorItemBase *pSender = GetSender();
	CEditorItemBase *pReceiver = GetReceiver();

	int nMaxCost = m_queueVector.size();
	AntLineNode_t *pStartNode = NULL;
	int nSenderPriority = -1;
	int nSenderPointIndex = -1;

	const CEditorItemFactory::ItemTransformedOffsetConnectionPriorities_t &senderPriorities = pSender->GetTransformedConnectionPriorities();
	for ( int nPriority = 0; nPriority < senderPriorities.size() && pStartNode == NULL; ++nPriority )
	{
		const CEditorItemFactory::ItemTransformedOffsetConnectionPointsVector_t &senderPointVector = senderPriorities[nPriority];
		for ( int nPointIndex = 0; nPointIndex < senderPointVector.size(); ++nPointIndex )
		{
			const CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &senderPoint = senderPointVector[nPointIndex];
			if ( pSender->IsConnectionPointAvailable( nPriority, nPointIndex ) && senderPoint.IsValidPosition() )
			{
				AntLineNode_t *pNode = g_TestChamber.GetAntLineNode( senderPoint.m_offset.m_ivVoxelPos, senderPoint.m_offset.m_planeSide, senderPoint.m_offset.m_vPos );
				if ( pNode != NULL && pNode->m_bProcessed && pNode->m_nCost < nMaxCost )
				{
					nMaxCost = pNode->m_nCost;
					pStartNode = pNode;
					nSenderPriority = nPriority;
					nSenderPointIndex = nPointIndex;
				}
			}
		}
	}

	if ( pStartNode == NULL )
	{
		++m_nCurrentPriority;
		m_bNeedsRecomputeAntLine = true;
		m_bDoneFloodMap = false;
		return;
	}

	const CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &senderPoint = senderPriorities[nSenderPriority][nSenderPointIndex];
	AntLineNode_t *pFinalNode = g_TestChamber.GetAntLineNode( senderPoint.m_start.m_ivVoxelPos, senderPoint.m_start.m_planeSide, senderPoint.m_start.m_vPos );
	if ( pFinalNode == NULL )
	{
		++m_nCurrentPriority;
		m_bNeedsRecomputeAntLine = true;
		m_bDoneFloodMap = false;
		return;
	}

	m_senderPanel.Reset();
	m_receiverPanel.Reset();

	int nReceiverPriority = -1;
	int nReceiverPointIndex = -1;

	AntLineNode_t *pEndNode = pFinalNode;
	AntLineNode_t *pPreviousNode = NULL;

	const CEditorItemFactory::ItemTransformedOffsetConnectionPriorities_t &receiverPriorities = pReceiver->GetTransformedConnectionPriorities();

	while ( pEndNode != NULL )
	{
		if ( pPreviousNode == pEndNode->m_pFrom )
		{
			m_bNeedsRecomputeAntLine = false;
			m_bDoneFloodMap = true;
			return;
		}

		if ( pEndNode->m_pFrom != NULL )
		{
			if ( pEndNode == pEndNode->m_pFrom )
			{
				pEndNode->m_pFrom = NULL;
			}
		}
		else
		{
			bool bFound = false;
			for ( int nPriority = 0; nPriority < receiverPriorities.size() && !bFound; ++nPriority )
			{
				const CEditorItemFactory::ItemTransformedOffsetConnectionPointsVector_t &receiverPointVector = receiverPriorities[nPriority];
				for ( int nPointIndex = 0; nPointIndex < receiverPointVector.size() && !bFound; ++nPointIndex )
				{
					if ( pReceiver->IsConnectionPointAvailable( nPriority, nPointIndex ) )
					{
						if ( NearEnough( receiverPointVector[nPointIndex].m_start.m_vPos, pEndNode->m_vPos, 0.01f ) )
						{
							nReceiverPriority = nPriority;
							nReceiverPointIndex = nPointIndex;
							bFound = true;
						}
					}
				}
			}
		}

		pPreviousNode = pEndNode;
		pEndNode = pEndNode->m_pFrom;
	}

	const CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t &receiverPoint = receiverPriorities[nReceiverPriority][nReceiverPointIndex];
	AntLineNode_t *pNode = pFinalNode;
	pPreviousNode = NULL;

	while ( pNode != NULL )
	{
		Orientation_t fromDir = pNode->m_fromDir;
		Orientation_t surfaceSide = pNode->m_pParentSurface->m_surfaceSide;
		const QVector3D &vStart = pNode->m_vPos;

		bool bIsCorner = ( pPreviousNode == NULL ) ||
						 ( fromDir != pPreviousNode->m_fromDir &&
						   fromDir != pPreviousNode->m_pParentSurface->m_surfaceSide &&
						   fromDir != GetOppositeSide( pPreviousNode->m_pParentSurface->m_surfaceSide ) );

		if ( bIsCorner )
		{
			AddAntLinePathSegment( vStart, vStart, surfaceSide, INDICATOR_DOT_CORNER );
			pNode->m_bAntLineX = true;
			pNode->m_bAntLineY = true;
			pPreviousNode = pNode;
			pNode = pNode->m_pFrom;
		}
		else
		{
			IntVector3D ivX, ivY;
			GetXYonPlane( pNode->m_pParentSurface->m_surfaceSide, ivX, ivY );
			bool bAntLineX = ( IntVector3D::dotProduct( ivX, g_ivSurfaceNormals[fromDir] ) != 0 );
			bool bAntLineY = ( IntVector3D::dotProduct( ivY, g_ivSurfaceNormals[fromDir] ) != 0 );

			while ( pNode != NULL && pNode->m_pParentSurface->m_surfaceSide == surfaceSide && pNode->m_fromDir == fromDir )
			{
				pNode->m_bAntLineX = bAntLineX;
				pNode->m_bAntLineY = bAntLineY;
				pPreviousNode = pNode;
				pNode = pNode->m_pFrom;
			}

			AddAntLinePathSegment( vStart, pPreviousNode->m_vPos, surfaceSide, INDICATOR_DOT_FULL );

			if ( pNode == NULL )
			{
				m_receiverPanel.Init( INDICATOR_SIGNAGE_NONE, GetIndicatorPanelType(), receiverPoint.m_start.m_vPos, receiverPoint.m_start.m_vSignageOffset, receiverPoint.m_start.m_ivVoxelPos, receiverPoint.m_start.m_planeSide, receiverPoint.m_start.m_ivDir );
			}
		}
	}

	pSender->ConnectItemToConnectionPoint( pReceiver, nSenderPriority, nSenderPointIndex );
	pReceiver->ConnectItemToConnectionPoint( pSender, nReceiverPriority, nReceiverPointIndex );
}

//-----------------------------------------------------------------------------
// Purpose: Copy computed antline path into render path
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::ComputeRenderPath( void )
{
	m_RenderPath.clear();
	for ( int i = 0; i < m_AntLinePath.size(); ++i )
	{
		m_RenderPath.push_back( m_AntLinePath[i] );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Reset antline pathfinding state
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::ResetAntLine( void )
{
	m_AntLinePath.clear();
	m_nCurrentPriority = 0;
	m_bNeedsRecomputeAntLine = true;
	m_bDoneFloodMap = false;
}

//-----------------------------------------------------------------------------
// Purpose: Check if an antline moving in ivDirection can cross from pNode to pNeighborNode
//-----------------------------------------------------------------------------
bool CanCrossNode( const IntVector3D &ivDirection, AntLineNode_t *pNode, AntLineNode_t *pNeighborNode )
{
	IntVector3D ivX, ivY;
	Orientation_t surfaceSide = pNode->m_pParentSurface->m_surfaceSide;
	GetXYonPlane( surfaceSide, ivX, ivY );

	if ( ( !pNode->m_bAntLineX || IntVector3D::dotProduct( ivDirection, ivX ) == 0 ) &&
		 ( !pNode->m_bAntLineY || IntVector3D::dotProduct( ivDirection, ivY ) == 0 ) )
	{
		const IntVector3D &ivNeighborDir = ( surfaceSide == pNeighborNode->m_pParentSurface->m_surfaceSide )
			? ivDirection
			: g_ivSurfaceNormals[surfaceSide];

		IntVector3D ivNeighborX, ivNeighborY;
		GetXYonPlane( pNeighborNode->m_pParentSurface->m_surfaceSide, ivNeighborX, ivNeighborY );

		// Matches original binary (checks ivX/ivY rather than ivNeighborX/ivNeighborY)
		if ( ( !pNeighborNode->m_bAntLineX || IntVector3D::dotProduct( ivNeighborDir, ivX ) == 0 ) &&
			 ( !pNeighborNode->m_bAntLineY || IntVector3D::dotProduct( ivNeighborDir, ivY ) == 0 ) )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Advance bucket-queue Dijkstra flood fill by one node
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::FloodMap( void )
{
	while ( m_nCurrentQueueIndex < m_queueVector.size() && m_queueVector[m_nCurrentQueueIndex].size() == 0 )
	{
		++m_nCurrentQueueIndex;
	}

	if ( m_nCurrentQueueIndex >= m_queueVector.size() )
	{
		m_bDoneFloodMap = true;
		return;
	}

	if ( m_queueVector[m_nCurrentQueueIndex].size() > 0 )
	{
		AntLineNode_t *pCurrentNode = m_queueVector[m_nCurrentQueueIndex].last();
		m_queueVector[m_nCurrentQueueIndex].pop_back();
		++m_nIteration;

		if ( !pCurrentNode->m_bProcessed )
		{
			Orientation_t currentSurfaceSide = pCurrentNode->m_pParentSurface->m_surfaceSide;
			const IntVector3D &ivCurrentFromDir = g_ivSurfaceNormals[pCurrentNode->m_fromDir];
			const IntVector3D &ivCurrentNormal = g_ivSurfaceNormals[currentSurfaceSide];

			IntVector3D ivX, ivY;
			GetXYonPlane( currentSurfaceSide, ivX, ivY );

			IntVector3D ivDir[4] =
			{
				ivX,
				ivY,
				-ivX,
				-ivY,
			};

			for ( int i = 0; i < 4; ++i )
			{
				if ( ivCurrentFromDir != -ivDir[i] )
				{
					int nCost = ( ivCurrentFromDir == ivDir[i] ) ? 1 : 10;
					AntLineNode_t *pNeighborNode = pCurrentNode->m_neighborNodes[i];
					int nNewCost = pCurrentNode->m_nCost + nCost;

					if ( pNeighborNode != NULL &&
						 !pNeighborNode->m_bProcessed &&
						 nNewCost < pNeighborNode->m_nCost &&
						 CanCrossNode( ivDir[i], pCurrentNode, pNeighborNode ) )
					{
						Orientation_t neighborSurfaceSide = pNeighborNode->m_pParentSurface->m_surfaceSide;
						Orientation_t neighborFromDir = INVALID_ORIENTATION;

						if ( neighborSurfaceSide == currentSurfaceSide )
						{
							neighborFromDir = NormalSurface( ivDir[i] );
						}
						else
						{
							const IntVector3D &ivNeighborNormal = g_ivSurfaceNormals[neighborSurfaceSide];
							if ( ivNeighborNormal == -ivDir[i] )
							{
								neighborFromDir = NormalSurface( ivCurrentNormal );
							}
							else if ( ivNeighborNormal == ivDir[i] )
							{
								neighborFromDir = NormalSurface( -ivCurrentNormal );
							}
						}

						pNeighborNode->m_fromDir = neighborFromDir;
						pNeighborNode->m_pFrom = pCurrentNode;
						pNeighborNode->m_nCost = nNewCost;

						if ( nNewCost >= m_queueVector.size() )
						{
							m_queueVector.resize( nNewCost + 1 );
						}

						m_queueVector[pNeighborNode->m_nCost].push_back( pNeighborNode );
					}
				}
			}

			pCurrentNode->m_bProcessed = true;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Export antline dot overlays and indicator signage overlays to VMF
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::Export( ExportLimitData_t &exportLimit, QString *pOutput )
{
	QString strTargetName = QString( "@" ) + m_pSender->m_pItemData->m_strTargetName + QString::number( m_pSender->GetID() ) + "_indicator";

	for ( int i = 0; i < m_AntLinePath.size(); ++i )
	{
		ExportIndicatorDotOverlay( m_AntLinePath[i], strTargetName, exportLimit, pOutput );
	}

	ExportIndicatorSignageOverlay( m_senderPanel, strTargetName, exportLimit, pOutput );
	ExportIndicatorSignageOverlay( m_receiverPanel, strTargetName, exportLimit, pOutput );
}

//-----------------------------------------------------------------------------
// Purpose: Export a single antline path segment as an info_overlay
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::ExportIndicatorDotOverlay( const AntLinePath_t &path, const QString &strTargetName, ExportLimitData_t &exportLimit, QString *pOutput )
{
	QVector3D vecStart = path.m_vStart * 128.0f;
	QVector3D vecEnd = path.m_vEnd * 128.0f;

	OverlayData_t overlay;
	overlay.m_strTargetName = strTargetName;
	overlay.m_strMaterial = GetAntLineTextureManager()->GetIndicatorDotMaterial( path.m_indicatorDotType );

	QVector3D vecDir = vecEnd - vecStart;
	float flLength = vecDir.length();

	overlay.m_ivCenter = IntVector3D( 0, 0, 0 );
	overlay.m_ivDimensions = IntVector3D( 16, (int)flLength, 0 );
	overlay.m_nRotation = 0;

	QVector2D vecUV( ( path.m_indicatorDotType == INDICATOR_DOT_FULL ) ? 0.25f : 1.0f, flLength * 0.0625f );

	QVector3D vecOrigin = vecStart + ( vecDir * 0.5f );
	IntVector3D ivCenter = IntVector3D::FromQVector3D( vecOrigin );

	vecDir.normalize();
	IntVector3D ivForward = IntVector3D::FromQVector3D( vecDir );

	VMFOverlay( overlay, ivCenter, g_ivSurfaceNormals[path.m_surfaceSide], ivForward, vecUV, exportLimit, pOutput );
}

//-----------------------------------------------------------------------------
// Purpose: Export a signage symbol quad as an info_overlay
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::ExportIndicatorSignageOverlay( const SignagePanel_t &panel, const QString &strTargetName, ExportLimitData_t &exportLimit, QString *pOutput )
{
	if ( panel.m_indicatorSignageType == INDICATOR_SIGNAGE_NONE )
		return;

	QVector3D vecStart = panel.m_signageQuad[0] * 128.0f;
	QVector3D vecEnd = panel.m_signageQuad[2] * 128.0f;

	OverlayData_t overlay;
	overlay.m_strTargetName = strTargetName;
	overlay.m_strMaterial = GetAntLineTextureManager()->GetIndicatorSignageMaterial( panel.m_indicatorSignageType );
	overlay.m_ivCenter = IntVector3D( 0, 0, 0 );
	overlay.m_ivDimensions = IntVector3D( 32, 32, 0 );
	overlay.m_nRotation = 0;

	QVector3D vecOrigin = ( vecStart + vecEnd ) * 0.5f;
	IntVector3D ivCenter = IntVector3D::ApproximateQVector3D_Round( vecOrigin );

	QVector3D vecForward = ( panel.m_signageQuad[0] - panel.m_signageQuad[1] ).normalized();
	IntVector3D ivForward = IntVector3D::FromQVector3D( vecForward );

	VMFOverlay( overlay, ivCenter, g_ivSurfaceNormals[panel.m_SignagePlane], ivForward, QVector2D( 1.0f, 1.0f ), exportLimit, pOutput );
}

//-----------------------------------------------------------------------------
// Purpose: Create the temporary indicator panel item for VMF export
//-----------------------------------------------------------------------------
CEditorItemBase *CEditorItemConnectionAntLine::CreateIndicatorPanelItem( void )
{
	IndicatorPanelType_t panelType = m_receiverPanel.m_indicatorPanelType;
	if ( panelType == INDICATOR_PANEL_NONE )
		return NULL;

	QString strPanelName;
	bool bIsTimer = false;
	if ( panelType == INDICATOR_PANEL_UNCHECKED )
	{
		strPanelName = QString( "ITEM_INDICATOR_PANEL" );
	}
	else if ( panelType == INDICATOR_PANEL_TIMER )
	{
		strPanelName = QString( "ITEM_INDICATOR_PANEL_TIMER" );
		bIsTimer = true;
	}

	QVector3D vPanelCenter = ( m_receiverPanel.m_panelQuad[0] + m_receiverPanel.m_panelQuad[2] ) * 0.5f;
	const IntVector3D &ivSurfaceNormal = g_ivSurfaceNormals[m_receiverPanel.m_panelPlane];
	QVector3D vPanelLocalPos = vPanelCenter - GetCenterOnPlane( m_receiverPanel.m_ivPanelVoxelPos, ivSurfaceNormal );

	IntVector3D ivX, ivY;
	GetXYonPlane( m_receiverPanel.m_panelPlane, ivX, ivY );

	IntVector3D ivAngles;
	VectorAngles( ivY, ivSurfaceNormal, ivAngles );

	CEditorItemBase *pPanel = g_ItemManager.CreateItem( strPanelName, m_receiverPanel.m_ivPanelVoxelPos, ivAngles );
	pPanel->SetLocalPos( vPanelLocalPos );

	if ( bIsTimer )
	{
		pPanel->SetPropertyValue( ITEM_PROPERTY_IS_PANEL_TIMER, QString( "1" ) );
		pPanel->SetPropertyValue( ITEM_PROPERTY_TIMER_DELAY, m_pSender->GetPropertyValue( ITEM_PROPERTY_TIMER_DELAY ) );
	}
	else
	{
		pPanel->SetPropertyValue( ITEM_PROPERTY_IS_PANEL_TIMER, QString( "0" ) );
	}

	return pPanel;
}

//-----------------------------------------------------------------------------
// Purpose: Shift rendered antline paths and signage quads when the chamber moves
//-----------------------------------------------------------------------------
void CEditorItemConnectionAntLine::OnWorldMoved( const IntVector3D &ivOffset )
{
	QVector3D vDirection = ivOffset.ToQVector3D();

	for ( int i = 0; i < m_RenderPath.size(); ++i )
	{
		AntLinePath_t &path = m_RenderPath[i];
		path.m_vStart += vDirection;
		path.m_vEnd += vDirection;
	}

	for ( int i = 0; i < 4; ++i )
	{
		m_senderPanel.m_panelQuad[i] += vDirection;
		m_senderPanel.m_signageQuad[i] += vDirection;
		m_receiverPanel.m_panelQuad[i] += vDirection;
		m_receiverPanel.m_signageQuad[i] += vDirection;
	}

	m_senderPanel.m_ivPanelVoxelPos += ivOffset;
	m_receiverPanel.m_ivPanelVoxelPos += ivOffset;
}

//-----------------------------------------------------------------------------
// Purpose: Effective visibility is the more restrictive of sender and receiver
//-----------------------------------------------------------------------------
ConnectionVisibility_t CEditorItemConnectionAntLine::GetConnectionVisibility( void ) const
{
	return qMax( GetSender()->GetConnectionVisibility(), GetReceiver()->GetConnectionVisibility() );
}
