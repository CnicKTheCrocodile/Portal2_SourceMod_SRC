//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Submenu item control for Puzzle Maker context and top menus
//
//==========================================================================//

#ifndef EDITORUISUBMENUITEM_H
#define EDITORUISUBMENUITEM_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruipanel.h"
#include "editoruicheckbox.h"
#include "editoritemdeclarations.h"
#include "keybindings.h"

class CEditorUILabel;
class CEditorUIPushButton;
class CEditorUISubMenu;

class CEditorUISubMenuItem : public CEditorUIPanel
{
public:
	CEditorUISubMenuItem( const QString &strText, CEditorUISubMenu *pParentMenu );
	~CEditorUISubMenuItem( void );

	void SetText( const QString &strText );
	CEditorUILabel *GetLabel( void ) const;
	void SetShortcut( KeyAction_t action, const char *pOverrideText = NULL );

	void SetCheckBox( CEditorUICheckBox *pCheckBox );
	void SetButton( CEditorUIPushButton *pButton );
	CEditorUIPanel *GetIconControl( void ) const;
	CEditorUISubMenu *GetParentSubMenu( void ) const;

	void SetMenuItemIndex( int nIndex );
	int GetMenuItemIndex( void ) const;

	void Check( void );
	void SetChecked( bool bChecked );

	void SetItemProperty( ItemPropertyType_t propertyType );
	ItemPropertyType_t GetItemProperty( void ) const;

	void SetFlyoutMenu( CEditorUISubMenu *pFlyoutMenu );
	CEditorUISubMenu *GetFlyoutMenu( void ) const;
	void SetIsFlyOutMenuItem( bool bIsFlyOutMenuItem );

	virtual void Render( void );
	virtual void SetVisible( bool bVisible );
	virtual void UpdateSize( int nViewportWidth, int nViewportHeight );
	virtual void UpdateMouse( const UI_MouseState_t &mouseState );
	virtual void SetGreyedOut( bool bGreyedOut );
	virtual void SetEnabled( bool bEnabled );
	virtual void FrameUpdate( void );

	void GetItemSize( int &nItemWidth, int &nItemHeight, int &nShortcutWidth );
	virtual void SetItemPos( int xPos, int yPos, int nItemWidth, int nShortcutWidth );
	void CheckBoxClicked( UI_CheckBoxState_t state );
	virtual void ButtonClicked( CEditorUIPushButton *pButton );
	virtual void ResizeSubMenuItem( void );

protected:
	virtual void OnMouseEnter( const UI_MouseState_t &mouseState );
	virtual void OnMouseHover( const UI_MouseState_t &mouseState );
	virtual void OnMouseLeave( const UI_MouseState_t &mouseState );
	virtual void OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton );
	virtual void OnMouseReleased( int nMouseX, int nMouseY, UI_MouseButtons eButton );

	bool ShouldHighlight( void );

	CEditorUILabel		*m_pTextLabel;
	int					m_nItemWidth;
	int					m_nShortcutWidth;
	bool				m_bMousePressedOnItem;
	CEditorUISubMenu	*m_pParentSubMenu;

private:
	void ShowFlyOutMenu( void );
	void HideFlyOutMenu( void );
	bool ShouldHideFlyOutMenu( void );

	CEditorUILabel			*m_pShortcutLabel;
	CEditorUIPanel			*m_pIconControl;
	CEditorUICheckBox		*m_pCheckBox;
	CEditorUIPushButton		*m_pButton;
	CEditorUISubMenu		*m_pFlyoutMenu;
	float					m_flFlyOutShowTime;
	float					m_flFlyOutHideTime;
	ItemPropertyType_t		m_ePropertyType;
	int						m_nMenuItemIndex;
	bool					m_bChecked;
	bool					m_bIsMouseOver;
	bool					m_bIsFlyOutMenuItem;
	unsigned int			m_uiCheckMarkTexture;
	unsigned int			m_uiUnselectedRadioButtonTexture;
	unsigned int			m_uiFlyoutTexture;
};

#endif // EDITORUISUBMENUITEM_H
