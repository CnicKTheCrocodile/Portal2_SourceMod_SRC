//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Top-level menu container managing submenus in the Puzzle Maker UI
//
//==========================================================================//

#ifndef EDITORUIMENU_H
#define EDITORUIMENU_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruipanel.h"

class CEditorUISubMenu;

class CEditorUIMenu : public CEditorUIPanel
{
public:
	CEditorUIMenu( void );
	~CEditorUIMenu( void );

	void Clear( void );
	void AddSubMenu( CEditorUISubMenu *pSubMenu );
	void Enable( int nMenuPosX, int nMenuPosY, int nViewportWidth, int nViewportHeight );
	void Disable( void );

	virtual void UpdateMouse( const UI_MouseState_t &mouseState );
	virtual void UpdateSize( int nViewportWidth, int nViewportHeight );
	virtual void Render( void );
	virtual void SetVisible( bool bVisible );
	virtual void FrameUpdate( void );
	virtual bool IsMouseInPanel( int nMouseX, int nMouseY );

	void MarkForClose( void );

private:
	void ComputeMenuSize( void );
	void ShowMenu( int nMenuPosX, int nMenuPosY, int nGrowX, int nGrowY );

	int								m_nMaxItemWidth;
	int								m_nMaxShortcutWidth;
	bool							m_bMarkForClose;
	QVector< CEditorUISubMenu * >	m_pSubMenus;
};

#endif // EDITORUIMENU_H
