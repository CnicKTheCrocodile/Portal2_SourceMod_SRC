//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Tri-state checkbox control for the Puzzle Maker editor UI
//
//==========================================================================//

#ifndef EDITORUICHECKBOX_H
#define EDITORUICHECKBOX_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruipushbutton.h"

class CEditorUISubMenuItem;

enum UI_CheckBoxState_t
{
	CHECKBOX_UNCHECKED = 0,
	CHECKBOX_PARTIAL = 1,
	CHECKBOX_CHECKED = 2,
};

class CEditorUICheckBox : public CEditorUIPushButton
{
public:
	CEditorUICheckBox( unsigned int uiCheckedTexture, unsigned int uiPartialTexture, unsigned int uiUncheckedTexture );

	void SetParentMenuItem( CEditorUISubMenuItem *pParentMenuItem );

	virtual void Render( void );

	void SetCheckBoxState( UI_CheckBoxState_t checkBoxState );
	UI_CheckBoxState_t GetCheckBoxState( void );

	void SetSize( int width, int height );

protected:
	virtual void ButtonClicked( void );

private:
	UI_CheckBoxState_t		m_eCheckBoxState;
	unsigned int			m_uiCheckedTexture;
	unsigned int			m_uiUncheckedTexture;
	unsigned int			m_uiPartialTexture;
	CEditorUISubMenuItem	*m_pParentMenuItem;
};

#endif // EDITORUICHECKBOX_H
