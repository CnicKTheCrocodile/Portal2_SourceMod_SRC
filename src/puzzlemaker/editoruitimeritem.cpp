//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Timer delay submenu item control for the Puzzle Maker editor UI
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruitimeritem.h"
#include "editoruipushbutton.h"
#include "editoruilabel.h"
#include "editoruimanager.h"
#include "editoritemfactory.h"
#include "viewport.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUITimerItem::CEditorUITimerItem( const QString &strText, CEditorUISubMenu *pParentMenu )
	: CEditorUISubMenuItem( strText, pParentMenu )
	, m_pUpButton( NULL )
	, m_pDownButton( NULL )
	, m_nCurrentTime( 0 )
	, m_nCurLeftDigit( 0 )
	, m_nCurRightDigit( 0 )
{
	CreateTimerControls();
	LoadTimerTextures();
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorUITimerItem::~CEditorUITimerItem( void )
{
	if ( m_pUpButton != NULL )
	{
		delete m_pUpButton;
	}

	if ( m_pDownButton != NULL )
	{
		delete m_pDownButton;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set timer duration in seconds (0 = infinite/no reset)
//-----------------------------------------------------------------------------
void CEditorUITimerItem::SetTime( int nTime )
{
	m_nCurrentTime = nTime;
	SetTimeString();
}

//-----------------------------------------------------------------------------
// Purpose: Get timer duration in seconds
//-----------------------------------------------------------------------------
int CEditorUITimerItem::GetTime( void ) const
{
	return m_nCurrentTime;
}

//-----------------------------------------------------------------------------
// Purpose: Create the increment and decrement push buttons
//-----------------------------------------------------------------------------
void CEditorUITimerItem::CreateTimerControls( void )
{
	CQP2EditorViewport *pViewport = GetViewport();

	m_pUpButton = new CEditorUIPushButton();
	m_pUpButton->SetTexture( pViewport->LoadOpenGLTexture( QString( "palette/timer_button_up.png" ) ) );
	m_pUpButton->SetSize( 24, 24 );
	SetButtonColors( m_pUpButton );
	m_pUpButton->SetParentMenuItem( this );

	m_pDownButton = new CEditorUIPushButton();
	m_pDownButton->SetTexture( pViewport->LoadOpenGLTexture( QString( "palette/timer_button_down.png" ) ) );
	m_pDownButton->SetSize( 24, 24 );
	SetButtonColors( m_pDownButton );
	m_pDownButton->SetParentMenuItem( this );

	ResizeSubMenuItem();
}

//-----------------------------------------------------------------------------
// Purpose: Split the current time into tens and ones digits
//-----------------------------------------------------------------------------
void CEditorUITimerItem::SetTimeString( void )
{
	m_nCurLeftDigit = m_nCurrentTime / 10;
	m_nCurRightDigit = m_nCurrentTime % 10;
}

//-----------------------------------------------------------------------------
// Purpose: Render LCD timer readout and up/down buttons
//-----------------------------------------------------------------------------
void CEditorUITimerItem::Render( void )
{
	if ( m_bEnabled && m_bVisible )
	{
		CEditorUISubMenuItem::Render();

		CQP2EditorViewport *pViewport = GetViewport();
		int nTextureWidth = m_nHeight / 2;
		int nCurTextureX = m_nTimerTextureStartX;

		pViewport->Draw2DTexturedQuad( nCurTextureX, m_nTimerTextureStartY, nTextureWidth, m_nHeight, m_uiTimerStartTexture, QColor( 255, 255, 255, 255 ) );
		nCurTextureX += nTextureWidth;

		if ( m_nCurrentTime != 0 )
		{
			pViewport->Draw2DTexturedQuad( nCurTextureX, m_nTimerTextureStartY, nTextureWidth, m_nHeight, m_uiTimerDigitsTexture[m_nCurLeftDigit], QColor( 255, 255, 255, 255 ) );
			nCurTextureX += nTextureWidth;
			pViewport->Draw2DTexturedQuad( nCurTextureX, m_nTimerTextureStartY, nTextureWidth, m_nHeight, m_uiTimerDigitsTexture[m_nCurRightDigit], QColor( 255, 255, 255, 255 ) );
			nCurTextureX += nTextureWidth;
			pViewport->Draw2DTexturedQuad( nCurTextureX, m_nTimerTextureStartY, nTextureWidth, m_nHeight, m_uiTimerTexture, QColor( 255, 255, 255, 255 ) );
		}
		else
		{
			pViewport->Draw2DTexturedQuad( nCurTextureX, m_nTimerTextureStartY, nTextureWidth, m_nHeight, m_uiTimerNullTexture, QColor( 255, 255, 255, 255 ) );
			nCurTextureX += nTextureWidth;
			pViewport->Draw2DTexturedQuad( nCurTextureX, m_nTimerTextureStartY, nTextureWidth, m_nHeight, m_uiTimerNullTexture, QColor( 255, 255, 255, 255 ) );
			nCurTextureX += nTextureWidth;
			pViewport->Draw2DTexturedQuad( nCurTextureX, m_nTimerTextureStartY, nTextureWidth, m_nHeight, m_uiNoResetTexture, QColor( 255, 255, 255, 255 ) );
		}

		m_pUpButton->Render();
		m_pDownButton->Render();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Compute submenu item dimensions from button heights and label width
//-----------------------------------------------------------------------------
void CEditorUITimerItem::ResizeSubMenuItem( void )
{
	m_nWidth = 0;
	m_nHeight = 0;

	int nTextWidth, nTextHeight;
	m_pTextLabel->GetTextSize( nTextWidth, nTextHeight );

	m_nItemWidth = nTextWidth;
	m_nShortcutWidth = 0;
	m_nWidth = nTextWidth;
	m_nHeight = m_pDownButton->GetHeight() + m_pUpButton->GetHeight() + 6;
}

//-----------------------------------------------------------------------------
// Purpose: Set visibility of timer controls (keeps text label hidden)
//-----------------------------------------------------------------------------
void CEditorUITimerItem::SetVisible( bool bVisible )
{
	CEditorUISubMenuItem::SetVisible( bVisible );
	m_pUpButton->SetVisible( bVisible );
	m_pDownButton->SetVisible( bVisible );
	m_pTextLabel->SetVisible( false );
}

//-----------------------------------------------------------------------------
// Purpose: Forward mouse state to submenu item and up/down buttons
//-----------------------------------------------------------------------------
void CEditorUITimerItem::UpdateMouse( const UI_MouseState_t &mouseState )
{
	CEditorUISubMenuItem::UpdateMouse( mouseState );
	m_pUpButton->UpdateMouse( mouseState );
	m_pDownButton->UpdateMouse( mouseState );
}

//-----------------------------------------------------------------------------
// Purpose: Enable or disable the timer item and its up/down buttons
//-----------------------------------------------------------------------------
void CEditorUITimerItem::SetEnabled( bool bEnabled )
{
	CEditorUISubMenuItem::SetEnabled( bEnabled );
	m_pUpButton->SetEnabled( bEnabled );
	m_pDownButton->SetEnabled( bEnabled );
}

//-----------------------------------------------------------------------------
// Purpose: Position LCD readout and stacked up/down buttons within the item
//-----------------------------------------------------------------------------
void CEditorUITimerItem::SetItemPos( int xPos, int yPos, int nItemWidth, int nShortcutWidth )
{
	SetPos( xPos, yPos );
	SetWidth( nItemWidth + nShortcutWidth );

	SetTimerPos();

	m_pUpButton->SetSize( 24, 24 );
	m_pUpButton->SetPos( m_nX + 3, m_nY + ( m_nHeight / 4 ) - 12 );

	m_pDownButton->SetSize( 24, 24 );
	m_pDownButton->SetPos( m_nX + 3, m_nY + m_nHeight - ( m_nHeight / 4 ) - 12 );
}

//-----------------------------------------------------------------------------
// Purpose: Apply standard shading colors to the up/down push buttons
//-----------------------------------------------------------------------------
void CEditorUITimerItem::SetButtonColors( CEditorUIPushButton *pButton )
{
	pButton->SetColor( UI_BORDER_COLOR, QColor( 0, 0, 0, 128 ) );
	pButton->SetColor( UI_NORMAL_COLOR, QColor( 210, 210, 210, 255 ) );
	pButton->SetColor( UI_MOUSE_HOVER_COLOR, QColor( 230, 230, 230, 255 ) );
	pButton->SetColor( UI_MOUSE_DOWN_COLOR, QColor( 255, 255, 255, 255 ) );
}

//-----------------------------------------------------------------------------
// Purpose: Update highlight color on hover unless hovering up/down buttons
//-----------------------------------------------------------------------------
void CEditorUITimerItem::OnMouseHover( const UI_MouseState_t &mouseState )
{
	if ( ShouldHighlight() && mouseState.m_Buttons[UI_MOUSE_LEFT] )
	{
		if ( !m_pUpButton->IsMouseInPanel( mouseState.m_nX, mouseState.m_nY ) &&
			 !m_pDownButton->IsMouseInPanel( mouseState.m_nX, mouseState.m_nY ) )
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
// Purpose: Handle mouse button press outside the up/down sub-buttons
//-----------------------------------------------------------------------------
void CEditorUITimerItem::OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	if ( eButton == UI_MOUSE_LEFT &&
		 !m_pUpButton->IsMouseInPanel( nMouseX, nMouseY ) &&
		 !m_pDownButton->IsMouseInPanel( nMouseX, nMouseY ) )
	{
		m_eCurrentColor = UI_MOUSE_DOWN_COLOR;
		m_bMousePressedOnItem = true;
	}

	CEditorUIPanel::OnMousePressed( nMouseX, nMouseY, eButton );
}

//-----------------------------------------------------------------------------
// Purpose: Handle mouse button release outside the up/down sub-buttons
//-----------------------------------------------------------------------------
void CEditorUITimerItem::OnMouseReleased( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	CEditorUIPanel::OnMouseReleased( nMouseX, nMouseY, eButton );

	if ( eButton == UI_MOUSE_LEFT )
	{
		if ( IsMouseInPanel( nMouseX, nMouseY ) &&
			 !m_pUpButton->IsMouseInPanel( nMouseX, nMouseY ) &&
			 !m_pDownButton->IsMouseInPanel( nMouseX, nMouseY ) &&
			 m_bMousePressedOnItem )
		{
			m_eCurrentColor = UI_MOUSE_HOVER_COLOR;
		}

		m_bMousePressedOnItem = false;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Increment or decrement timer value when up/down button is clicked
//-----------------------------------------------------------------------------
void CEditorUITimerItem::ButtonClicked( CEditorUIPushButton *pButton )
{
	if ( pButton == m_pUpButton )
	{
		g_ItemManager.EmitSound( SOUND_MENU_INCREMENT );
		if ( m_nCurrentTime == 0 )
		{
			m_nCurrentTime = 3;
		}
		else if ( m_nCurrentTime < 30 )
		{
			++m_nCurrentTime;
		}
	}
	else if ( pButton == m_pDownButton )
	{
		g_ItemManager.EmitSound( SOUND_MENU_DECREMENT );
		if ( m_nCurrentTime > 3 )
		{
			--m_nCurrentTime;
		}
		else if ( m_nCurrentTime == 3 )
		{
			m_nCurrentTime = 0;
		}
	}

	SetTimeString();
	EmitCallback( UI_MOUSE_CLICKED );
}

//-----------------------------------------------------------------------------
// Purpose: Compute top-left position of the LCD texture strip
//-----------------------------------------------------------------------------
void CEditorUITimerItem::SetTimerPos( void )
{
	m_nTimerTextureStartX = m_nX + 35;
	m_nTimerTextureStartY = m_nY;
}

//-----------------------------------------------------------------------------
// Purpose: Load LCD timer symbol and digit textures
//-----------------------------------------------------------------------------
void CEditorUITimerItem::LoadTimerTextures( void )
{
	CQP2EditorViewport *pViewport = GetViewport();

	m_uiTimerStartTexture = pViewport->LoadOpenGLTexture( QString( "palette/lcd_start.png" ) );
	m_uiNoResetTexture = pViewport->LoadOpenGLTexture( QString( "palette/lcdnoreset.png" ) );
	m_uiTimerTexture = pViewport->LoadOpenGLTexture( QString( "palette/lcdtimer.png" ) );
	m_uiTimerNullTexture = pViewport->LoadOpenGLTexture( QString( "palette/lcd_null.png" ) );

	QString strDigitBaseName( "palette/lcd000" );
	for ( int i = 0; i < 10; ++i )
	{
		QString strCurDigitName = strDigitBaseName + QString::number( i ) + ".png";
		m_uiTimerDigitsTexture[i] = pViewport->LoadOpenGLTexture( strCurDigitName );
	}
}
