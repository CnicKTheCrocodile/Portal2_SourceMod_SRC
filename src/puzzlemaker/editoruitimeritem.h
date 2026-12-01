//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Timer delay submenu item control for the Puzzle Maker editor UI
//
//==========================================================================//

#ifndef EDITORUITIMERITEM_H
#define EDITORUITIMERITEM_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruisubmenuitem.h"

class CEditorUITimerItem : public CEditorUISubMenuItem
{
public:
	CEditorUITimerItem( const QString &strText, CEditorUISubMenu *pParentMenu );
	~CEditorUITimerItem( void );

	void SetTime( int nTime );
	int GetTime( void ) const;

	virtual void Render( void );
	virtual void SetVisible( bool bVisible );
	virtual void UpdateMouse( const UI_MouseState_t &mouseState );
	virtual void SetEnabled( bool bEnabled );
	virtual void SetItemPos( int xPos, int yPos, int nItemWidth, int nShortcutWidth );
	virtual void ButtonClicked( CEditorUIPushButton *pButton );

protected:
	virtual void OnMouseHover( const UI_MouseState_t &mouseState );
	virtual void OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton );
	virtual void OnMouseReleased( int nMouseX, int nMouseY, UI_MouseButtons eButton );
	virtual void ResizeSubMenuItem( void );

private:
	void CreateTimerControls( void );
	void SetTimeString( void );
	void SetButtonColors( CEditorUIPushButton *pButton );
	void SetTimerPos( void );
	void LoadTimerTextures( void );

	CEditorUIPushButton	*m_pUpButton;
	CEditorUIPushButton	*m_pDownButton;
	int					m_nCurrentTime;
	unsigned int		m_uiTimerStartTexture;
	unsigned int		m_uiTimerTexture;
	unsigned int		m_uiNoResetTexture;
	unsigned int		m_uiTimerDigitsTexture[10];
	unsigned int		m_uiTimerNullTexture;
	int					m_nCurLeftDigit;
	int					m_nCurRightDigit;
	int					m_nTimerTextureStartX;
	int					m_nTimerTextureStartY;
};

#endif // EDITORUITIMERITEM_H
