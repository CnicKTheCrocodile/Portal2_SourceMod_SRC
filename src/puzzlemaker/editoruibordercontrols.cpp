//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Viewport border camera controls (Pan, Zoom, Orbit) for editor UI
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruibordercontrols.h"
#include "editoruimanager.h"
#include "editoruimainmenu.h"
#include "editoruipalette.h"
#include "editoruitoolbar.h"
#include "viewcolors.h"
#include "viewport.h"
#include "utils.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUIBorderControls::CEditorUIBorderControls( void )
	: CEditorUIPanel()
	, m_eMousedOverControl( BORD_NONE )
	, m_bDrawZoomBar( false )
	, m_flZoomEndTime( 0.0f )
{
	SetCanHaveFocus( false );
}

//-----------------------------------------------------------------------------
// Purpose: Load rounded corner edge texture
//-----------------------------------------------------------------------------
void CEditorUIBorderControls::LoadResources( void )
{
	m_uiRoundedEdge = GetViewport()->LoadOpenGLTexture( QString( "palette/menu_rounded_edge.png" ) );
}

//-----------------------------------------------------------------------------
// Purpose: Recompute border control hit regions and visual geometry on resize
//-----------------------------------------------------------------------------
void CEditorUIBorderControls::UpdateSize( int nViewportWidth, int nViewportHeight )
{
	m_nPanTopWidth = (int)( nViewportWidth / 3.65f );
	m_nPanTopHeight = nViewportHeight / 40;
	m_nPanTopX = nViewportWidth - m_nPanTopWidth;
	m_nPanTopY = 0;

	m_nPanRightWidth = nViewportHeight / 40;
	m_nPanRightHeight = ( nViewportHeight / 3 ) - ( nViewportHeight / 40 );
	m_nPanRightX = nViewportWidth - m_nPanRightWidth;
	m_nPanRightY = nViewportHeight / 40;

	m_nZoomWidth = nViewportHeight / 55;
	m_nZoomHeight = nViewportHeight / 3;
	m_nZoomX = nViewportWidth - m_nZoomWidth;
	m_nZoomY = nViewportHeight / 3;

	m_nZoomBarWidth = nViewportHeight / 40;
	m_nZoomBarX = nViewportWidth - m_nZoomBarWidth - m_nZoomWidth - ( nViewportHeight / 40 );
	m_nZoomBarMaxHeight = (int)( nViewportHeight * 0.8f );

	m_nOrbitBottomWidth = m_nPanTopWidth;
	m_nOrbitBottomHeight = nViewportHeight / 40;
	m_nOrbitBottomX = nViewportWidth - m_nOrbitBottomWidth;
	m_nOrbitBottomY = nViewportHeight - m_nOrbitBottomHeight;

	m_nOrbitRightWidth = nViewportHeight / 40;
	m_nOrbitRightHeight = nViewportHeight - m_nOrbitBottomHeight - m_nZoomHeight - m_nZoomY;
	m_nOrbitRightX = nViewportWidth - m_nOrbitRightWidth;
	m_nOrbitRightY = 2 * ( nViewportHeight / 3 );

	m_nThinBorderHeight = nViewportHeight / 130;

	int nToolbarX = g_pUIManager->GetToolbar()->GetXPos();
	int nToolbarWidth = g_pUIManager->GetToolbar()->GetWidth();
	m_nToolbarHeight = g_pUIManager->GetToolbar()->GetHeight();

	m_nThinBorderTopLeftStartX = g_pUIManager->GetMainMenu()->GetRightXPos();
	m_nThinBorderTopLeftEndX = nToolbarX;
	m_nThinBorderTopRightStartX = nToolbarX + nToolbarWidth;
	m_nThinBorderTopRightEndX = m_nPanTopX;

	m_nThinBorderLeftTopStartY = g_pUIManager->GetMainMenu()->GetBottomYPos();
	m_nThinBorderLeftTopEndY = g_pUIManager->GetPallete()->GetTopYPos();
	m_nThinBorderLeftBottomStartY = g_pUIManager->GetPallete()->GetBottomYPos();
	m_nThinBorderLeftBottomEndY = nViewportHeight - m_nThinBorderHeight;

	m_nRoundedEdgeX = m_nThinBorderHeight;
	m_nRoundedEdgeY = m_nThinBorderLeftTopStartY;
	m_nRoundedEdgeSize = 2 * m_nThinBorderHeight;
}

//-----------------------------------------------------------------------------
// Purpose: Render zoom indicator bar, thin frame borders, and pan/zoom/orbit strips
//-----------------------------------------------------------------------------
void CEditorUIBorderControls::Render( void )
{
	if ( m_bVisible && m_bEnabled )
	{
		CQP2EditorViewport *pViewport = GetViewport();
		ViewportViewState_t viewState = pViewport->GetViewState();

		if ( m_bDrawZoomBar || ( viewState == VIEW_ZOOM && g_nOpState == VWPT_PRESS_ZOOM ) )
		{
			int nZoomHeight = (int)( ( pViewport->GetZoomRatio() + 0.1f ) * m_nZoomBarMaxHeight );
			int nZoomBarY = ( pViewport->GetViewportHeight() / 2 ) - ( nZoomHeight / 2 );

			QColor zoomBarColor = BORDER_CONTROL_ACTIVE_COLOR;
			if ( g_nOpState != VWPT_PRESS_ZOOM )
			{
				zoomBarColor.setAlpha( m_nZoomBarAlpha );
			}

			pViewport->Draw2DQuadFilled( m_nZoomBarX, nZoomBarY, m_nZoomWidth, nZoomHeight, zoomBarColor );
		}

		float flAlphaScale = g_pUIManager->GetBorderAlphaScale();
		if ( flAlphaScale != 0.0f )
		{
			QColor normalColor = BORDER_CONTROL_NORMAL_COLOR;
			normalColor.setAlpha( (int)( normalColor.alpha() * flAlphaScale ) );

			QColor hoverColor = BORDER_CONTROL_HOVER_COLOR;
			hoverColor.setAlpha( (int)( hoverColor.alpha() * flAlphaScale ) );

			QColor activeColor = BORDER_CONTROL_ACTIVE_COLOR;
			activeColor.setAlpha( (int)( activeColor.alpha() * flAlphaScale ) );

			int nViewportWidth = pViewport->GetViewportWidth();
			int nViewportHeight = pViewport->GetViewportHeight();

			int nThinBorderAngle = (int)( m_nThinBorderHeight / BORDER_TRIANGLE_SLOPE_FACTOR );

			// Top-left thin border
			pViewport->Draw2DQuadFilled(
				m_nThinBorderTopLeftStartX, 0,
				m_nThinBorderTopLeftEndX - m_nThinBorderTopLeftStartX, m_nThinBorderHeight,
				normalColor );
			pViewport->Draw2DTriangleFilled(
				m_nThinBorderTopLeftStartX - nThinBorderAngle, m_nThinBorderHeight,
				m_nThinBorderTopLeftStartX, m_nThinBorderHeight,
				m_nThinBorderTopLeftStartX, 0,
				normalColor );
			pViewport->Draw2DTriangleFilled(
				m_nThinBorderTopLeftEndX, 0,
				m_nThinBorderTopLeftEndX, m_nThinBorderHeight,
				m_nThinBorderTopLeftEndX + nThinBorderAngle, m_nThinBorderHeight,
				normalColor );

			// Top-right thin border
			pViewport->Draw2DQuadFilled(
				m_nThinBorderTopRightStartX, 0,
				m_nThinBorderTopRightEndX - m_nThinBorderTopRightStartX, m_nThinBorderHeight,
				normalColor );
			pViewport->Draw2DTriangleFilled(
				m_nThinBorderTopRightStartX - nThinBorderAngle, m_nThinBorderHeight,
				m_nThinBorderTopRightStartX, m_nThinBorderHeight,
				m_nThinBorderTopRightStartX, 0,
				normalColor );
			pViewport->Draw2DTriangleFilled(
				m_nThinBorderTopRightEndX, 0,
				m_nThinBorderTopRightEndX, m_nThinBorderHeight,
				m_nThinBorderTopRightEndX + nThinBorderAngle, m_nThinBorderHeight,
				normalColor );

			// Bottom thin border
			pViewport->Draw2DQuadFilled(
				0, nViewportHeight - m_nThinBorderHeight,
				m_nOrbitBottomX, m_nThinBorderHeight,
				normalColor );
			pViewport->Draw2DTriangleFilled(
				m_nOrbitBottomX, nViewportHeight,
				m_nOrbitBottomX + nThinBorderAngle, nViewportHeight - m_nThinBorderHeight,
				m_nOrbitBottomX, nViewportHeight - m_nThinBorderHeight,
				normalColor );

			// Left-top thin border
			pViewport->Draw2DQuadFilled(
				0, m_nThinBorderLeftTopStartY,
				m_nThinBorderHeight, m_nThinBorderLeftTopEndY - m_nThinBorderLeftTopStartY,
				normalColor );
			pViewport->Draw2DTriangleFilled(
				0, m_nThinBorderLeftTopEndY,
				m_nThinBorderHeight, m_nThinBorderLeftTopEndY + nThinBorderAngle,
				m_nThinBorderHeight, m_nThinBorderLeftTopEndY,
				normalColor );

			// Left-bottom thin border
			pViewport->Draw2DQuadFilled(
				0, m_nThinBorderLeftBottomStartY,
				m_nThinBorderHeight, m_nThinBorderLeftBottomEndY - m_nThinBorderLeftBottomStartY,
				normalColor );
			pViewport->Draw2DTriangleFilled(
				0, m_nThinBorderLeftBottomStartY,
				m_nThinBorderHeight, m_nThinBorderLeftBottomStartY,
				m_nThinBorderHeight, m_nThinBorderLeftBottomStartY - nThinBorderAngle,
				normalColor );

			// Rounded inner corner below main menu bar
			pViewport->Draw2DTexturedQuad(
				m_nRoundedEdgeX, m_nRoundedEdgeY,
				m_nRoundedEdgeSize, m_nRoundedEdgeSize,
				m_uiRoundedEdge,
				normalColor );

			// Pan border control (top-right corner)
			QColor panColor = normalColor;
			if ( viewState == VIEW_PAN )
			{
				panColor = ( g_nOpState == VWPT_PRESS_PAN ) ? activeColor : hoverColor;
			}

			int nPanTopAngle = (int)( m_nPanTopHeight / BORDER_TRIANGLE_SLOPE_FACTOR );
			pViewport->Draw2DQuadFilled(
				m_nPanTopX + nPanTopAngle, m_nPanTopY,
				m_nPanTopWidth - nPanTopAngle, m_nPanTopHeight,
				panColor );
			pViewport->Draw2DTriangleFilled(
				m_nPanTopX + nPanTopAngle, m_nPanTopY + m_nPanTopHeight,
				m_nPanTopX + nPanTopAngle, m_nPanTopY,
				m_nPanTopX, m_nPanTopY,
				panColor );

			int nPanRightAngle = (int)( m_nPanRightWidth / BORDER_TRIANGLE_SLOPE_FACTOR );
			pViewport->Draw2DQuadFilled(
				m_nPanRightX, m_nPanRightY,
				m_nPanRightWidth, m_nPanRightHeight - nPanRightAngle,
				panColor );
			int nPanRightBottomY = m_nPanRightY + m_nPanRightHeight - nPanRightAngle;
			pViewport->Draw2DTriangleFilled(
				m_nPanRightX, nPanRightBottomY,
				nViewportWidth, nPanRightBottomY + nPanRightAngle,
				nViewportWidth, nPanRightBottomY,
				panColor );

			// Zoom border control (middle-right edge)
			QColor zoomColor = normalColor;
			if ( viewState == VIEW_ZOOM )
			{
				zoomColor = ( g_nOpState == VWPT_PRESS_ZOOM ) ? activeColor : hoverColor;
			}

			int nZoomAngle = (int)( m_nZoomWidth / BORDER_TRIANGLE_SLOPE_FACTOR );
			int nZoomY = m_nZoomY + 2 * nZoomAngle;
			int nZoomHeight = m_nZoomHeight - 4 * nZoomAngle;
			int nZoomBottomY = nZoomY + nZoomHeight;

			pViewport->Draw2DQuadFilled(
				m_nZoomX, nZoomY,
				m_nZoomWidth, nZoomHeight,
				zoomColor );
			pViewport->Draw2DTriangleFilled(
				m_nZoomX, nZoomY,
				nViewportWidth, nZoomY,
				nViewportWidth, nZoomY - nZoomAngle,
				zoomColor );
			pViewport->Draw2DTriangleFilled(
				m_nZoomX, nZoomBottomY,
				nViewportWidth, nZoomBottomY + nZoomAngle,
				nViewportWidth, nZoomBottomY,
				zoomColor );

			// Orbit border control (bottom-right corner)
			QColor orbitColor = normalColor;
			if ( viewState == VIEW_ORBIT )
			{
				orbitColor = ( g_nOpState == VWPT_PRESS_ORBIT ) ? BORDER_CONTROL_ACTIVE_COLOR : BORDER_CONTROL_HOVER_COLOR;
			}
			else if ( viewState == VIEW_ORBIT_BACKGROUND && g_nOpState == VWPT_PRESS_ORBIT )
			{
				orbitColor = BORDER_CONTROL_ACTIVE_COLOR;
			}

			int nOrbitRightAngle = (int)( m_nOrbitRightWidth / BORDER_TRIANGLE_SLOPE_FACTOR );
			int nOrbitRightTopY = m_nOrbitRightY + nOrbitRightAngle;
			pViewport->Draw2DQuadFilled(
				m_nOrbitRightX, nOrbitRightTopY,
				m_nOrbitRightWidth, m_nOrbitRightHeight - nOrbitRightAngle,
				orbitColor );
			pViewport->Draw2DTriangleFilled(
				m_nOrbitRightX, nOrbitRightTopY,
				nViewportWidth, nOrbitRightTopY,
				nViewportWidth, m_nOrbitRightY,
				orbitColor );

			int nOrbitBottomAngle = (int)( m_nOrbitBottomHeight / BORDER_TRIANGLE_SLOPE_FACTOR );
			pViewport->Draw2DQuadFilled(
				m_nOrbitBottomX + nOrbitBottomAngle, m_nOrbitBottomY,
				m_nOrbitBottomWidth - nOrbitBottomAngle, m_nOrbitBottomHeight,
				orbitColor );
			pViewport->Draw2DTriangleFilled(
				m_nOrbitBottomX, m_nOrbitBottomY + m_nOrbitBottomHeight,
				m_nOrbitBottomX + nOrbitBottomAngle, m_nOrbitBottomY + m_nOrbitBottomHeight,
				m_nOrbitBottomX + nOrbitBottomAngle, m_nOrbitBottomY,
				orbitColor );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Fade out the transient zoom indicator bar over time
//-----------------------------------------------------------------------------
void CEditorUIBorderControls::FrameUpdate( void )
{
	if ( m_flZoomEndTime > g_flCurTime )
	{
		m_flZoomEndTime -= (float)g_flDeltaTime;
		if ( m_flZoomEndTime < g_flCurTime + 1.0f )
		{
			m_nZoomBarAlpha = (int)( ( m_flZoomEndTime - g_flCurTime ) * BORDER_CONTROL_ACTIVE_COLOR.alpha() );
		}
	}

	if ( g_flCurTime >= m_flZoomEndTime )
	{
		m_bDrawZoomBar = false;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Determine which viewport border control lies under the cursor
//-----------------------------------------------------------------------------
ViewportBorderControls_t CEditorUIBorderControls::GetActiveBorderControl( int nMouseX, int nMouseY )
{
	m_eMousedOverControl = BORD_NONE;

	if ( IsPointInQuad( m_nPanTopX, m_nPanTopY, m_nPanTopWidth, m_nPanTopHeight, nMouseX, nMouseY ) ||
		 IsPointInQuad( m_nPanRightX, m_nPanRightY, m_nPanRightWidth, m_nPanRightHeight, nMouseX, nMouseY ) )
	{
		m_eMousedOverControl = BORD_PAN;
	}
	else if ( IsPointInQuad( m_nZoomX, m_nZoomY, m_nZoomWidth, m_nZoomHeight, nMouseX, nMouseY ) )
	{
		m_eMousedOverControl = BORD_ZOOM;
	}
	else if ( IsPointInQuad( m_nOrbitBottomX, m_nOrbitBottomY, m_nOrbitBottomWidth, m_nOrbitBottomHeight, nMouseX, nMouseY ) ||
			  IsPointInQuad( m_nOrbitRightX, m_nOrbitRightY, m_nOrbitRightWidth, m_nOrbitRightHeight, nMouseX, nMouseY ) )
	{
		m_eMousedOverControl = BORD_ORBIT;
	}
	else if ( IsPointInQuad( m_nThinBorderTopLeftStartX, 0, m_nThinBorderTopRightEndX - m_nThinBorderTopLeftStartX, 2 * m_nToolbarHeight, nMouseX, nMouseY ) )
	{
		m_eMousedOverControl = BORD_TOOLBAR;
	}

	return m_eMousedOverControl;
}

//-----------------------------------------------------------------------------
// Purpose: Show the transient zoom indicator bar after a zoom change
//-----------------------------------------------------------------------------
void CEditorUIBorderControls::SetZoomed( void )
{
	m_flZoomEndTime = (float)( g_flCurTime + 0.8f + 1.0f );
	m_bDrawZoomBar = true;
	m_nZoomBarAlpha = BORDER_CONTROL_ACTIVE_COLOR.alpha();
}
