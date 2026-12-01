//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Top-left main menu bar (File/Edit/Help) for the Puzzle Maker UI
//
//==========================================================================//

#ifndef EDITORUIMAINMENU_H
#define EDITORUIMAINMENU_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruipanel.h"
#include "editoruitextrendering.h"
#include "viewportstate.h"

class CEditorUILabel;
class CEditorUIPushButton;

enum UITopMenus_t
{
	UI_FILE_MENU = 0,
	UI_EDIT_MENU = 1,
	UI_HELP_MENU = 2,
	UI_TOP_MENU_COUNT = 3,
};

class CEditorUIMainMenu : public CEditorUIPanel
{
public:
	CEditorUIMainMenu( void );
	~CEditorUIMainMenu( void );

	virtual void LoadResources( void );
	virtual void Render( void );
	virtual void UpdateSize( int nViewportWidth, int nViewportHeight );
	virtual void FrameUpdate( void );

	int GetRightXPos( void ) const;
	int GetBottomYPos( void ) const;
	int GetTopMenuYPos( void ) const;
	int GetTopMenuXPos( UITopMenus_t topMenuType );
	bool IsMouseInMenu( int nMouseX, int nMouseY );

protected:
	virtual void OnMouseEnter( const UI_MouseState_t &mouseState );
	virtual void OnMouseLeave( const UI_MouseState_t &mouseState );
	virtual void OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton );
	virtual void OnMouseReleased( int nMouseX, int nMouseY, UI_MouseButtons eButton );

private:
	unsigned int		m_uiLogoTexture;
	int					m_nLogoX;
	int					m_nLogoY;
	int					m_nLogoWidth;
	int					m_nLogoHeight;
	unsigned int		m_uiRoundedEdgeTexture;
	int					m_nMenuTopBorderHeight;
	int					m_nMenuTopBorderAngle;
	UITopMenus_t		m_PrevHoveredTopMenu;
	CEditorUILabel		*m_pMenuLabels[UI_TOP_MENU_COUNT];
	CEditorUIPushButton	*m_pMenuButtons[UI_TOP_MENU_COUNT];
};

#endif // EDITORUIMAINMENU_H
