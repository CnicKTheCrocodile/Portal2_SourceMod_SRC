//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Push button UI control for the Puzzle Maker editor UI
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruipushbutton.h"
#include "editoruilabel.h"
#include "editoruimanager.h"
#include "editoruisubmenuitem.h"
#include "editoritemfactory.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUIPushButton::CEditorUIPushButton( void )
	: CEditorUIPanel()
	, m_eButtonState( BUTTON_NONE )
	, m_bAutoSize( true )
	, m_nTextWidth( 0 )
	, m_nTextHeight( 0 )
	, m_pTextLabel( NULL )
	, m_pParentMenuItem( NULL )
	, m_bPlayClickSound( false )
	, m_bPlayHoverSound( false )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorUIPushButton::~CEditorUIPushButton( void )
{
	if ( m_pTextLabel != NULL )
	{
		delete m_pTextLabel;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set button text label and font
//-----------------------------------------------------------------------------
void CEditorUIPushButton::SetText( const QString &strText, UI_TextFont_t font )
{
	if ( m_pTextLabel != NULL )
	{
		m_pTextLabel->SetText( strText );
		m_pTextLabel->SetTextFont( font );
	}
	else
	{
		m_pTextLabel = new CEditorUILabel();
		m_pTextLabel->SetText( strText );
		m_pTextLabel->SetTextFont( font );
	}

	SizeButtonUsingText();
}

//-----------------------------------------------------------------------------
// Purpose: Set button text font
//-----------------------------------------------------------------------------
void CEditorUIPushButton::SetTextFont( UI_TextFont_t font )
{
	if ( m_pTextLabel != NULL )
	{
		m_pTextLabel->SetTextFont( font );
		SizeButtonUsingText();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set button position and center text label
//-----------------------------------------------------------------------------
void CEditorUIPushButton::SetPos( int x, int y )
{
	CEditorUIPanel::SetPos( x, y );
	SetTextPos();
}

//-----------------------------------------------------------------------------
// Purpose: Center the text label within the button bounds
//-----------------------------------------------------------------------------
void CEditorUIPushButton::SetTextPos( void )
{
	if ( m_pTextLabel != NULL )
	{
		int nTextX = m_nX + ( m_nWidth / 2 ) - ( m_nTextWidth / 2 );
		int nTextY = m_nY + ( m_nHeight / 2 ) - ( m_nTextHeight / 2 );
		m_pTextLabel->SetPos( nTextX, nTextY );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set button and text label visibility
//-----------------------------------------------------------------------------
void CEditorUIPushButton::SetVisible( bool bVisible )
{
	if ( m_bVisible != bVisible )
	{
		m_eButtonState = BUTTON_NONE;
	}

	CEditorUIPanel::SetVisible( bVisible );

	if ( m_pTextLabel != NULL )
	{
		m_pTextLabel->SetVisible( bVisible );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Update button dimensions after a viewport resize
//-----------------------------------------------------------------------------
void CEditorUIPushButton::UpdateSize( int nViewportWidth, int nViewportHeight )
{
	if ( m_pTextLabel != NULL )
	{
		m_pTextLabel->UpdateSize();
	}

	SizeButtonUsingText();
}

//-----------------------------------------------------------------------------
// Purpose: Update button highlight color while hovered
//-----------------------------------------------------------------------------
void CEditorUIPushButton::OnMouseHover( const UI_MouseState_t &mouseState )
{
	if ( m_bHasFocus )
	{
		if ( mouseState.m_Buttons[UI_MOUSE_LEFT] )
		{
			m_eCurrentColor = UI_MOUSE_DOWN_COLOR;
		}
	}
	else if ( g_pUIManager->GetFocusPanel() == NULL )
	{
		m_eCurrentColor = UI_MOUSE_HOVER_COLOR;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle mouse entering the button
//-----------------------------------------------------------------------------
void CEditorUIPushButton::OnMouseEnter( const UI_MouseState_t &mouseState )
{
	CEditorUIPanel::OnMouseEnter( mouseState );

	if ( m_bPlayHoverSound )
	{
		g_ItemManager.EmitSound( SOUND_MENU_FOCUS );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle mouse leaving the button
//-----------------------------------------------------------------------------
void CEditorUIPushButton::OnMouseLeave( const UI_MouseState_t &mouseState )
{
	m_eCurrentColor = UI_NORMAL_COLOR;
	CEditorUIPanel::OnMouseLeave( mouseState );
}

//-----------------------------------------------------------------------------
// Purpose: Handle mouse button press on the button
//-----------------------------------------------------------------------------
void CEditorUIPushButton::OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	if ( eButton == UI_MOUSE_LEFT )
	{
		m_eCurrentColor = UI_MOUSE_DOWN_COLOR;
		m_eButtonState = BUTTON_PRESSED;
	}

	CEditorUIPanel::OnMousePressed( nMouseX, nMouseY, eButton );
}

//-----------------------------------------------------------------------------
// Purpose: Handle mouse button release on the button
//-----------------------------------------------------------------------------
void CEditorUIPushButton::OnMouseReleased( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	if ( eButton == UI_MOUSE_LEFT )
	{
		if ( IsMouseInPanel( nMouseX, nMouseY ) && m_eButtonState == BUTTON_PRESSED )
		{
			ButtonClicked();
			m_eCurrentColor = UI_MOUSE_HOVER_COLOR;
		}
		m_eButtonState = BUTTON_NONE;
	}

	CEditorUIPanel::OnMouseReleased( nMouseX, nMouseY, eButton );
}

//-----------------------------------------------------------------------------
// Purpose: Trigger click action, sound, and callback
//-----------------------------------------------------------------------------
void CEditorUIPushButton::ButtonClicked( void )
{
	if ( m_pParentMenuItem != NULL )
	{
		m_pParentMenuItem->ButtonClicked( this );
	}

	if ( m_bPlayClickSound )
	{
		g_ItemManager.EmitSound( SOUND_MENU_SELECT );
	}

	EmitCallback( UI_MOUSE_CLICKED );
}

//-----------------------------------------------------------------------------
// Purpose: Get button text label
//-----------------------------------------------------------------------------
CEditorUILabel *CEditorUIPushButton::GetLabel( void ) const
{
	return m_pTextLabel;
}

//-----------------------------------------------------------------------------
// Purpose: Auto-size button around its text label
//-----------------------------------------------------------------------------
void CEditorUIPushButton::SizeButtonUsingText( void )
{
	if ( m_bAutoSize && m_pTextLabel != NULL )
	{
		m_pTextLabel->GetTextSize( m_nTextWidth, m_nTextHeight );
		m_nWidth = m_nTextWidth + 10;
		m_nHeight = m_nTextHeight + 10;
		SetTextPos();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Render button background and text label
//-----------------------------------------------------------------------------
void CEditorUIPushButton::Render( void )
{
	CEditorUIPanel::Render();

	if ( m_bEnabled && m_bVisible )
	{
		if ( m_pTextLabel != NULL )
		{
			m_pTextLabel->Render();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set owning submenu item
//-----------------------------------------------------------------------------
void CEditorUIPushButton::SetParentMenuItem( CEditorUISubMenuItem *pParentMenuItem )
{
	m_pParentMenuItem = pParentMenuItem;
}

//-----------------------------------------------------------------------------
// Purpose: Get owning submenu item
//-----------------------------------------------------------------------------
CEditorUISubMenuItem *CEditorUIPushButton::GetParentMenuItem( void )
{
	return m_pParentMenuItem;
}

//-----------------------------------------------------------------------------
// Purpose: Enable or disable click sound feedback
//-----------------------------------------------------------------------------
void CEditorUIPushButton::PlayClickSound( bool bPlayClickSound )
{
	m_bPlayClickSound = bPlayClickSound;
}

//-----------------------------------------------------------------------------
// Purpose: Enable or disable hover sound feedback
//-----------------------------------------------------------------------------
void CEditorUIPushButton::PlayHoverSound( bool bPlayHoverSound )
{
	m_bPlayHoverSound = bPlayHoverSound;
}
