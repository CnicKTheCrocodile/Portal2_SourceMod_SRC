//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Viewport border camera controls (Pan, Zoom, Orbit) for editor UI
//
//==========================================================================//

#ifndef EDITORUIBORDERCONTROLS_H
#define EDITORUIBORDERCONTROLS_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruipanel.h"
#include "viewportstate.h"

static const float BORDER_TRIANGLE_SLOPE_FACTOR = 0.9659258f;

class CEditorUIBorderControls : public CEditorUIPanel
{
public:
	CEditorUIBorderControls( void );

	virtual void LoadResources( void );
	virtual void UpdateSize( int nViewportWidth, int nViewportHeight );
	virtual void Render( void );
	virtual void FrameUpdate( void );

	void SetZoomed( void );
	ViewportBorderControls_t GetActiveBorderControl( int nMouseX, int nMouseY );

private:
	bool IsMouseInControl( ViewportBorderControls_t control ) { return ( m_eMousedOverControl == control ); }

	ViewportBorderControls_t	m_eMousedOverControl;
	int							m_nThinBorderHeight;
	int							m_nThinBorderTopLeftStartX;
	int							m_nThinBorderTopLeftEndX;
	int							m_nThinBorderTopRightStartX;
	int							m_nThinBorderTopRightEndX;
	int							m_nThinBorderLeftTopStartY;
	int							m_nThinBorderLeftTopEndY;
	int							m_nThinBorderLeftBottomStartY;
	int							m_nThinBorderLeftBottomEndY;
	unsigned int				m_uiRoundedEdge;
	int							m_nRoundedEdgeX;
	int							m_nRoundedEdgeY;
	int							m_nRoundedEdgeSize;
	int							m_nToolbarHeight;
	int							m_nPanTopX;
	int							m_nPanTopY;
	int							m_nPanTopWidth;
	int							m_nPanTopHeight;
	int							m_nPanRightX;
	int							m_nPanRightY;
	int							m_nPanRightWidth;
	int							m_nPanRightHeight;
	int							m_nZoomX;
	int							m_nZoomY;
	int							m_nZoomWidth;
	int							m_nZoomHeight;
	int							m_nZoomBarX;
	int							m_nZoomBarWidth;
	int							m_nZoomBarMaxHeight;
	bool						m_bDrawZoomBar;
	float						m_flZoomEndTime;
	int							m_nZoomBarAlpha;
	int							m_nOrbitBottomX;
	int							m_nOrbitBottomY;
	int							m_nOrbitBottomWidth;
	int							m_nOrbitBottomHeight;
	int							m_nOrbitRightX;
	int							m_nOrbitRightY;
	int							m_nOrbitRightWidth;
	int							m_nOrbitRightHeight;
};

#endif // EDITORUIBORDERCONTROLS_H
