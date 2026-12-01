//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Submenu item control for Puzzle Maker context and top menus
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruisubmenuitem.h"
#include "editoruisubmenu.h"
#include "editoruimenu.h"
#include "editoruilabel.h"
#include "editoruipushbutton.h"
#include "editoruicheckbox.h"
#include "editoruimanager.h"
#include "editoritemfactory.h"
#include "viewport.h"

static const QColor MENU_ITEM_BORDER_COLOR( 0, 0, 0, 128 );
static const QColor MENU_ITEM_SHORTCUT_COLOR( 140, 140, 140, 255 );
static const QColor MENU_ITEM_ENABLED_TEXT_COLOR( 0, 0, 0, 255 );
static const QColor MENU_ITEM_DISABLED_TEXT_COLOR( 128, 128, 128, 255 );

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUISubMenuItem::CEditorUISubMenuItem( const QString &strText, CEditorUISubMenu *pParentMenu )
	: CEditorUIPanel()
	, m_pTextLabel( NULL )
	, m_nItemWidth( 0 )
	, m_nShortcutWidth( 0 )
	, m_bMousePressedOnItem( false )
	, m_pParentSubMenu( pParentMenu )
	, m_pShortcutLabel( NULL )
	, m_pIconControl( NULL )
	, m_pCheckBox( NULL )
	, m_pButton( NULL )
	, m_pFlyoutMenu( NULL )
	, m_flFlyOutShowTime( -1.0f )
	, m_flFlyOutHideTime( -1.0f )
	, m_ePropertyType( INVALID_ITEM_PROPERTY )
	, m_nMenuItemIndex( -1 )
	, m_bChecked( false )
	, m_bIsMouseOver( false )
	, m_bIsFlyOutMenuItem( false )
{
	SetText( strText );

	SetColor( UI_BACKGROUND_COLOR, QColor( 0, 0, 0, 0 ) );
	SetColor( UI_MOUSE_HOVER_COLOR, QColor( 158, 255, 248, 128 ) );
	SetColor( UI_MOUSE_DOWN_COLOR, QColor( 142, 229, 223, 128 ) );
	SetCurrentColor( UI_BACKGROUND_COLOR );

	CQP2EditorViewport *pViewport = GetViewport();
	m_uiCheckMarkTexture = pViewport->LoadOpenGLTexture( QString( "palette/menu_item_checkmark.png" ) );
	m_uiUnselectedRadioButtonTexture = pViewport->LoadOpenGLTexture( QString( "palette/menu_item_radiobutton_unselected.png" ) );
	m_uiFlyoutTexture = pViewport->LoadOpenGLTexture( QString( "palette/flyout_menu_icon.png" ) );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorUISubMenuItem::~CEditorUISubMenuItem( void )
{
	if ( m_pIconControl != NULL )
	{
		delete m_pIconControl;
	}

	if ( m_pFlyoutMenu != NULL )
	{
		m_pFlyoutMenu->HideMenu();
		delete m_pFlyoutMenu;
	}

	if ( m_pTextLabel != NULL )
	{
		delete m_pTextLabel;
	}

	if ( m_pShortcutLabel != NULL )
	{
		delete m_pShortcutLabel;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set visibility of item, labels, icon control, and flyout menu
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetVisible( bool bVisible )
{
	CEditorUIPanel::SetVisible( bVisible );
	m_pTextLabel->SetVisible( bVisible );

	if ( m_pShortcutLabel != NULL )
	{
		m_pShortcutLabel->SetVisible( bVisible );
	}

	if ( m_pIconControl != NULL )
	{
		m_pIconControl->SetVisible( bVisible );
	}

	if ( !m_bVisible )
	{
		m_bMousePressedOnItem = false;
		if ( m_pFlyoutMenu != NULL )
		{
			m_pFlyoutMenu->SetVisible( false );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set primary label text for this menu item
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetText( const QString &strText )
{
	if ( m_pTextLabel != NULL )
	{
		m_pTextLabel->SetText( strText );
		ResizeSubMenuItem();
	}
	else
	{
		m_pTextLabel = new CEditorUILabel();
		m_pTextLabel->SetTextFont( UI_FIXED_MEDIUM_FONT );
		m_pTextLabel->SetText( strText );
		m_pTextLabel->SetVisible( m_bVisible );
		m_pTextLabel->SetTextColor( MENU_ITEM_ENABLED_TEXT_COLOR );
		ResizeSubMenuItem();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Get primary text label
//-----------------------------------------------------------------------------
CEditorUILabel *CEditorUISubMenuItem::GetLabel( void ) const
{
	return m_pTextLabel;
}

//-----------------------------------------------------------------------------
// Purpose: Set shortcut label text from keybinding or override string
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetShortcut( KeyAction_t action, const char *pOverrideText )
{
	QString strShortcut;
	if ( action != KEYACTION_NONE )
	{
		strShortcut = KeyBinding_GetShortcutStringForKeyAction( action );
	}
	else
	{
		strShortcut = QString( pOverrideText );
	}

	if ( m_pShortcutLabel != NULL )
	{
		m_pShortcutLabel->SetText( strShortcut );
	}
	else
	{
		m_pShortcutLabel = new CEditorUILabel();
		m_pShortcutLabel->SetText( strShortcut );
		m_pShortcutLabel->SetTextFont( UI_FIXED_SMALL_FONT_ITALIC );
		m_pShortcutLabel->SetTextColor( MENU_ITEM_SHORTCUT_COLOR );
		m_pShortcutLabel->SetVisible( m_bVisible );
	}

	ResizeSubMenuItem();
}

//-----------------------------------------------------------------------------
// Purpose: Recompute item width, shortcut width, and row height
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::ResizeSubMenuItem( void )
{
	m_nWidth = 0;
	m_nHeight = 0;

	int nTextWidth, nTextHeight;
	m_pTextLabel->GetTextSize( nTextWidth, nTextHeight );

	int nShortcutWidth = 0;
	int nShortcutHeight = 0;
	if ( m_pShortcutLabel != NULL )
	{
		m_pShortcutLabel->GetTextSize( nShortcutWidth, nShortcutHeight );
	}

	m_nItemWidth = nTextWidth + 71;
	m_nShortcutWidth = nShortcutWidth + 16;
	m_nWidth = m_nItemWidth + m_nShortcutWidth;
	m_nHeight = qMax( 28, qMax( nTextHeight + 10, nShortcutHeight + 10 ) );
}

//-----------------------------------------------------------------------------
// Purpose: Render highlight, radio/checkmark, flyout arrow, labels, and icon
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::Render( void )
{
	if ( m_bEnabled && m_bVisible )
	{
		CQP2EditorViewport *pViewport = GetViewport();

		if ( ShouldHighlight() && !m_bGreyedOut )
		{
			pViewport->Draw2DQuadFilled( m_nX, m_nY, m_nWidth, m_nHeight, m_Colors[m_eCurrentColor] );
			pViewport->Draw2DBoxOutline( m_nX, m_nY, m_nWidth, m_nHeight, QColor( 0, 0, 0, 255 ) );
		}

		if ( m_bIsFlyOutMenuItem )
		{
			unsigned int uiTextureID = m_bChecked ? m_uiCheckMarkTexture : m_uiUnselectedRadioButtonTexture;
			pViewport->Draw2DTexturedQuad( m_nX + 3, m_nY + ( m_nHeight / 2 ) - 12, 24, 24, uiTextureID, QColor( 255, 255, 255, 255 ) );
		}

		if ( m_pFlyoutMenu != NULL )
		{
			int nFlyoutX = m_nX + m_nWidth - 25;
			int nFlyoutY = m_nY + ( m_nHeight / 2 ) - 7;
			QColor menuSymbolColor = MENU_ITEM_ENABLED_TEXT_COLOR;
			if ( m_bGreyedOut )
			{
				menuSymbolColor = MENU_ITEM_DISABLED_TEXT_COLOR;
				menuSymbolColor.setAlpha( 128 );
			}

			pViewport->Draw2DTexturedQuad( nFlyoutX, nFlyoutY, 15, 15, m_uiFlyoutTexture, menuSymbolColor );
		}

		if ( m_pTextLabel != NULL )
		{
			m_pTextLabel->Render();
		}

		if ( m_pShortcutLabel != NULL )
		{
			m_pShortcutLabel->Render();
		}

		if ( m_pIconControl != NULL )
		{
			m_pIconControl->Render();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Get owning submenu
//-----------------------------------------------------------------------------
CEditorUISubMenu *CEditorUISubMenuItem::GetParentSubMenu( void ) const
{
	return m_pParentSubMenu;
}

//-----------------------------------------------------------------------------
// Purpose: Get attached flyout submenu
//-----------------------------------------------------------------------------
CEditorUISubMenu *CEditorUISubMenuItem::GetFlyoutMenu( void ) const
{
	return m_pFlyoutMenu;
}

//-----------------------------------------------------------------------------
// Purpose: Attach a flyout submenu to this item
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetFlyoutMenu( CEditorUISubMenu *pFlyoutMenu )
{
	m_pFlyoutMenu = pFlyoutMenu;
	m_pFlyoutMenu->SetParentMenuItem( this );
	m_pFlyoutMenu->SetVisible( false );
	m_pFlyoutMenu->SetEnabled( false );
}

//-----------------------------------------------------------------------------
// Purpose: Mark whether this item belongs to a flyout radio-button submenu
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetIsFlyOutMenuItem( bool bIsFlyOutMenuItem )
{
	m_bIsFlyOutMenuItem = bIsFlyOutMenuItem;
}

//-----------------------------------------------------------------------------
// Purpose: Update labels, icon control, and flyout menu on viewport resize
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::UpdateSize( int nViewportWidth, int nViewportHeight )
{
	if ( m_pTextLabel != NULL )
	{
		m_pTextLabel->UpdateSize();
	}

	if ( m_pShortcutLabel != NULL )
	{
		m_pShortcutLabel->UpdateSize();
	}

	ResizeSubMenuItem();

	if ( m_pIconControl != NULL )
	{
		m_pIconControl->UpdateSize( nViewportWidth, nViewportHeight );
	}

	if ( m_pFlyoutMenu != NULL )
	{
		m_pFlyoutMenu->UpdateSize( nViewportWidth, nViewportHeight );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Position item and its child labels/icon using menu column widths
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetItemPos( int xPos, int yPos, int nItemWidth, int nShortcutWidth )
{
	SetPos( xPos, yPos );

	int nTextWidth, nTextHeight;
	m_pTextLabel->GetTextSize( nTextWidth, nTextHeight );
	m_pTextLabel->SetPos( m_nX + 47, m_nY + ( m_nHeight / 2 ) - ( nTextHeight / 2 ) );

	if ( m_pIconControl != NULL )
	{
		m_pIconControl->SetSize( 24, 24 );
		m_pIconControl->SetPos( m_nX + 3, m_nY + ( m_nHeight / 2 ) - 12 );
	}

	SetWidth( nItemWidth + nShortcutWidth );

	if ( m_pShortcutLabel != NULL )
	{
		int nShortcutTextWidth, nShortcutHeight;
		m_pShortcutLabel->GetTextSize( nShortcutTextWidth, nShortcutHeight );
		m_pShortcutLabel->SetPos( m_nX + nItemWidth, m_nY + ( m_nHeight / 2 ) - ( nShortcutHeight / 2 ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Get measured widths and height of this item
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::GetItemSize( int &nItemWidth, int &nItemHeight, int &nShortcutWidth )
{
	nItemWidth = m_nItemWidth;
	nItemHeight = m_nHeight;
	nShortcutWidth = m_nShortcutWidth;
}

//-----------------------------------------------------------------------------
// Purpose: Schedule flyout open and emit focus sound when cursor enters item
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::OnMouseEnter( const UI_MouseState_t &mouseState )
{
	m_bIsMouseOver = true;

	if ( m_pFlyoutMenu != NULL && !m_pFlyoutMenu->GetVisible() )
	{
		m_flFlyOutShowTime = (float)g_flCurTime + 0.3f;
	}

	if ( m_pParentSubMenu != NULL && !m_pParentSubMenu->IsFlyOut() )
	{
		g_ItemManager.EmitSound( SOUND_MENU_FOCUS );
	}

	CEditorUIPanel::OnMouseEnter( mouseState );
}

//-----------------------------------------------------------------------------
// Purpose: Update highlight color while mouse hovers over item
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::OnMouseHover( const UI_MouseState_t &mouseState )
{
	if ( ShouldHighlight() && mouseState.m_Buttons[UI_MOUSE_LEFT] )
	{
		if ( m_pIconControl == NULL || !m_pIconControl->IsMouseInPanel( mouseState.m_nX, mouseState.m_nY ) )
		{
			m_eCurrentColor = UI_MOUSE_DOWN_COLOR;
			CEditorUIPanel::OnMouseHover( mouseState );
			return;
		}
	}
	else if ( g_pUIManager->GetFocusPanel() == NULL )
	{
		m_eCurrentColor = UI_MOUSE_HOVER_COLOR;
	}

	CEditorUIPanel::OnMouseHover( mouseState );
}

//-----------------------------------------------------------------------------
// Purpose: Reset highlight color and cancel pending flyout open on mouse leave
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::OnMouseLeave( const UI_MouseState_t &mouseState )
{
	m_eCurrentColor = UI_BACKGROUND_COLOR;
	m_bIsMouseOver = false;

	if ( m_pFlyoutMenu != NULL && !m_pFlyoutMenu->GetVisible() )
	{
		m_flFlyOutShowTime = -1.0f;
	}

	CEditorUIPanel::OnMouseLeave( mouseState );
}

//-----------------------------------------------------------------------------
// Purpose: Handle mouse button press on menu item
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	if ( eButton == UI_MOUSE_LEFT )
	{
		if ( m_pIconControl == NULL || !m_pIconControl->IsMouseInPanel( nMouseX, nMouseY ) )
		{
			m_eCurrentColor = UI_MOUSE_DOWN_COLOR;
			m_bMousePressedOnItem = true;
			m_flFlyOutShowTime = (float)g_flCurTime;
		}
	}

	CEditorUIPanel::OnMousePressed( nMouseX, nMouseY, eButton );
}

//-----------------------------------------------------------------------------
// Purpose: Handle mouse button release and trigger click callback
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::OnMouseReleased( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	CEditorUIPanel::OnMouseReleased( nMouseX, nMouseY, eButton );

	if ( eButton == UI_MOUSE_LEFT )
	{
		if ( IsMouseInPanel( nMouseX, nMouseY ) &&
			 ( m_pIconControl == NULL || !m_pIconControl->IsMouseInPanel( nMouseX, nMouseY ) ) &&
			 m_bMousePressedOnItem )
		{
			m_bMousePressedOnItem = false;
			m_eCurrentColor = UI_MOUSE_HOVER_COLOR;
			EmitCallback( UI_MOUSE_CLICKED );
			g_ItemManager.EmitSound( SOUND_MENU_SELECT );

			if ( m_pFlyoutMenu == NULL )
			{
				m_pParentSubMenu->ItemClicked();
			}
		}
		else
		{
			m_bMousePressedOnItem = false;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Attach a checkbox as this item's left icon control
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetCheckBox( CEditorUICheckBox *pCheckBox )
{
	pCheckBox->SetParentMenuItem( this );
	m_pIconControl = pCheckBox;
}

//-----------------------------------------------------------------------------
// Purpose: Attach a push button as this item's left icon control
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetButton( CEditorUIPushButton *pButton )
{
	m_pIconControl = pButton;
}

//-----------------------------------------------------------------------------
// Purpose: Get the left icon control panel
//-----------------------------------------------------------------------------
CEditorUIPanel *CEditorUISubMenuItem::GetIconControl( void ) const
{
	return m_pIconControl;
}

//-----------------------------------------------------------------------------
// Purpose: Forward mouse state to item, icon control, and flyout menu
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::UpdateMouse( const UI_MouseState_t &mouseState )
{
	CEditorUIPanel::UpdateMouse( mouseState );

	if ( m_pIconControl != NULL )
	{
		m_pIconControl->UpdateMouse( mouseState );
	}

	if ( m_pFlyoutMenu != NULL )
	{
		m_pFlyoutMenu->UpdateMouse( mouseState );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Determine whether this menu item should render highlighted
//-----------------------------------------------------------------------------
bool CEditorUISubMenuItem::ShouldHighlight( void )
{
	int nMouseX, nMouseY;
	g_pUIManager->GetMousePos( nMouseX, nMouseY );

	bool bMouseOverItem = IsMouseInPanel( nMouseX, nMouseY );
	bool bFlyOutOpen = false;
	bool bMouseOverFlyOut = false;
	bool bMouseOverContextMenu = false;

	if ( m_pFlyoutMenu != NULL )
	{
		bFlyOutOpen = m_pFlyoutMenu->GetVisible();
		bMouseOverFlyOut = bFlyOutOpen && m_pFlyoutMenu->IsMouseInPanel( nMouseX, nMouseY );
		bMouseOverContextMenu = m_pParentSubMenu->GetParentMenu()->IsMouseInPanel( nMouseX, nMouseY );
	}

	if ( bMouseOverItem || bMouseOverFlyOut || ( bFlyOutOpen && !bMouseOverContextMenu ) )
	{
		m_eCurrentColor = UI_MOUSE_HOVER_COLOR;
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Grey out or restore item text and icon control
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetGreyedOut( bool bGreyedOut )
{
	CEditorUIPanel::SetGreyedOut( bGreyedOut );

	if ( m_pIconControl != NULL )
	{
		m_pIconControl->SetGreyedOut( bGreyedOut );
	}

	if ( m_bGreyedOut )
	{
		m_pTextLabel->SetTextColor( MENU_ITEM_DISABLED_TEXT_COLOR );
	}
	else
	{
		m_pTextLabel->SetTextColor( MENU_ITEM_ENABLED_TEXT_COLOR );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Notification from child checkbox click
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::CheckBoxClicked( UI_CheckBoxState_t state )
{
	EmitCallback( UI_MOUSE_CLICKED );
	g_ItemManager.EmitSound( SOUND_MENU_SELECT );
}

//-----------------------------------------------------------------------------
// Purpose: Notification from child push button click
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::ButtonClicked( CEditorUIPushButton *pButton )
{
	EmitCallback( UI_MOUSE_CLICKED );
	g_ItemManager.EmitSound( SOUND_MENU_SELECT );
}

//-----------------------------------------------------------------------------
// Purpose: Set index of this item within its submenu
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetMenuItemIndex( int nIndex )
{
	m_nMenuItemIndex = nIndex;
}

//-----------------------------------------------------------------------------
// Purpose: Get index of this item within its submenu
//-----------------------------------------------------------------------------
int CEditorUISubMenuItem::GetMenuItemIndex( void ) const
{
	return m_nMenuItemIndex;
}

//-----------------------------------------------------------------------------
// Purpose: Emit enter callback to refresh checked state
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::Check( void )
{
	EmitCallback( UI_MOUSE_ENTER );
}

//-----------------------------------------------------------------------------
// Purpose: Set checked state for flyout radio-button item
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetChecked( bool bChecked )
{
	m_bChecked = bChecked;
}

//-----------------------------------------------------------------------------
// Purpose: Position and open the attached flyout submenu
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::ShowFlyOutMenu( void )
{
	int nFlyOutWidth, nFlyOutHeight, nItemWidth, nShortcutWidth;
	m_pFlyoutMenu->GetSubMenuSize( nFlyOutWidth, nFlyOutHeight, nItemWidth, nShortcutWidth );

	int nFlyOutX = m_nX + m_nWidth;
	int nFlyOutY = m_nY;
	int nGrowX = 1;

	int nViewportWidth, nViewportHeight;
	g_pUIManager->GetViewportSize( nViewportWidth, nViewportHeight );

	if ( nFlyOutWidth > nViewportWidth - nFlyOutX )
	{
		nFlyOutX -= nFlyOutWidth + m_nWidth;
		nGrowX = -1;
	}

	if ( nFlyOutHeight > nViewportHeight - nFlyOutY )
	{
		nFlyOutY -= nFlyOutHeight;
	}

	m_pFlyoutMenu->SetMaxSizes( nItemWidth, nShortcutWidth );
	m_pFlyoutMenu->SetPos( nFlyOutX, nFlyOutY );
	m_pFlyoutMenu->ShowMenu( nFlyOutX, nFlyOutY, nGrowX, 0 );
	m_pFlyoutMenu->SetEnabled( true );
}

//-----------------------------------------------------------------------------
// Purpose: Hide and disable the attached flyout submenu
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::HideFlyOutMenu( void )
{
	m_pFlyoutMenu->HideMenu();
	m_pFlyoutMenu->SetEnabled( false );
	m_pFlyoutMenu->SetVisible( false );
}

//-----------------------------------------------------------------------------
// Purpose: Update flyout show/hide timers and child controls per frame
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::FrameUpdate( void )
{
	if ( m_pFlyoutMenu != NULL )
	{
		if ( m_pFlyoutMenu->GetVisible() )
		{
			bool bShouldHideFlyOut = ShouldHideFlyOutMenu();
			if ( bShouldHideFlyOut )
			{
				if ( m_flFlyOutHideTime == -1.0f )
				{
					m_flFlyOutHideTime = (float)g_flCurTime + 0.3f;
				}
			}
			else
			{
				m_flFlyOutHideTime = -1.0f;
			}

			if ( m_flFlyOutHideTime != -1.0f && ( m_flFlyOutHideTime - (float)g_flCurTime ) <= 0.0f )
			{
				HideFlyOutMenu();
				m_flFlyOutHideTime = -1.0f;
			}
		}
		else
		{
			if ( m_flFlyOutShowTime != -1.0f && ( m_flFlyOutShowTime - (float)g_flCurTime ) <= 0.0f )
			{
				ShowFlyOutMenu();
				m_flFlyOutShowTime = -1.0f;
			}
		}
	}

	if ( m_pIconControl != NULL && m_pIconControl->GetVisible() )
	{
		m_pIconControl->FrameUpdate();
	}

	if ( m_pFlyoutMenu != NULL && m_pFlyoutMenu->GetVisible() )
	{
		m_pFlyoutMenu->FrameUpdate();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Check if mouse has moved away from item and flyout into parent menu
//-----------------------------------------------------------------------------
bool CEditorUISubMenuItem::ShouldHideFlyOutMenu( void )
{
	if ( !m_bIsMouseOver )
	{
		int nMouseX, nMouseY;
		g_pUIManager->GetMousePos( nMouseX, nMouseY );

		bool bMouseOverFlyOut = m_pFlyoutMenu->IsMouseInPanel( nMouseX, nMouseY );
		bool bMouseOverContextMenu = m_pParentSubMenu->GetParentMenu()->IsMouseInPanel( nMouseX, nMouseY );
		if ( !bMouseOverFlyOut && bMouseOverContextMenu )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Enable or disable item, icon control, and flyout menu
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetEnabled( bool bEnabled )
{
	CEditorUIPanel::SetEnabled( bEnabled );

	if ( m_pIconControl != NULL )
	{
		m_pIconControl->SetEnabled( bEnabled );
	}

	if ( m_pFlyoutMenu != NULL )
	{
		m_pFlyoutMenu->SetEnabled( bEnabled );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Associate an item property type with this menu item
//-----------------------------------------------------------------------------
void CEditorUISubMenuItem::SetItemProperty( ItemPropertyType_t propertyType )
{
	m_ePropertyType = propertyType;
}

//-----------------------------------------------------------------------------
// Purpose: Get associated item property type
//-----------------------------------------------------------------------------
ItemPropertyType_t CEditorUISubMenuItem::GetItemProperty( void ) const
{
	return m_ePropertyType;
}
