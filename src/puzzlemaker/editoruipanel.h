//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Base UI panel class for the Portal 2 Puzzle Maker editor UI
//
//==========================================================================//

#ifndef EDITORUIPANEL_H
#define EDITORUIPANEL_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "editoruideclarations.h"

enum UI_CallbackTypes_t
{
	UI_MOUSE_CLICKED = 0,
	UI_MOUSE_PRESSED = 1,
	UI_MOUSE_RELEASED = 2,
	UI_MOUSE_DOWN = 3,
	UI_MOUSE_ENTER = 4,
	UI_MOUSE_LEAVE = 5,
	UI_MOUSE_HOVER = 6,
	UI_CHECKBOX_CHANGE = 7,
	UI_SUB_MENU_SHOW = 8,
	UI_SUB_MENU_HIDE = 9,
	UI_CALLBACK_COUNT = 10,
};

enum UI_ColorTypes_t
{
	UI_NORMAL_COLOR = 0,
	UI_MOUSE_HOVER_COLOR = 1,
	UI_MOUSE_DOWN_COLOR = 2,
	UI_BORDER_COLOR = 3,
	UI_BACKGROUND_COLOR = 4,
	UI_COLOR_TYPE_COUNT = 5,
};

class CEditorUIPanel
{
public:
	CEditorUIPanel( void );

	virtual void LoadResources( void );
	virtual void Render( void );

	virtual void SetPos( int x, int y );
	void GetPos( int &x, int &y ) const;
	int GetXPos( void ) const;
	int GetYPos( void ) const;

	void SetSize( int width, int height );
	void GetSize( int &width, int &height ) const;
	virtual void SetWidth( int width );
	int GetWidth( void ) const;
	void SetHeight( int height );
	int GetHeight( void ) const;
	virtual void UpdateSize( int nViewportWidth, int nViewportHeight );

	virtual void SetEnabled( bool bEnabled );
	bool GetEnabled( void ) const;

	virtual void SetGreyedOut( bool bGreyedOut );
	bool GetGreyedOut( void ) const;

	virtual void SetVisible( bool bVisible );
	bool GetVisible( void ) const;

	void SetColor( UI_ColorTypes_t colorType, const QColor &color );
	QColor GetColor( UI_ColorTypes_t colorType ) const;
	void SetCurrentColor( UI_ColorTypes_t colorType );
	UI_ColorTypes_t GetCurrentColor( void ) const;

	void SetBorderVisible( bool bBorder );
	bool GetBorderVisible( void ) const;

	void SetTexture( unsigned int uiTextureID );
	unsigned int GetTexture( void ) const;

	void SetCanHaveFocus( bool bCanHaveFocus );
	bool CanHaveFocus( void ) const;
	void SetFocus( bool bFocus );
	bool GetFocus( void ) const;

	virtual void UpdateMouse( const UI_MouseState_t &mouseState );
	virtual bool IsMouseInPanel( int nMouseX, int nMouseY );
	void SetCallback( UI_CallbackTypes_t callbackType, void (*pCallbackFunc)( CEditorUIPanel * ) );
	virtual void FrameUpdate( void ) {}

protected:
	virtual void OnMouseEnter( const UI_MouseState_t &mouseState );
	virtual void OnMouseLeave( const UI_MouseState_t &mouseState );
	virtual void OnMouseHover( const UI_MouseState_t &mouseState );
	virtual void OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton );
	virtual void OnMouseReleased( int nMouseX, int nMouseY, UI_MouseButtons eButton );
	virtual void OnMouseDown( int nMouseX, int nMouseY, UI_MouseButtons eButton );

	void EmitCallback( UI_CallbackTypes_t callbackType );

	void (*m_pCallbackFuncs[UI_CALLBACK_COUNT])( CEditorUIPanel * );
	bool				m_bEnabled;
	bool				m_bGreyedOut;
	int					m_nX;
	int					m_nY;
	int					m_nWidth;
	int					m_nHeight;
	bool				m_bVisible;
	bool				m_bDrawBorder;
	unsigned int		m_uiTextureID;
	QColor				m_Colors[UI_COLOR_TYPE_COUNT];
	UI_ColorTypes_t		m_eCurrentColor;
	bool				m_bPrevMouseButtons[UI_MOUSE_BUTTON_COUNT];
	bool				m_bPrevMouseInPanel;
	bool				m_bHasFocus;
	bool				m_bCanHaveFocus;
};

#endif // EDITORUIPANEL_H
