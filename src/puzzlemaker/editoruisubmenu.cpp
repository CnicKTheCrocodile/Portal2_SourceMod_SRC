//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Submenu container panel for Puzzle Maker context and top menus
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruisubmenu.h"
#include "editoruilabel.h"
#include "editoruimanager.h"
#include "editoruimenu.h"
#include "editoruipalette.h"
#include "editoruisubmenuitem.h"
#include "editoritembase.h"
#include "viewport.h"

static const float MENU_GROW_TIME = 0.15f;

static const QColor MENU_TITLE_BAR_COLOR( 0, 0, 0, 196 );
static const QColor MENU_OUTLINE_COLOR( 0, 0, 0, 196 );
static const QColor MENU_ICON_AREA_COLOR( 200, 200, 200, 240 );
static const QColor MENU_BACKGROUND_COLOR( 228, 228, 228, 240 );
static const QColor MENU_DROP_SHADOW_COLOR( 0, 0, 0, 128 );
static const QColor MENU_SEPARATOR_COLOR_TOP( 0, 0, 0, 196 );
static const QColor MENU_SEPARATOR_COLOR_BOTTOM( 255, 255, 255, 255 );
static const QColor MENU_TITLE_COLOR( 228, 228, 228, 255 );
static const QColor ERROR_LABEL_COLOR( 0, 0, 0, 255 );
static const QColor ERROR_AREA_BORDER_COLOR( 165, 158, 0, 255 );
static const QColor ERROR_AREA_BACKGROUND_COLOR( 255, 216, 0, 185 );

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUISubMenu::CEditorUISubMenu( const QString &strTitle )
	: m_bShouldUpdateSize( true )
	, m_nMaxItemWidth( 0 )
	, m_nMaxShortcutWidth( 0 )
	, m_pParentMenu( NULL )
	, m_pParentMenuItem( NULL )
	, m_bIsFlyOut( false )
	, m_flGrowTimer( 0.0f )
	, m_bFullyVisible( false )
	, m_bIsConnectionsFlyout( false )
	, m_nInitialCheckedIndex( 0 )
	, m_pItem( NULL )
{
	m_pTitleLabel = new CEditorUILabel();
	m_pTitleLabel->SetText( strTitle, true );
	m_pTitleLabel->SetTextFont( UI_FIXED_SMALL_FONT );
	m_pTitleLabel->SetTextColor( MENU_TITLE_COLOR );
	m_pTitleLabel->SetVisible( false );

	int nTitleWidth = 0;
	int nTitleHeight = 0;
	m_pTitleLabel->GetTextSize( nTitleWidth, nTitleHeight );
	m_nTitleBarHeight = nTitleHeight + 6;

	UpdateSubMenuSize();
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorUISubMenu::~CEditorUISubMenu( void )
{
	if ( m_pTitleLabel != NULL )
	{
		delete m_pTitleLabel;
	}

	for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
	{
		if ( m_pSubMenuItems[i] != NULL )
		{
			delete m_pSubMenuItems[i];
		}
	}

	for ( int i = 0; i < m_vErrorLabels.size(); ++i )
	{
		if ( m_vErrorLabels[i] != NULL )
		{
			delete m_vErrorLabels[i];
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Retrieve submenu title label
//-----------------------------------------------------------------------------
CEditorUILabel *CEditorUISubMenu::GetTitleLabel( void ) const
{
	return m_pTitleLabel;
}

//-----------------------------------------------------------------------------
// Purpose: Render the submenu background, separators, borders, errors, and items
//-----------------------------------------------------------------------------
void CEditorUISubMenu::Render( void )
{
	if ( !m_bEnabled || !m_bVisible )
	{
		return;
	}

	CQP2EditorViewport *pViewport = GetViewport();

	if ( m_bFullyVisible )
	{
		if ( !m_bIsFlyOut )
		{
			pViewport->Draw2DQuadFilled( m_nX, m_nY, m_nWidth, m_nTitleBarHeight, MENU_TITLE_BAR_COLOR );
			RenderErrors();
		}

		pViewport->Draw2DQuadFilled( m_nX, m_nY + m_nTitleBarHeight, 40, m_nHeight - m_nTitleBarHeight, MENU_ICON_AREA_COLOR );
		pViewport->Draw2DQuadFilled( m_nX + 40, m_nY + m_nTitleBarHeight, m_nWidth - 40, m_nHeight - m_nTitleBarHeight, MENU_BACKGROUND_COLOR );

		int nSeparatorXPos = m_nX + 45;
		int nSeparatorWidth = m_nWidth - 50;
		for ( int i = 0; i < m_SeparatorIndices.size(); ++i )
		{
			int nSeparatorYPos = m_nY + m_nTitleBarHeight + GetHeightAtIndex( m_SeparatorIndices[i] );
			pViewport->Draw2DLine( nSeparatorXPos, nSeparatorYPos, nSeparatorXPos + nSeparatorWidth, nSeparatorYPos, MENU_SEPARATOR_COLOR_TOP );
			pViewport->Draw2DLine( nSeparatorXPos, nSeparatorYPos + 1, nSeparatorXPos + nSeparatorWidth, nSeparatorYPos + 1, MENU_SEPARATOR_COLOR_BOTTOM );
		}

		pViewport->Draw2DBoxOutline( m_nX, m_nY + m_nTitleBarHeight, m_nWidth - 1, m_nHeight - m_nTitleBarHeight, MENU_OUTLINE_COLOR );
		pViewport->Draw2DQuadFilled( m_nX - 4, m_nY + 3, 4, m_nHeight, MENU_DROP_SHADOW_COLOR );
		pViewport->Draw2DQuadFilled( m_nX, m_nY + m_nHeight, m_nWidth - 4, 3, MENU_DROP_SHADOW_COLOR );

		m_pTitleLabel->Render();

		for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
		{
			m_pSubMenuItems[i]->Render();
		}
	}
	else
	{
		int nCurX = m_nX;
		int nCurY = m_nY;
		if ( m_nGrowX == -1 )
		{
			nCurX = (int)( (float)( m_nX + m_nWidth ) - m_flCurWidth );
		}
		if ( m_nGrowY == -1 )
		{
			nCurY = (int)( (float)( m_nY + m_nHeight ) - m_flCurHeight );
		}

		pViewport->Draw2DBoxOutline( nCurX, nCurY, (int)m_flCurWidth, (int)m_flCurHeight, MENU_OUTLINE_COLOR );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Position submenu and align title label inside the title bar
//-----------------------------------------------------------------------------
void CEditorUISubMenu::SetPos( int x, int y )
{
	CEditorUIPanel::SetPos( x, y );

	int nTextWidth = 0;
	int nTextHeight = 0;
	m_pTitleLabel->GetTextSize( nTextWidth, nTextHeight );
	m_pTitleLabel->SetPos( m_nX + m_nWidth - nTextWidth - 3, m_nY + ( m_nTitleBarHeight / 2 ) - ( nTextHeight / 2 ) );
}

//-----------------------------------------------------------------------------
// Purpose: Show or hide submenu, title label, and child items
//-----------------------------------------------------------------------------
void CEditorUISubMenu::SetVisible( bool bVisible )
{
	CEditorUIPanel::SetVisible( bVisible );

	if ( m_bIsFlyOut )
	{
		m_pTitleLabel->SetVisible( false );
	}
	else
	{
		m_pTitleLabel->SetVisible( bVisible );
	}

	for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
	{
		m_pSubMenuItems[i]->SetVisible( bVisible );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Append a menu item to the submenu
//-----------------------------------------------------------------------------
void CEditorUISubMenu::AddItem( CEditorUISubMenuItem *pSubMenuItem )
{
	if ( pSubMenuItem == NULL )
	{
		return;
	}

	pSubMenuItem->SetMenuItemIndex( m_pSubMenuItems.size() );
	pSubMenuItem->SetVisible( false );
	m_pSubMenuItems.push_back( pSubMenuItem );
	m_bShouldUpdateSize = true;
}

//-----------------------------------------------------------------------------
// Purpose: Insert a visual separator after the most recently added item
//-----------------------------------------------------------------------------
void CEditorUISubMenu::AddSeparator( void )
{
	if ( m_pSubMenuItems.size() > 0 )
	{
		m_SeparatorIndices.push_back( m_pSubMenuItems.size() );
		m_bShouldUpdateSize = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Forward mouse state updates to the panel and child items
//-----------------------------------------------------------------------------
void CEditorUISubMenu::UpdateMouse( const UI_MouseState_t &mouseState )
{
	CEditorUIPanel::UpdateMouse( mouseState );

	for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
	{
		m_pSubMenuItems[i]->UpdateMouse( mouseState );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Parent menu and flyout parent accessors
//-----------------------------------------------------------------------------
void CEditorUISubMenu::SetParentMenu( CEditorUIMenu *pParentMenu )
{
	m_pParentMenu = pParentMenu;
}

CEditorUIMenu *CEditorUISubMenu::GetParentMenu( void ) const
{
	return m_pParentMenu;
}

void CEditorUISubMenu::SetParentMenuItem( CEditorUISubMenuItem *pParentMenuItem )
{
	m_pParentMenuItem = pParentMenuItem;
	if ( pParentMenuItem != NULL )
	{
		m_bIsFlyOut = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Recompute total width, height, and column widths from items
//-----------------------------------------------------------------------------
void CEditorUISubMenu::UpdateSubMenuSize( void )
{
	if ( !m_bShouldUpdateSize )
	{
		return;
	}

	m_nWidth = 0;
	m_nHeight = 0;
	m_nMaxItemWidth = 0;
	m_nMaxShortcutWidth = 0;

	if ( m_bIsFlyOut )
	{
		m_nTitleBarHeight = 0;
	}

	for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
	{
		int nItemWidth = 0;
		int nItemHeight = 0;
		int nShortcutWidth = 0;
		m_pSubMenuItems[i]->GetItemSize( nItemWidth, nItemHeight, nShortcutWidth );

		if ( nItemWidth > m_nMaxItemWidth )
		{
			m_nMaxItemWidth = nItemWidth;
		}
		if ( nShortcutWidth > m_nMaxShortcutWidth )
		{
			m_nMaxShortcutWidth = nShortcutWidth;
		}

		m_nHeight += nItemHeight;
	}

	m_nWidth = m_nMaxItemWidth + m_nMaxShortcutWidth + 10;
	m_nHeight += m_nTitleBarHeight + 10 * m_SeparatorIndices.size() + 10;
	m_bShouldUpdateSize = false;
}

//-----------------------------------------------------------------------------
// Purpose: Compute vertical offset from top of item area to item index
//-----------------------------------------------------------------------------
int CEditorUISubMenu::GetHeightAtIndex( int nIndex )
{
	int nHeight = 0;
	for ( int i = 0; i < nIndex; ++i )
	{
		nHeight += m_pSubMenuItems[i]->GetHeight();
		if ( m_SeparatorIndices.contains( i + 1 ) )
		{
			nHeight += 10;
		}
	}
	return nHeight;
}

//-----------------------------------------------------------------------------
// Purpose: Notify hide callback when submenu is hidden
//-----------------------------------------------------------------------------
void CEditorUISubMenu::HideMenu( void )
{
	if ( m_bEnabled )
	{
		EmitCallback( UI_SUB_MENU_HIDE );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Layout submenu items and show or animate the submenu open
//-----------------------------------------------------------------------------
void CEditorUISubMenu::ShowMenu( int x, int y, int nGrowX, int nGrowY )
{
	int nCurrentX = x + 5;
	int nCurrentY = y + m_nTitleBarHeight + 5;

	for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
	{
		m_pSubMenuItems[i]->SetItemPos( nCurrentX, nCurrentY, m_nMaxItemWidth, m_nMaxShortcutWidth );
		nCurrentY += m_pSubMenuItems[i]->GetHeight();
		if ( m_SeparatorIndices.contains( i + 1 ) )
		{
			nCurrentY += 10;
		}
	}

	m_bVisible = true;
	EmitCallback( UI_SUB_MENU_SHOW );

	if ( g_bAnimateMenus )
	{
		m_bFullyVisible = false;
		m_flGrowTimer = (float)( g_flCurTime + MENU_GROW_TIME );
		m_flGrowRateX = (float)m_nWidth / MENU_GROW_TIME;
		m_flGrowRateY = (float)m_nHeight / MENU_GROW_TIME;
		m_nGrowX = nGrowX;
		m_nGrowY = nGrowY;
		m_flCurWidth = ( nGrowX != 0 ) ? 0.0f : (float)m_nWidth;
		m_flCurHeight = ( nGrowY != 0 ) ? 0.0f : (float)m_nHeight;
	}
	else
	{
		m_bFullyVisible = true;
		if ( !m_bIsFlyOut )
		{
			m_pTitleLabel->SetVisible( true );
		}
		for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
		{
			m_pSubMenuItems[i]->SetVisible( true );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Close the root parent menu after a submenu item is clicked
//-----------------------------------------------------------------------------
void CEditorUISubMenu::ItemClicked( void )
{
	CEditorUISubMenu *pRootMenu = this;
	while ( pRootMenu->m_pParentMenuItem != NULL )
	{
		pRootMenu = pRootMenu->m_pParentMenuItem->GetParentSubMenu();
	}

	if ( pRootMenu->m_pParentMenu != NULL )
	{
		pRootMenu->m_pParentMenu->MarkForClose();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Query computed submenu dimensions
//-----------------------------------------------------------------------------
void CEditorUISubMenu::GetSubMenuSize( int &nWidth, int &nHeight, int &nItemWidth, int &nShortcutWidth )
{
	UpdateSubMenuSize();
	nItemWidth = m_nMaxItemWidth;
	nShortcutWidth = m_nMaxShortcutWidth;
	nWidth = m_nWidth;
	nHeight = m_nHeight;
}

//-----------------------------------------------------------------------------
// Purpose: Override column widths to align multiple stacked submenus
//-----------------------------------------------------------------------------
void CEditorUISubMenu::SetMaxSizes( int nMaxItemWidth, int nMaxShortcutWidth )
{
	m_nMaxItemWidth = nMaxItemWidth;
	m_nMaxShortcutWidth = nMaxShortcutWidth;
	m_nWidth = nMaxItemWidth + nMaxShortcutWidth + 10;
}

//-----------------------------------------------------------------------------
// Purpose: Retrieve submenu item list
//-----------------------------------------------------------------------------
const QVector< CEditorUISubMenuItem * > &CEditorUISubMenu::GetItems( void ) const
{
	return m_pSubMenuItems;
}

//-----------------------------------------------------------------------------
// Purpose: Radio-style check state helpers for flyout submenus
//-----------------------------------------------------------------------------
void CEditorUISubMenu::SetCheckedItemIndex( int nItemIndex )
{
	for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
	{
		m_pSubMenuItems[i]->SetChecked( i == nItemIndex );
	}
}

void CEditorUISubMenu::SetDefaultCheckedItemIndex( int nItemIndex )
{
	m_nInitialCheckedIndex = nItemIndex;
	SetCheckedItemIndex( nItemIndex );
}

void CEditorUISubMenu::RevertToDefaultItemIndex( void )
{
	m_pSubMenuItems[m_nInitialCheckedIndex]->Check();
}

//-----------------------------------------------------------------------------
// Purpose: Update font sizes on viewport resize
//-----------------------------------------------------------------------------
void CEditorUISubMenu::UpdateSize( int nViewportWidth, int nViewportHeight )
{
	m_pTitleLabel->UpdateSize();
	for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
	{
		m_pSubMenuItems[i]->UpdateSize( nViewportWidth, nViewportHeight );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Hit-test against this submenu and any visible child flyouts
//-----------------------------------------------------------------------------
bool CEditorUISubMenu::IsMouseInPanel( int nMouseX, int nMouseY )
{
	if ( CEditorUIPanel::IsMouseInPanel( nMouseX, nMouseY ) )
	{
		return true;
	}

	for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
	{
		CEditorUISubMenu *pFlyOut = m_pSubMenuItems[i]->GetFlyoutMenu();
		if ( pFlyOut != NULL && pFlyOut->GetVisible() && pFlyOut->IsMouseInPanel( nMouseX, nMouseY ) )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Per-frame animation update and item error check
//-----------------------------------------------------------------------------
void CEditorUISubMenu::FrameUpdate( void )
{
	for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
	{
		if ( m_pSubMenuItems[i]->GetVisible() )
		{
			m_pSubMenuItems[i]->FrameUpdate();
		}
	}

	int nMouseX = 0;
	int nMouseY = 0;
	g_pUIManager->GetMousePos( nMouseX, nMouseY );

	if ( m_bVisible && !m_bFullyVisible )
	{
		if ( m_nGrowX != 0 )
		{
			m_flCurWidth += (float)( m_flGrowRateX * g_flDeltaTime );
		}
		if ( m_nGrowY != 0 )
		{
			m_flCurHeight += (float)( m_flGrowRateY * g_flDeltaTime );
		}

		bool bMouseInPanel = IsMouseInPanel( nMouseX, nMouseY );
		if ( g_flCurTime >= m_flGrowTimer || bMouseInPanel )
		{
			m_bFullyVisible = true;
			if ( !m_bIsFlyOut )
			{
				m_pTitleLabel->SetVisible( true );
			}
			for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
			{
				m_pSubMenuItems[i]->SetVisible( true );
			}
		}
	}

	if ( m_pParentMenuItem != NULL && m_bIsConnectionsFlyout )
	{
		for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
		{
			if ( m_pSubMenuItems[i]->IsMouseInPanel( nMouseX, nMouseY ) )
			{
				break;
			}
		}
	}

	CheckItemForErrors();
}

//-----------------------------------------------------------------------------
// Purpose: Render any attached flyout submenus
//-----------------------------------------------------------------------------
void CEditorUISubMenu::RenderFlyOuts( void )
{
	for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
	{
		CEditorUISubMenu *pFlyOutMenu = m_pSubMenuItems[i]->GetFlyoutMenu();
		if ( pFlyOutMenu != NULL )
		{
			pFlyOutMenu->Render();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Enable or disable submenu and all child items
//-----------------------------------------------------------------------------
void CEditorUISubMenu::SetEnabled( bool bEnabled )
{
	CEditorUIPanel::SetEnabled( bEnabled );
	for ( int i = 0; i < m_pSubMenuItems.size(); ++i )
	{
		m_pSubMenuItems[i]->SetEnabled( bEnabled );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Mark this submenu as a connections flyout
//-----------------------------------------------------------------------------
void CEditorUISubMenu::SetIsConnectionsFlyout( void )
{
	m_bIsConnectionsFlyout = true;
}

//-----------------------------------------------------------------------------
// Purpose: Associate an editor item with this submenu for error display
//-----------------------------------------------------------------------------
void CEditorUISubMenu::SetItem( CEditorItemBase *pItem )
{
	m_pItem = pItem;
	m_uiErrorTexture = GetViewport()->LoadOpenGLTexture( "palette/item_error_icon.png" );
}

//-----------------------------------------------------------------------------
// Purpose: Rebuild error labels from the associated item's invalid flags
//-----------------------------------------------------------------------------
void CEditorUISubMenu::CheckItemForErrors( void )
{
	for ( int i = 0; i < m_vErrorLabels.size(); ++i )
	{
		if ( m_vErrorLabels[i] != NULL )
		{
			delete m_vErrorLabels[i];
		}
	}
	m_vErrorLabels.clear();

	if ( m_pItem == NULL )
	{
		return;
	}

	for ( int i = 0; i < INVALID_STATE_COUNT; ++i )
	{
		if ( m_pItem->GetInvalidFlag( (InvalidItemState_t)i ) )
		{
			CEditorUILabel *pErrorLabel = new CEditorUILabel();
			pErrorLabel->SetText( g_pUIManager->GetItemErrorString( (InvalidItemState_t)i ), true );
			pErrorLabel->SetTextFont( UI_FIXED_SMALL_FONT );
			pErrorLabel->SetTextColor( ERROR_LABEL_COLOR );
			pErrorLabel->SetVisible( true );
			m_vErrorLabels.push_back( pErrorLabel );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render item error banner above the submenu title bar
//-----------------------------------------------------------------------------
void CEditorUISubMenu::RenderErrors( void )
{
	if ( m_vErrorLabels.isEmpty() )
	{
		return;
	}

	CQP2EditorViewport *pViewport = GetViewport();

	int nErrorHeight = 0;
	for ( int i = 0; i < m_vErrorLabels.size(); ++i )
	{
		int nLabelWidth = 0;
		int nLabelHeight = 0;
		m_vErrorLabels[i]->GetTextSize( nLabelWidth, nLabelHeight );
		nErrorHeight += nLabelHeight;
	}

	nErrorHeight += ( m_vErrorLabels.size() - 1 ) * 5;
	if ( nErrorHeight < 40 )
	{
		nErrorHeight = 40;
	}
	nErrorHeight += 10;

	int nErrorY = m_nY - nErrorHeight;
	pViewport->Draw2DQuadFilled( m_nX, nErrorY, m_nWidth, nErrorHeight, ERROR_AREA_BACKGROUND_COLOR );
	pViewport->Draw2DBoxOutline( m_nX, nErrorY, m_nWidth, nErrorHeight, ERROR_AREA_BORDER_COLOR );

	int nErrorIconX = m_nX + 5;
	pViewport->Draw2DTexturedQuad( nErrorIconX, nErrorY + ( nErrorHeight / 2 ) - 20, 40, 40, m_uiErrorTexture, QColor( 255, 255, 255, 255 ) );

	int nLabelX = nErrorIconX + 45;
	int nLabelY = nErrorY + 5;
	for ( int i = 0; i < m_vErrorLabels.size(); ++i )
	{
		m_vErrorLabels[i]->SetPos( nLabelX, nLabelY );
		m_vErrorLabels[i]->Render();

		int nLabelWidth = 0;
		int nLabelHeight = 0;
		m_vErrorLabels[i]->GetTextSize( nLabelWidth, nLabelHeight );
		nLabelY += nLabelHeight + 5;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return whether this submenu is a flyout attached to a menu item
//-----------------------------------------------------------------------------
bool CEditorUISubMenu::IsFlyOut( void ) const
{
	return m_bIsFlyOut;
}
