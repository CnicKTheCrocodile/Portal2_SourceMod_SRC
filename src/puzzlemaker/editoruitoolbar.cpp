//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Top center toolbar (Rebuild, Undo, Redo, Play) for the editor UI
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruitoolbar.h"
#include "editoruimanager.h"
#include "editoruibordercontrols.h"
#include "editoruicallbacks.h"
#include "editoruilabel.h"
#include "editoruipushbutton.h"
#include "viewcolors.h"
#include "viewport.h"
#include "mainwindow.h"

static const QColor TOOLBAR_BUTTON_NORMAL_COLOR( 255, 255, 255, 150 );
static const QColor TOOLBAR_BUTTON_HOVER_COLOR( 255, 255, 255, 200 );
static const QColor TOOLBAR_BUTTON_PRESSED_COLOR( 255, 255, 255, 255 );

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUIToolbar::CEditorUIToolbar( void )
	: CEditorUIPanel()
	, m_nToolbarX( 0 )
	, m_nToolbarY( 0 )
	, m_nToolbarWidth( 0 )
	, m_nToolbarHeight( 0 )
	, m_nToolbarAngleDist( 0 )
{
	SetCanHaveFocus( false );

	for ( int i = 0; i < TOOLBAR_BUTTON_COUNT; ++i )
	{
		m_pButtons[i] = NULL;
	}

	SetColor( UI_NORMAL_COLOR, BORDER_CONTROL_NORMAL_COLOR );
	SetColor( UI_MOUSE_HOVER_COLOR, BORDER_CONTROL_HOVER_COLOR );
	SetColor( UI_MOUSE_DOWN_COLOR, BORDER_CONTROL_ACTIVE_COLOR );
}

//-----------------------------------------------------------------------------
// Purpose: Create toolbar buttons, load icons, and configure tooltips
//-----------------------------------------------------------------------------
void CEditorUIToolbar::LoadResources( void )
{
	for ( int i = 0; i < TOOLBAR_BUTTON_COUNT; ++i )
	{
		m_pButtons[i] = g_pUIManager->CreateUIPushButton();
		m_pButtons[i]->SetVisible( false );
		m_pButtons[i]->SetColor( UI_NORMAL_COLOR, TOOLBAR_BUTTON_NORMAL_COLOR );
		m_pButtons[i]->SetColor( UI_MOUSE_HOVER_COLOR, TOOLBAR_BUTTON_HOVER_COLOR );
		m_pButtons[i]->SetColor( UI_MOUSE_DOWN_COLOR, TOOLBAR_BUTTON_PRESSED_COLOR );
		m_pButtons[i]->PlayClickSound( true );
		m_pButtons[i]->PlayHoverSound( true );
	}

	CQP2EditorViewport *pViewport = GetViewport();

	m_pButtons[TOOLBAR_SWITCH_TO_GAME_VIEW]->SetTexture( pViewport->LoadOpenGLTexture( QString( "palette/toolbar_view.png" ) ) );
	m_pButtons[TOOLBAR_SWITCH_TO_GAME_VIEW]->SetCallback( UI_MOUSE_CLICKED, GameViewButtonCallback );

	m_pButtons[TOOLBAR_REBUILD]->SetTexture( pViewport->LoadOpenGLTexture( QString( "palette/toolbar_play.png" ) ) );
	m_pButtons[TOOLBAR_REBUILD]->SetCallback( UI_MOUSE_CLICKED, PreviewButtonCallback );

	m_pButtons[TOOLBAR_UNDO]->SetTexture( pViewport->LoadOpenGLTexture( QString( "palette/toolbar_undo.png" ) ) );
	m_pButtons[TOOLBAR_UNDO]->SetCallback( UI_MOUSE_CLICKED, UndoButtonCallback );

	m_pButtons[TOOLBAR_REDO]->SetTexture( pViewport->LoadOpenGLTexture( QString( "palette/toolbar_redo.png" ) ) );
	m_pButtons[TOOLBAR_REDO]->SetCallback( UI_MOUSE_CLICKED, RedoButtonCallback );

	m_strTooltips[TOOLBAR_SWITCH_TO_GAME_VIEW] = QString( "#PORTAL2_PuzzleEditor_Toolbar_Play" );
	m_strTooltips[TOOLBAR_REBUILD] = QString( "#PORTAL2_PuzzleEditor_Toolbar_Rebuild" );
	m_strTooltips[TOOLBAR_UNDO] = QString( "#PORTAL2_PuzzleEditor_Toolbar_Undo" );
	m_strTooltips[TOOLBAR_REDO] = QString( "#PORTAL2_PuzzleEditor_Toolbar_Redo" );

	m_pTooltipLabel = g_pUIManager->CreateLabel();
	m_pTooltipLabel->SetVisible( false );
	m_pTooltipLabel->SetTextFont( UI_FIXED_MEDIUM_FONT );
	m_pTooltipLabel->SetTextColor( QColor( 0, 0, 0, 255 ) );
}

//-----------------------------------------------------------------------------
// Purpose: Position toolbar and buttons centered at the top of the viewport
//-----------------------------------------------------------------------------
void CEditorUIToolbar::UpdateSize( int nViewportWidth, int nViewportHeight )
{
	int nButtonSize = qMax( 32, nViewportHeight / 30 );
	m_nToolbarWidth = TOOLBAR_BUTTON_COUNT * nButtonSize + ( TOOLBAR_BUTTON_COUNT - 1 ) * 13;
	m_nToolbarX = ( nViewportWidth / 2 ) - ( m_nToolbarWidth / 2 );
	m_nToolbarY = 0;

	int nButtonX = m_nToolbarX;
	for ( int i = 0; i < TOOLBAR_BUTTON_COUNT; ++i )
	{
		m_pButtons[i]->SetSize( nButtonSize, nButtonSize );
		m_pButtons[i]->SetPos( nButtonX, 0 );
		nButtonX += nButtonSize + 13;
	}

	m_nToolbarHeight = nButtonSize;
	m_nToolbarAngleDist = (int)( m_nToolbarHeight / BORDER_TRIANGLE_SLOPE_FACTOR );
	m_nX = m_nToolbarX - m_nToolbarAngleDist;
	m_nY = m_nToolbarY;
	m_nWidth = m_nToolbarWidth + 2 * m_nToolbarAngleDist;
	m_nHeight = m_nToolbarHeight;
}

//-----------------------------------------------------------------------------
// Purpose: Render toolbar background trapezoid, hovered button box, and tooltip
//-----------------------------------------------------------------------------
void CEditorUIToolbar::Render( void )
{
	if ( m_bEnabled && m_bVisible )
	{
		CQP2EditorViewport *pViewport = GetViewport();
		float flAlphaScale = g_pUIManager->GetBorderAlphaScale();

		int nMouseX, nMouseY;
		g_pUIManager->GetMousePos( nMouseX, nMouseY );

		QColor buttonNormalColor = TOOLBAR_BUTTON_NORMAL_COLOR;
		buttonNormalColor.setAlpha( (int)( buttonNormalColor.alpha() * flAlphaScale ) );

		QColor buttonHoverColor = TOOLBAR_BUTTON_HOVER_COLOR;
		buttonHoverColor.setAlpha( (int)( buttonHoverColor.alpha() * flAlphaScale ) );

		QColor buttonPressedColor = TOOLBAR_BUTTON_PRESSED_COLOR;
		buttonPressedColor.setAlpha( (int)( buttonPressedColor.alpha() * flAlphaScale ) );

		ToolbarButtons_t selectedButton = TOOLBAR_BUTTON_COUNT;
		for ( int i = 0; i < TOOLBAR_BUTTON_COUNT; ++i )
		{
			m_pButtons[i]->SetColor( UI_NORMAL_COLOR, buttonNormalColor );
			m_pButtons[i]->SetColor( UI_MOUSE_HOVER_COLOR, buttonHoverColor );
			m_pButtons[i]->SetColor( UI_MOUSE_DOWN_COLOR, buttonPressedColor );
			m_pButtons[i]->SetVisible( flAlphaScale != 0.0f );

			if ( selectedButton == TOOLBAR_BUTTON_COUNT && m_pButtons[i]->IsMouseInPanel( nMouseX, nMouseY ) )
			{
				selectedButton = (ToolbarButtons_t)i;
			}
		}

		if ( flAlphaScale == 0.0f )
		{
			m_pTooltipLabel->SetVisible( false );
		}
		else
		{
			QColor color = m_Colors[m_eCurrentColor];
			color.setAlpha( (int)( color.alpha() * flAlphaScale ) );

			pViewport->Draw2DQuadFilled( m_nToolbarX, m_nToolbarY, m_nToolbarWidth, m_nToolbarHeight, color );
			pViewport->Draw2DTriangleFilled(
				m_nX, m_nY,
				m_nToolbarX, m_nY + m_nHeight,
				m_nToolbarX, m_nY,
				color );
			pViewport->Draw2DTriangleFilled(
				m_nToolbarX + m_nToolbarWidth, m_nY,
				m_nToolbarX + m_nToolbarWidth, m_nY + m_nHeight,
				m_nX + m_nWidth, m_nY,
				color );

			if ( selectedButton == TOOLBAR_BUTTON_COUNT )
			{
				m_pTooltipLabel->SetVisible( false );
			}
			else
			{
				m_pTooltipLabel->SetText( m_strTooltips[selectedButton] );

				int nTextWidth, nTextHeight;
				m_pTooltipLabel->GetTextSize( nTextWidth, nTextHeight );

				int nTextX = m_nToolbarX + ( m_nToolbarWidth / 2 ) - ( nTextWidth / 2 );
				int nTextY = m_nToolbarY + m_nToolbarHeight + 9;
				m_pTooltipLabel->SetPos( nTextX, nTextY );
				m_pTooltipLabel->SetVisible( true );

				QColor textColor = BORDER_CONTROL_ACTIVE_TEXT_COLOR;
				textColor.setAlpha( (int)( textColor.alpha() * flAlphaScale ) );
				m_pTooltipLabel->SetTextColor( textColor );

				pViewport->Draw2DQuadFilled( nTextX - 5, nTextY - 5, nTextWidth + 10, nTextHeight + 10, QColor( 205, 208, 206, 128 ) );

				int nButtonX, nButtonY, nButtonWidth, nButtonHeight;
				m_pButtons[selectedButton]->GetPos( nButtonX, nButtonY );
				m_pButtons[selectedButton]->GetSize( nButtonWidth, nButtonHeight );

				nButtonY += 1;
				nButtonHeight -= 1;

				pViewport->Draw2DQuadFilled( nButtonX, nButtonY, nButtonWidth, nButtonHeight, QColor( 158, 255, 248, 128 ) );
				pViewport->Draw2DBoxOutline( nButtonX, nButtonY, nButtonWidth, nButtonHeight, QColor( 0, 0, 0, 255 ) );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Mouse enter handler
//-----------------------------------------------------------------------------
void CEditorUIToolbar::OnMouseEnter( const UI_MouseState_t &mouseState )
{
	CEditorUIPanel::OnMouseEnter( mouseState );
	SetCurrentColor( UI_MOUSE_HOVER_COLOR );
}

//-----------------------------------------------------------------------------
// Purpose: Mouse leave handler
//-----------------------------------------------------------------------------
void CEditorUIToolbar::OnMouseLeave( const UI_MouseState_t &mouseState )
{
	CEditorUIPanel::OnMouseLeave( mouseState );
	SetCurrentColor( UI_NORMAL_COLOR );
}
