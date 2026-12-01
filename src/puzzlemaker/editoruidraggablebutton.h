//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Draggable item palette button for the Puzzle Maker editor UI
//
//==========================================================================//

#ifndef EDITORUIDRAGGABLEBUTTON_H
#define EDITORUIDRAGGABLEBUTTON_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruipushbutton.h"

class CEditorUIPalette;

class CEditorUIDraggableButton : public CEditorUIPushButton
{
public:
	CEditorUIDraggableButton( CEditorUIPalette *pPalette );
	~CEditorUIDraggableButton( void );

	void SetIndex( int nItemDataIndex, int nItemSubType );
	void GetIndex( int &nItemDataIndex, int &nItemSubType ) const;
	void SetAlphaScale( float flAlphaScale );

	virtual void Render( void );
	virtual void SetVisible( bool bVisible );

protected:
	virtual void OnMouseEnter( const UI_MouseState_t &mouseState );
	virtual void OnMouseLeave( const UI_MouseState_t &mouseState );
	virtual void OnMouseHover( const UI_MouseState_t &mouseState );
	virtual void OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton );
	virtual void ButtonClicked( void );

private:
	int					m_nMousePressX;
	int					m_nMousePressY;
	bool				m_bIsMouseOver;
	float				m_flAlphaScale;
	int					m_nItemDataIndex;
	int					m_nItemSubType;
	CEditorUIPalette	*m_pPalette;
};

#endif // EDITORUIDRAGGABLEBUTTON_H
