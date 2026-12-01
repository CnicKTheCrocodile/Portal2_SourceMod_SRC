//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Top center toolbar (Rebuild, Undo, Redo, Play) for the editor UI
//
//==========================================================================//

#ifndef EDITORUITOOLBAR_H
#define EDITORUITOOLBAR_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruipanel.h"

class CEditorUILabel;
class CEditorUIPushButton;

enum ToolbarButtons_t
{
	TOOLBAR_REBUILD = 0,
	TOOLBAR_UNDO = 1,
	TOOLBAR_REDO = 2,
	TOOLBAR_SWITCH_TO_GAME_VIEW = 3,
	TOOLBAR_BUTTON_COUNT = 4,
};

class CEditorUIToolbar : public CEditorUIPanel
{
public:
	CEditorUIToolbar( void );

	virtual void LoadResources( void );
	virtual void UpdateSize( int nViewportWidth, int nViewportHeight );
	virtual void Render( void );

protected:
	virtual void OnMouseEnter( const UI_MouseState_t &mouseState );
	virtual void OnMouseLeave( const UI_MouseState_t &mouseState );

private:
	CEditorUIPushButton	*m_pButtons[TOOLBAR_BUTTON_COUNT];
	QString				m_strTooltips[TOOLBAR_BUTTON_COUNT];
	CEditorUILabel		*m_pTooltipLabel;
	int					m_nToolbarX;
	int					m_nToolbarY;
	int					m_nToolbarWidth;
	int					m_nToolbarHeight;
	int					m_nToolbarAngleDist;
};

#endif // EDITORUITOOLBAR_H
