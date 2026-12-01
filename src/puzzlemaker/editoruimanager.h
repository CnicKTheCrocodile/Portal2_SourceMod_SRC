//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Central manager for all Portal 2 Puzzle Maker editor UI controls
//
//==========================================================================//

#ifndef EDITORUIMANAGER_H
#define EDITORUIMANAGER_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "editoritemdeclarations.h"
#include "editoruideclarations.h"
#include "editoruitextrendering.h"
#include "editoruimainmenu.h"
#include "viewportstate.h"

class CEditorItemBase;
class CEditorUIBorderControls;
class CEditorUIBudgetBar;
class CEditorUICheckBox;
class CEditorUIConnectionView;
class CEditorUIDraggableButton;
class CEditorUILabel;
class CEditorUIMenu;
class CEditorUIPalette;
class CEditorUIPushButton;
class CEditorUISubMenu;
class CEditorUISubMenuItem;
class CEditorUIToolbar;

class CEditorUIManager
{
public:
	CEditorUIManager( void );
	~CEditorUIManager( void );

	void Initialize( int nViewportWidth, int nViewportHeight );
	void Resize( int nViewportWidth, int nViewportHeight );
	void Update( void );
	void Render( void );

	bool MouseMoveEvent( const UI_MouseState_t &mouseState );
	bool MousePressEvent( const UI_MouseState_t &mouseState );
	void MouseReleaseEvent( const UI_MouseState_t &mouseState );
	void UpdateMousePos( int nMouseX, int nMouseY );
	void GetMousePos( int &nMouseX, int &nMouseY );
	void GetViewportSize( int &nViewportWidth, int &nViewportHeight );

	void SetFocusPanel( CEditorUIPanel *pPanel );
	CEditorUIPanel *GetFocusPanel( void ) const;

	CEditorUIPanel *CreateUIPanel( void );
	CEditorUILabel *CreateLabel( void );
	CEditorUIDraggableButton *CreateUIDraggableButton( void );
	CEditorUIPushButton *CreateUIPushButton( void );

	bool IsMouseOverUI( void ) const;

	void ShowContextMenu( CEditorItemBase *pSelectedItem = NULL, bool bShowBackgroundMenu = false );
	void DisableContextMenu( void );
	bool DisableMenus( void );

	void ShowTBeamConnectionMenu( CEditorItemBase *pSender, CEditorItemBase *pReceiver );
	void CommitTBeamConnection( void );
	void SetTBeamConnectionType( ConnectionType_t type );

	const QVector< TextRenderData_t > &GetTextData( void );
	void AddText( wchar_t *pwscText, int x, int y, UI_TextFont_t font, const QColor &color );
	const QFont &GetFont( UI_TextFont_t fontType );
	void SetFont( UI_TextFont_t fontType, const QFont &font );

	void GetLocalizedString( const QString &strText, wchar_t **ppwcsDest, bool bLocalize = true );
	QString GetItemErrorString( InvalidItemState_t invalidState ) const;
	bool IsOverLimits( void ) const;

	void ShowPalette( void );
	void HidePalette( void );

	void ShowTopMenu( UITopMenus_t topMenuType );
	void HideTopMenus( void );
	bool IsTopMenuVisible( UITopMenus_t topMenuType );
	bool IsAnyTopMenuVisible( void );

	void BeginConnectionView( void );
	void UpdateConnectionView( CEditorItemBase *pItem );
	void EndConnectionView( void );

	void SetBorderAlphaScale( float flScale );
	float GetBorderAlphaScale( void );
	ViewportBorderControls_t GetActiveBorderControl( int nMouseX, int nMouseY );

	CEditorUIBorderControls *GetBorderControls( void ) const;
	CEditorUIToolbar *GetToolbar( void ) const;
	CEditorUIMainMenu *GetMainMenu( void ) const;
	CEditorUIPalette *GetPallete( void ) const;

private:
	CEditorUICheckBox *CreateUICheckBox( void );
	void AddMenu( CEditorUIMenu *pMenu ) { m_menus.AddToTail( pMenu ); }

	CEditorUISubMenu *CreateBackgroundSubMenu( void );
	CEditorUISubMenu *CreateItemSubMenu( int nItemCount, CEditorItemBase *pSelectedItem = NULL );
	CEditorUISubMenu *CreateSurfaceSubMenu( void );
	CEditorUISubMenuItem *CreatePortalableMenuItem( CEditorUISubMenu *pParentMenu );
	CEditorUISubMenuItem *CreateConnectionVisibilityFlyOut( CEditorItemBase *pItem, CEditorUISubMenu *pParentMenu );
	CEditorUISubMenuItem *CreateConnectionsFlyOut( CEditorItemBase *pItem, CEditorUISubMenu *pParentMenu );
	void SetUpItemPropertyContextMenuStrings( void );
	CEditorUISubMenuItem *CreateMenuItemForItemProperty( CEditorItemBase *pItem, CEditorUISubMenu *pParentMenu, ItemPropertyType_t propertyType );
	CEditorUISubMenuItem *CreateCheckBoxMenuItem( CEditorItemBase *pItem, CEditorUISubMenu *pParentMenu, ItemPropertyType_t propertyType, bool bFlip = false );
	CEditorUISubMenuItem *CreateMenuItemWithFlyOut( CEditorItemBase *pItem, CEditorUISubMenu *pParentMenu, ItemPropertyType_t &propertyType );
	CEditorUISubMenuItem *CreateTimerDelayMenuItem( CEditorItemBase *pItem, CEditorUISubMenu *pParentMenu );

	bool UpdateMouse( const UI_MouseState_t &mouseState );
	void SetPanelColors( CEditorUIPanel *pPanel, UI_ColorScheme_t colorScheme );
	void InitQtFonts( int nViewportWidth, int nViewportHeight );
	void InitLocalizedStrings( void );
	void ShowFileMenu( void );
	void ShowEditMenu( void );
	void ShowHelpMenu( void );
	void UpdateBorderAlphaScale( void );

	QVector< CEditorUIMenu * >			m_menus;
	CEditorUIMenu						*m_pContextMenu;
	QString								m_strItemErrorStrings[INVALID_STATE_COUNT];
	QString								m_strItemPropertyContextStrings[ITEM_PROPERTY_COUNT];
	void								(*m_pItemPropertyContextCallbacks[ITEM_PROPERTY_COUNT])( CEditorUIPanel * );
	QVector< QString >					*m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_COUNT];
	QString								m_strConnectionVisibilityStrings[CONNECTION_VISIBILITY_TYPE_COUNT];
	unsigned int						m_uiUndoArrowTexture;
	unsigned int						m_uiRedoArrowTexture;
	unsigned int						m_uiCheckedTexture;
	unsigned int						m_uiUncheckedTexture;
	unsigned int						m_uiPartialTexture;
	unsigned int						m_uiMenuItemCheckMarkTexture;
	unsigned int						m_uiExtrudeTexture;
	unsigned int						m_uiCarveTexture;
	UI_MouseState_t						m_PrevMouseState;
	int									m_nMouseX;
	int									m_nMouseY;
	bool								m_bMouseOverUI;
	bool								m_bMousePosChanged;
	QVector< CEditorUIPanel * >			m_pUIPanels;
	CEditorUIPanel						*m_pFocusPanel;
	QVector< CEditorUILabel * >			m_pUILabels;
	QVector< TextRenderData_t >			m_TextData;
	QFont								m_Fonts[UI_TEXT_FONT_COUNT];
	QMap< QString, QString >			m_LocalizedStrings;
	CEditorUIMainMenu					*m_pMainMenu;
	CEditorUIMenu						*m_pTopMenus[UI_TOP_MENU_COUNT];
	CEditorUIPalette					*m_pPalette;
	CEditorUIConnectionView				*m_pConnectionView;
	CEditorUIBorderControls				*m_pBorderControls;
	CEditorUIToolbar					*m_pToolbar;
	float								m_flBorderAlphaScale;
	float								m_flBorderFadeEndTime;
	bool								m_bBorderFadingIn;
	ViewportViewState_t					m_OldViewState;
	CEditorUIBudgetBar					*m_pBudgetBar;
	int									m_nViewportWidth;
	int									m_nViewportHeight;
	ConnectionType_t					m_TBeamConnectionType;
	bool								m_bTBeamConnectionDialogOpen;
	CEditorItemBase						*m_pTBeamConnectionSender;
	CEditorItemBase						*m_pTBeamConnectionReceiver;
};

extern CEditorUIManager *g_pUIManager;

#endif // EDITORUIMANAGER_H
