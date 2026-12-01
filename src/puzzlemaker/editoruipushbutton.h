//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Push button UI control for the Puzzle Maker editor UI
//
//==========================================================================//

#ifndef EDITORUIPUSHBUTTON_H
#define EDITORUIPUSHBUTTON_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruipanel.h"
#include "editoruitextrendering.h"

class CEditorUILabel;
class CEditorUISubMenuItem;

enum UI_ButtonState_t
{
	BUTTON_NONE = 0,
	BUTTON_HOVER = 1,
	BUTTON_PRESSED = 2,
};

class CEditorUIPushButton : public CEditorUIPanel
{
public:
	CEditorUIPushButton( void );
	~CEditorUIPushButton( void );

	virtual void SetPos( int x, int y );
	virtual void SetVisible( bool bVisible );
	virtual void UpdateSize( int nViewportWidth, int nViewportHeight );
	virtual void Render( void );

	void SetParentMenuItem( CEditorUISubMenuItem *pParentMenuItem );
	CEditorUISubMenuItem *GetParentMenuItem( void );

	void PlayClickSound( bool bPlayClickSound );
	void PlayHoverSound( bool bPlayHoverSound );

	CEditorUILabel *GetLabel( void ) const;
	void SetText( const QString &strText, UI_TextFont_t font = UI_MEDIUM_FONT );
	void SetTextFont( UI_TextFont_t font );

protected:
	virtual void OnMouseEnter( const UI_MouseState_t &mouseState );
	virtual void OnMouseHover( const UI_MouseState_t &mouseState );
	virtual void OnMouseLeave( const UI_MouseState_t &mouseState );
	virtual void OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton );
	virtual void OnMouseReleased( int nMouseX, int nMouseY, UI_MouseButtons eButton );
	virtual void ButtonClicked( void );

	UI_ButtonState_t	m_eButtonState;

private:
	void SetTextPos( void );
	void SizeButtonUsingText( void );

	bool					m_bAutoSize;
	int						m_nTextWidth;
	int						m_nTextHeight;
	CEditorUILabel			*m_pTextLabel;
	CEditorUISubMenuItem	*m_pParentMenuItem;
	bool					m_bPlayClickSound;
	bool					m_bPlayHoverSound;
};

#endif // EDITORUIPUSHBUTTON_H
