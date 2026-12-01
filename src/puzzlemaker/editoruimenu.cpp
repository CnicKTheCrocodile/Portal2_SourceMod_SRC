//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Top-level menu container managing submenus in the Puzzle Maker UI
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruimenu.h"
#include "editoruisubmenu.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUIMenu::CEditorUIMenu( void )
	: CEditorUIPanel()
	, m_nMaxItemWidth( 0 )
	, m_nMaxShortcutWidth( 0 )
	, m_bMarkForClose( false )
{
	SetCurrentColor( UI_BACKGROUND_COLOR );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorUIMenu::~CEditorUIMenu( void )
{
	Clear();
}

//-----------------------------------------------------------------------------
// Purpose: Hide and delete all child submenus
//-----------------------------------------------------------------------------
void CEditorUIMenu::Clear( void )
{
	for ( int i = 0; i < m_pSubMenus.size(); ++i )
	{
		m_pSubMenus[i]->HideMenu();
		delete m_pSubMenus[i];
	}

	m_pSubMenus.clear();
	m_bVisible = false;
}

//-----------------------------------------------------------------------------
// Purpose: Append a submenu to this menu container
//-----------------------------------------------------------------------------
void CEditorUIMenu::AddSubMenu( CEditorUISubMenu *pSubMenu )
{
	if ( pSubMenu != NULL )
	{
		m_pSubMenus.append( pSubMenu );
		pSubMenu->SetParentMenu( this );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set visibility on all child submenus and this menu
//-----------------------------------------------------------------------------
void CEditorUIMenu::SetVisible( bool bVisible )
{
	for ( int i = 0; i < m_pSubMenus.size(); ++i )
	{
		m_pSubMenus[i]->SetVisible( bVisible );
	}

	CEditorUIPanel::SetVisible( bVisible );
}

//-----------------------------------------------------------------------------
// Purpose: Position within viewport bounds and show all submenus
//-----------------------------------------------------------------------------
void CEditorUIMenu::Enable( int nMenuPosX, int nMenuPosY, int nViewportWidth, int nViewportHeight )
{
	int nActualMenuPosX = nMenuPosX + 1;
	int nActualMenuPosY = nMenuPosY + 1;
	int nGrowX = 1;
	int nGrowY = 1;

	ComputeMenuSize();

	if ( m_nWidth > nViewportWidth - nMenuPosX )
	{
		if ( nMenuPosX >= m_nWidth )
		{
			nActualMenuPosX = nMenuPosX - m_nWidth - 1;
			nGrowX = -1;
		}
		else
		{
			nActualMenuPosX = ( nViewportWidth / 2 ) - ( m_nWidth / 2 );
		}
	}

	if ( m_nHeight > nViewportHeight - nMenuPosY )
	{
		if ( nMenuPosY >= m_nHeight )
		{
			nActualMenuPosY = nMenuPosY - m_nHeight - 1;
			nGrowY = -1;
		}
		else
		{
			nActualMenuPosY = ( nViewportHeight / 2 ) - ( m_nHeight / 2 );
		}
	}

	ShowMenu( nActualMenuPosX, nActualMenuPosY, nGrowX, nGrowY );

	m_nX = nActualMenuPosX;
	m_nY = nActualMenuPosY;
}

//-----------------------------------------------------------------------------
// Purpose: Hide this menu
//-----------------------------------------------------------------------------
void CEditorUIMenu::Disable( void )
{
	SetVisible( false );
}

//-----------------------------------------------------------------------------
// Purpose: Compute aggregate width, height, and column widths across submenus
//-----------------------------------------------------------------------------
void CEditorUIMenu::ComputeMenuSize( void )
{
	int nMaxSubMenuWidth = 0;
	m_nHeight = 0;
	m_nWidth = 0;
	m_nMaxItemWidth = 0;
	m_nMaxShortcutWidth = 0;

	for ( int i = 0; i < m_pSubMenus.size(); ++i )
	{
		int nSubMenuWidth, nSubMenuHeight, nItemWidth, nShortcutWidth;
		m_pSubMenus[i]->GetSubMenuSize( nSubMenuWidth, nSubMenuHeight, nItemWidth, nShortcutWidth );

		if ( nItemWidth > m_nMaxItemWidth )
		{
			m_nMaxItemWidth = nItemWidth;
		}

		if ( nShortcutWidth > m_nMaxShortcutWidth )
		{
			m_nMaxShortcutWidth = nShortcutWidth;
		}

		if ( nSubMenuWidth > nMaxSubMenuWidth )
		{
			nMaxSubMenuWidth = nSubMenuWidth;
		}

		m_nHeight += nSubMenuHeight;
	}

	m_nWidth = nMaxSubMenuWidth;
}

//-----------------------------------------------------------------------------
// Purpose: Stack and show each submenu starting at the specified position
//-----------------------------------------------------------------------------
void CEditorUIMenu::ShowMenu( int nMenuPosX, int nMenuPosY, int nGrowX, int nGrowY )
{
	int nCurrentY = nMenuPosY;
	for ( int i = 0; i < m_pSubMenus.size(); ++i )
	{
		m_pSubMenus[i]->SetMaxSizes( m_nMaxItemWidth, m_nMaxShortcutWidth );
		m_pSubMenus[i]->SetPos( nMenuPosX, nCurrentY );
		m_pSubMenus[i]->ShowMenu( nMenuPosX, nCurrentY, nGrowX, nGrowY );
		nCurrentY += m_pSubMenus[i]->GetHeight() + 8;
	}

	m_bVisible = true;
}

//-----------------------------------------------------------------------------
// Purpose: Render all submenus and then their open flyouts on top
//-----------------------------------------------------------------------------
void CEditorUIMenu::Render( void )
{
	if ( m_bEnabled && m_bVisible )
	{
		for ( int i = 0; i < m_pSubMenus.size(); ++i )
		{
			m_pSubMenus[i]->Render();
		}

		for ( int i = 0; i < m_pSubMenus.size(); ++i )
		{
			m_pSubMenus[i]->RenderFlyOuts();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Forward mouse state to all submenus
//-----------------------------------------------------------------------------
void CEditorUIMenu::UpdateMouse( const UI_MouseState_t &mouseState )
{
	CEditorUIPanel::UpdateMouse( mouseState );

	for ( int i = 0; i < m_pSubMenus.size(); ++i )
	{
		m_pSubMenus[i]->UpdateMouse( mouseState );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Defer menu close and cleanup until the next frame update
//-----------------------------------------------------------------------------
void CEditorUIMenu::MarkForClose( void )
{
	if ( m_bVisible )
	{
		m_bMarkForClose = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Forward viewport resize to all submenus
//-----------------------------------------------------------------------------
void CEditorUIMenu::UpdateSize( int nViewportWidth, int nViewportHeight )
{
	for ( int i = 0; i < m_pSubMenus.size(); ++i )
	{
		m_pSubMenus[i]->UpdateSize( nViewportWidth, nViewportHeight );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Check whether mouse coordinates fall inside any child submenu
//-----------------------------------------------------------------------------
bool CEditorUIMenu::IsMouseInPanel( int nMouseX, int nMouseY )
{
	for ( int i = 0; i < m_pSubMenus.size(); ++i )
	{
		if ( m_pSubMenus[i]->IsMouseInPanel( nMouseX, nMouseY ) )
		{
			return true;
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Tick visible submenus and clear menu if marked for close
//-----------------------------------------------------------------------------
void CEditorUIMenu::FrameUpdate( void )
{
	for ( int i = 0; i < m_pSubMenus.size(); ++i )
	{
		if ( m_pSubMenus[i]->GetVisible() )
		{
			m_pSubMenus[i]->FrameUpdate();
		}
	}

	if ( m_bMarkForClose )
	{
		Clear();
		m_bMarkForClose = false;
	}
}
