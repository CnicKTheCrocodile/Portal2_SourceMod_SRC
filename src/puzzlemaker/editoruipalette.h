//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Sliding item palette panel for the Portal 2 Puzzle Maker editor
//
//==========================================================================//

#ifndef EDITORUIPALETTE_H
#define EDITORUIPALETTE_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruipanel.h"

class CEditorUIDraggableButton;
class CEditorUILabel;

enum UI_PaletteTabs_t
{
	UI_PALETTE_TAB_ITEMS = 0,
	UI_PALETTE_TAB_COUNT = 1,
};

extern bool g_bAnimateMenus;

float EaseOutCubic( float t, float b, float c, float d );

class CEditorUIPalette : public CEditorUIPanel
{
public:
	CEditorUIPalette( void );

	virtual void LoadResources( void );
	virtual void UpdateSize( int nViewportWidth, int nViewportHeight );
	virtual void Render( void );
	virtual void FrameUpdate( void );

	void SetActiveItemButton( CEditorUIDraggableButton *pButton );
	void HidePalette( bool bSlideIn = true );
	void ShowPalette( void );

	int GetTopYPos( void ) const;
	int GetBottomYPos( void ) const;
	bool IsPaletteVisible( void );
	bool IsMouseOnPalette( int nMouseX, int nMouseY );
	bool IsMouseOnSidebar( int nMouseX, int nMouseY );
	bool IsMouseInActivePalette( int nMouseX, int nMouseY );
	bool IsSliding( void );
	int GetPaletteXPos( void );
	int GetPaletteWidth( void );
	float GetCurrentPaletteWidth( void );

protected:
	virtual void OnMouseEnter( const UI_MouseState_t &mouseState );
	virtual void OnMouseHover( const UI_MouseState_t &mouseState );
	virtual void OnMouseLeave( const UI_MouseState_t &mouseState );
	virtual void OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton );

private:
	bool IsMouseOnSidebarButton( int nMouseX, int nMouseY );
	bool IsMouseOnTabButtons( int nMouseX, int nMouseY );
	void InitTab( UI_PaletteTabs_t tab, const QString &strTabName );
	void UpdateTabs( void );
	void FadePalette( float flAlphaScale );
	void InitFooter( void );
	void UpdateFooter( int nMouseX, int nMouseY );
	int GetNewItemCost( int nItemIndex );
	void UpdateOrderNumber( QString &strOrderNumber );
	void CalculateCurrentPaletteWidth( void );

	int										m_nSidebarTabWidth;
	int										m_nSidebarTabHeight;
	int										m_nSidebarTabX;
	int										m_nSidebarTabY;
	int										m_nSidebarTabAngle;
	int										m_nSidebarButtonPosX;
	int										m_nSidebarButtonPosY;
	int										m_nSidebarButtonWidth;
	int										m_nSidebarButtonHeight;
	int										m_nSidebarButtonAngle;
	int										m_nExtraTabPosX;
	int										m_nPaletteX;
	int										m_nPaletteY;
	int										m_nPaletteWidth;
	int										m_nPaletteHeight;
	float									m_flPaletteAlphaScale;
	CEditorUIPanel							*m_pPaletteFrame;
	int										m_nSlideDir;
	float									m_flSlideTotalTime;
	float									m_flSlideFinishTime;
	float									m_flCurPaletteWidth;
	float									m_flPaletteHideTime;
	CEditorUILabel							*m_pFooterItemNameLabel;
	CEditorUILabel							*m_pFooterItemCostLabel;
	CEditorUILabel							*m_pFooterOrderNumberLabel;
	bool									m_bDrawFooterNameBorder;
	unsigned int							m_uiCurrentOrderNumber;
	QVector< CEditorUIDraggableButton * >	m_pItemButtons;
	CEditorUIDraggableButton				*m_pActiveItemButton;
	int										m_nButtonSize;
	bool									m_bPaletteVisible;
	CEditorUILabel							*m_pTabLabels[UI_PALETTE_TAB_COUNT];
	UI_PaletteTabs_t						m_eCurrentTab;
	CEditorUIPanel							*m_pTabPanels[UI_PALETTE_TAB_COUNT];
};

#endif // EDITORUIPALETTE_H
