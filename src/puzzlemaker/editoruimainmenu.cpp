//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Top-left main menu bar (File/Edit/Help) for the Puzzle Maker UI
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruimainmenu.h"
#include "editoruimanager.h"
#include "editoruibordercontrols.h"
#include "editoruicallbacks.h"
#include "editoruilabel.h"
#include "editoruipushbutton.h"
#include "viewcolors.h"
#include "viewport.h"
#include "utils.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUIMainMenu::CEditorUIMainMenu( void )
	: CEditorUIPanel()
	, m_PrevHoveredTopMenu( UI_TOP_MENU_COUNT )
{
	SetCanHaveFocus( false );
	SetColor( UI_NORMAL_COLOR, BORDER_CONTROL_NORMAL_COLOR );
	SetColor( UI_MOUSE_HOVER_COLOR, BORDER_CONTROL_HOVER_COLOR );
	SetColor( UI_MOUSE_DOWN_COLOR, BORDER_CONTROL_ACTIVE_COLOR );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorUIMainMenu::~CEditorUIMainMenu( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Load logo texture and create File/Edit/Help top menu buttons
//-----------------------------------------------------------------------------
void CEditorUIMainMenu::LoadResources( void )
{
	m_uiLogoTexture = GetViewport()->LoadOpenGLTexture( QString( "palette/mainmenu.png" ) );

	SetPos( 0, 0 );

	QString strMenuStrings[UI_TOP_MENU_COUNT];
	strMenuStrings[UI_FILE_MENU] = QString( "PORTAL2_PuzzleEditor_MainMenu_File" );
	strMenuStrings[UI_EDIT_MENU] = QString( "PORTAL2_PuzzleEditor_MainMenu_Edit" );
	strMenuStrings[UI_HELP_MENU] = QString( "PORTAL2_PuzzleEditor_MainMenu_Help" );

	for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
	{
		m_pMenuLabels[i] = new CEditorUILabel();
		m_pMenuLabels[i]->SetText( strMenuStrings[i] );
		m_pMenuLabels[i]->SetTextFont( UI_FIXED_MENU_FONT_BOLD );
		m_pMenuLabels[i]->SetVisible( true );

		m_pMenuButtons[i] = g_pUIManager->CreateUIPushButton();
		m_pMenuButtons[i]->SetColor( UI_NORMAL_COLOR, QColor( 0, 0, 0, 0 ) );
		m_pMenuButtons[i]->SetColor( UI_MOUSE_HOVER_COLOR, QColor( 0, 0, 0, 0 ) );
		m_pMenuButtons[i]->SetColor( UI_MOUSE_DOWN_COLOR, QColor( 0, 0, 0, 0 ) );
		m_pMenuButtons[i]->SetVisible( true );
		m_pMenuButtons[i]->SetEnabled( true );
		m_pMenuButtons[i]->PlayClickSound( true );
		m_pMenuButtons[i]->PlayHoverSound( true );
	}

	m_pMenuButtons[UI_FILE_MENU]->SetCallback( UI_MOUSE_CLICKED, MainMenuButtonClickedCallback );
	m_pMenuButtons[UI_EDIT_MENU]->SetCallback( UI_MOUSE_CLICKED, EditMenuButtonClickedCallback );
	m_pMenuButtons[UI_HELP_MENU]->SetCallback( UI_MOUSE_CLICKED, HelpMenuButtonClickedCallback );
}

//-----------------------------------------------------------------------------
// Purpose: Compute logo and top-menu button layout for the viewport size
//-----------------------------------------------------------------------------
void CEditorUIMainMenu::UpdateSize( int nViewportWidth, int nViewportHeight )
{
	float flScale = ( (float)nViewportHeight / 15.0f ) / 256.0f;
	m_nLogoWidth = (int)( flScale * 1024.0f );
	m_nLogoHeight = (int)( flScale * 256.0f );

	int nMaxTextHeight = 0;
	for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
	{
		m_pMenuLabels[i]->UpdateSize();
		int nTextWidth, nTextHeight;
		m_pMenuLabels[i]->GetTextSize( nTextWidth, nTextHeight );
		if ( nTextHeight > nMaxTextHeight )
		{
			nMaxTextHeight = nTextHeight;
		}
	}

	m_nMenuTopBorderHeight = nMaxTextHeight + 10;

	int nThinBorderSize = nViewportHeight / 130;
	m_nLogoX = nThinBorderSize * 2;
	m_nLogoY = m_nMenuTopBorderHeight + nThinBorderSize;

	int nMenuButtonX = m_nX;
	int nMenuLabelX = nThinBorderSize * 2;
	int nMenuLabelY = m_nY + 5;
	int nMenuWidth = 0;

	for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
	{
		int nTextWidth, nTextHeight;
		m_pMenuLabels[i]->GetTextSize( nTextWidth, nTextHeight );

		m_pMenuButtons[i]->SetPos( nMenuButtonX, m_nY );

		int nButtonWidth;
		if ( i == 0 )
		{
			nButtonWidth = m_nLogoX + nTextWidth + 20;
		}
		else
		{
			nButtonWidth = nTextWidth + 40;
		}

		m_pMenuButtons[i]->SetSize( nButtonWidth, m_nMenuTopBorderHeight );
		m_pMenuLabels[i]->SetPos( nMenuLabelX, nMenuLabelY );

		nMenuButtonX += nButtonWidth;
		nMenuWidth += nButtonWidth;
		nMenuLabelX += nTextWidth + 40;
	}

	m_nMenuTopBorderAngle = (int)( m_nMenuTopBorderHeight / BORDER_TRIANGLE_SLOPE_FACTOR );
	if ( nMenuWidth <= m_nLogoX + m_nLogoWidth - m_nMenuTopBorderAngle )
	{
		nMenuWidth = m_nLogoX + m_nLogoWidth - m_nMenuTopBorderAngle;
	}

	SetSize( nMenuWidth, m_nMenuTopBorderHeight + m_nLogoY + m_nLogoHeight );
}

//-----------------------------------------------------------------------------
// Purpose: Render Aperture logo watermark and top menu bar items
//-----------------------------------------------------------------------------
void CEditorUIMainMenu::Render( void )
{
	if ( m_bEnabled && m_bVisible )
	{
		CQP2EditorViewport *pViewport = GetViewport();
		pViewport->Draw2DTexturedQuad( m_nLogoX, m_nLogoY, m_nLogoWidth, m_nLogoHeight, m_uiLogoTexture, BORDER_CONTROL_HOVER_COLOR );

		float flAlphaScale = g_pUIManager->GetBorderAlphaScale();
		if ( flAlphaScale != 0.0f )
		{
			int nMouseX, nMouseY;
			g_pUIManager->GetMousePos( nMouseX, nMouseY );

			int nBorderStartX = m_nX;
			for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
			{
				QColor textColor = BORDER_CONTROL_NORMAL_TEXT_COLOR;
				QColor buttonColor = BORDER_CONTROL_NORMAL_COLOR;
				bool bDrawBorder = false;

				if ( m_pMenuButtons[i]->IsMouseInPanel( nMouseX, nMouseY ) )
				{
					textColor = BORDER_CONTROL_ACTIVE_TEXT_COLOR;
					bDrawBorder = true;
				}

				textColor.setAlpha( (int)( textColor.alpha() * flAlphaScale ) );
				buttonColor.setAlpha( (int)( buttonColor.alpha() * flAlphaScale ) );

				int nButtonX, nButtonY, nButtonWidth, nButtonHeight;
				m_pMenuButtons[i]->GetPos( nButtonX, nButtonY );
				m_pMenuButtons[i]->GetSize( nButtonWidth, nButtonHeight );

				pViewport->Draw2DQuadFilled( nButtonX, nButtonY, nButtonWidth, nButtonHeight, buttonColor );
				nBorderStartX += nButtonWidth;

				if ( bDrawBorder )
				{
					nButtonX += 2;
					nButtonY += 2;
					nButtonWidth -= 8;
					nButtonHeight -= 8;
					pViewport->Draw2DQuadFilled( nButtonX, nButtonY, nButtonWidth, nButtonHeight, QColor( 158, 255, 248, 128 ) );
					pViewport->Draw2DBoxOutline( nButtonX, nButtonY + 1, nButtonWidth, nButtonHeight, QColor( 0, 0, 0, 255 ) );
				}

				m_pMenuLabels[i]->SetTextColor( textColor );
				m_pMenuLabels[i]->Render();
			}

			QColor normalColor = BORDER_CONTROL_NORMAL_COLOR;
			normalColor.setAlpha( (int)( normalColor.alpha() * flAlphaScale ) );

			if ( nBorderStartX < m_nWidth )
			{
				pViewport->Draw2DQuadFilled( nBorderStartX, m_nY, m_nWidth - nBorderStartX, m_nMenuTopBorderHeight, normalColor );
			}

			pViewport->Draw2DTriangleFilled(
				m_nX + m_nWidth, m_nY,
				m_nX + m_nWidth, m_nMenuTopBorderHeight,
				m_nX + m_nWidth + m_nMenuTopBorderAngle, m_nY,
				normalColor );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Mouse enter handler
//-----------------------------------------------------------------------------
void CEditorUIMainMenu::OnMouseEnter( const UI_MouseState_t &mouseState )
{
	CEditorUIPanel::OnMouseEnter( mouseState );
	SetCurrentColor( UI_MOUSE_HOVER_COLOR );
}

//-----------------------------------------------------------------------------
// Purpose: Mouse leave handler
//-----------------------------------------------------------------------------
void CEditorUIMainMenu::OnMouseLeave( const UI_MouseState_t &mouseState )
{
	CEditorUIPanel::OnMouseLeave( mouseState );
	SetCurrentColor( UI_NORMAL_COLOR );
}

//-----------------------------------------------------------------------------
// Purpose: Mouse pressed handler
//-----------------------------------------------------------------------------
void CEditorUIMainMenu::OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	CEditorUIPanel::OnMousePressed( nMouseX, nMouseY, eButton );
	SetCurrentColor( UI_MOUSE_DOWN_COLOR );
}

//-----------------------------------------------------------------------------
// Purpose: Mouse released handler
//-----------------------------------------------------------------------------
void CEditorUIMainMenu::OnMouseReleased( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	CEditorUIPanel::OnMouseReleased( nMouseX, nMouseY, eButton );
	SetCurrentColor( UI_MOUSE_HOVER_COLOR );
}

//-----------------------------------------------------------------------------
// Purpose: Get rightmost X coordinate including the angled end triangle
//-----------------------------------------------------------------------------
int CEditorUIMainMenu::GetRightXPos( void ) const
{
	return m_nX + m_nWidth + m_nMenuTopBorderAngle;
}

//-----------------------------------------------------------------------------
// Purpose: Get bottom Y coordinate of the top menu bar strip
//-----------------------------------------------------------------------------
int CEditorUIMainMenu::GetBottomYPos( void ) const
{
	return m_nY + m_nMenuTopBorderHeight;
}

//-----------------------------------------------------------------------------
// Purpose: Get Y coordinate where dropdown top menus open
//-----------------------------------------------------------------------------
int CEditorUIMainMenu::GetTopMenuYPos( void ) const
{
	return m_nY + m_nMenuTopBorderHeight - 4;
}

//-----------------------------------------------------------------------------
// Purpose: Get X coordinate for a specific dropdown top menu
//-----------------------------------------------------------------------------
int CEditorUIMainMenu::GetTopMenuXPos( UITopMenus_t topMenuType )
{
	return m_pMenuButtons[topMenuType]->GetXPos();
}

//-----------------------------------------------------------------------------
// Purpose: Switch active dropdown top menu on hover while a menu is already open
//-----------------------------------------------------------------------------
void CEditorUIMainMenu::FrameUpdate( void )
{
	int nMouseX, nMouseY;
	g_pUIManager->GetMousePos( nMouseX, nMouseY );

	UITopMenus_t currentHoveredTopMenu = UI_TOP_MENU_COUNT;
	for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
	{
		if ( m_pMenuButtons[i]->IsMouseInPanel( nMouseX, nMouseY ) )
		{
			currentHoveredTopMenu = (UITopMenus_t)i;
		}
	}

	if ( g_pUIManager->IsAnyTopMenuVisible() )
	{
		if ( currentHoveredTopMenu != m_PrevHoveredTopMenu && currentHoveredTopMenu != UI_TOP_MENU_COUNT )
		{
			g_pUIManager->ShowTopMenu( currentHoveredTopMenu );
		}
	}

	m_PrevHoveredTopMenu = currentHoveredTopMenu;
}

//-----------------------------------------------------------------------------
// Purpose: Test whether mouse coordinates fall inside the main menu region
//-----------------------------------------------------------------------------
bool CEditorUIMainMenu::IsMouseInMenu( int nMouseX, int nMouseY )
{
	return IsPointInQuad( m_nX, m_nY, m_nWidth + m_nMenuTopBorderAngle, m_nHeight, nMouseX, nMouseY );
}
