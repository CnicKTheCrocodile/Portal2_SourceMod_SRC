//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Tri-state checkbox control for the Puzzle Maker editor UI
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruicheckbox.h"
#include "editoruisubmenuitem.h"
#include "viewport.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUICheckBox::CEditorUICheckBox( unsigned int uiCheckedTexture, unsigned int uiPartialTexture, unsigned int uiUncheckedTexture )
	: CEditorUIPushButton()
	, m_eCheckBoxState( CHECKBOX_UNCHECKED )
	, m_uiCheckedTexture( uiCheckedTexture )
	, m_uiUncheckedTexture( uiUncheckedTexture )
	, m_uiPartialTexture( uiPartialTexture )
	, m_pParentMenuItem( NULL )
{
	CEditorUIPanel::SetSize( 16, 16 );

	SetColor( UI_BORDER_COLOR, QColor( 0, 0, 0, 255 ) );
	SetColor( UI_NORMAL_COLOR, QColor( 200, 200, 200, 255 ) );
	SetColor( UI_BACKGROUND_COLOR, QColor( 200, 200, 200, 255 ) );
	SetColor( UI_MOUSE_HOVER_COLOR, QColor( 220, 220, 220, 255 ) );
	SetColor( UI_MOUSE_DOWN_COLOR, QColor( 255, 255, 255, 255 ) );
	SetCurrentColor( UI_BACKGROUND_COLOR );
}

//-----------------------------------------------------------------------------
// Purpose: Render the checkbox quad with its current state texture
//-----------------------------------------------------------------------------
void CEditorUICheckBox::Render( void )
{
	if ( m_bEnabled && m_bVisible )
	{
		QColor currentColor = m_Colors[m_eCurrentColor];
		if ( m_bGreyedOut )
		{
			currentColor = QColor( 150, 150, 150, 255 );
		}

		unsigned int uiCurrentTextureID = m_uiCheckedTexture;
		if ( m_eCheckBoxState == CHECKBOX_PARTIAL )
		{
			uiCurrentTextureID = m_uiPartialTexture;
		}
		else if ( m_eCheckBoxState == CHECKBOX_UNCHECKED )
		{
			uiCurrentTextureID = m_uiUncheckedTexture;
		}

		GetViewport()->Draw2DTexturedQuad( m_nX, m_nY, m_nWidth, m_nHeight, uiCurrentTextureID, currentColor );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set tri-state checkbox value
//-----------------------------------------------------------------------------
void CEditorUICheckBox::SetCheckBoxState( UI_CheckBoxState_t checkBoxState )
{
	m_eCheckBoxState = checkBoxState;
}

//-----------------------------------------------------------------------------
// Purpose: Get tri-state checkbox value
//-----------------------------------------------------------------------------
UI_CheckBoxState_t CEditorUICheckBox::GetCheckBoxState( void )
{
	return m_eCheckBoxState;
}

//-----------------------------------------------------------------------------
// Purpose: Checkboxes have fixed size; ignore resize requests
//-----------------------------------------------------------------------------
void CEditorUICheckBox::SetSize( int width, int height )
{
}

//-----------------------------------------------------------------------------
// Purpose: Set owning submenu item
//-----------------------------------------------------------------------------
void CEditorUICheckBox::SetParentMenuItem( CEditorUISubMenuItem *pParentMenuItem )
{
	m_pParentMenuItem = pParentMenuItem;
}

//-----------------------------------------------------------------------------
// Purpose: Toggle checkbox state and notify parent menu item and listeners
//-----------------------------------------------------------------------------
void CEditorUICheckBox::ButtonClicked( void )
{
	m_eCheckBoxState = ( m_eCheckBoxState == CHECKBOX_UNCHECKED ) ? CHECKBOX_CHECKED : CHECKBOX_UNCHECKED;

	if ( m_pParentMenuItem != NULL )
	{
		m_pParentMenuItem->CheckBoxClicked( m_eCheckBoxState );
	}

	EmitCallback( UI_CHECKBOX_CHANGE );
}
