//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Base UI panel class for the Portal 2 Puzzle Maker editor UI
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruipanel.h"
#include "editoruimanager.h"
#include "viewport.h"
#include "render_utils.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUIPanel::CEditorUIPanel( void )
	: m_bEnabled( true )
	, m_bGreyedOut( false )
	, m_nX( 0 )
	, m_nY( 0 )
	, m_nWidth( 0 )
	, m_nHeight( 0 )
	, m_bVisible( true )
	, m_bDrawBorder( false )
	, m_uiTextureID( 0 )
	, m_eCurrentColor( UI_NORMAL_COLOR )
	, m_bPrevMouseInPanel( false )
	, m_bHasFocus( false )
	, m_bCanHaveFocus( true )
{
	for ( int i = 0; i < UI_MOUSE_BUTTON_COUNT; ++i )
	{
		m_bPrevMouseButtons[i] = false;
	}

	for ( int i = 0; i < UI_COLOR_TYPE_COUNT; ++i )
	{
		m_Colors[i] = QColor( 255, 255, 255, 255 );
	}

	for ( int i = 0; i < UI_CALLBACK_COUNT; ++i )
	{
		m_pCallbackFuncs[i] = NULL;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Load panel-specific resources
//-----------------------------------------------------------------------------
void CEditorUIPanel::LoadResources( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Render the panel quad and optional border
//-----------------------------------------------------------------------------
void CEditorUIPanel::Render( void )
{
	if ( m_bEnabled && m_bVisible )
	{
		CQP2EditorViewport *pViewport = GetViewport();

		if ( m_uiTextureID != 0 )
		{
			pViewport->Draw2DTexturedQuad( m_nX, m_nY, m_nWidth, m_nHeight, m_uiTextureID, m_Colors[m_eCurrentColor] );
		}
		else
		{
			pViewport->Draw2DQuadFilled( m_nX, m_nY, m_nWidth, m_nHeight, m_Colors[m_eCurrentColor] );
		}

		if ( m_bDrawBorder )
		{
			pViewport->Draw2DBoxOutline( m_nX, m_nY, m_nWidth, m_nHeight, m_Colors[UI_BORDER_COLOR] );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set panel position
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetPos( int x, int y )
{
	m_nX = x;
	m_nY = y;
}

//-----------------------------------------------------------------------------
// Purpose: Get panel position
//-----------------------------------------------------------------------------
void CEditorUIPanel::GetPos( int &x, int &y ) const
{
	x = m_nX;
	y = m_nY;
}

//-----------------------------------------------------------------------------
// Purpose: Get panel X position
//-----------------------------------------------------------------------------
int CEditorUIPanel::GetXPos( void ) const
{
	return m_nX;
}

//-----------------------------------------------------------------------------
// Purpose: Get panel Y position
//-----------------------------------------------------------------------------
int CEditorUIPanel::GetYPos( void ) const
{
	return m_nY;
}

//-----------------------------------------------------------------------------
// Purpose: Set panel size
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetSize( int width, int height )
{
	m_nWidth = width;
	m_nHeight = height;
}

//-----------------------------------------------------------------------------
// Purpose: Get panel size
//-----------------------------------------------------------------------------
void CEditorUIPanel::GetSize( int &width, int &height ) const
{
	width = m_nWidth;
	height = m_nHeight;
}

//-----------------------------------------------------------------------------
// Purpose: Set panel width
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetWidth( int width )
{
	m_nWidth = width;
}

//-----------------------------------------------------------------------------
// Purpose: Get panel width
//-----------------------------------------------------------------------------
int CEditorUIPanel::GetWidth( void ) const
{
	return m_nWidth;
}

//-----------------------------------------------------------------------------
// Purpose: Set panel height
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetHeight( int height )
{
	m_nHeight = height;
}

//-----------------------------------------------------------------------------
// Purpose: Get panel height
//-----------------------------------------------------------------------------
int CEditorUIPanel::GetHeight( void ) const
{
	return m_nHeight;
}

//-----------------------------------------------------------------------------
// Purpose: Set panel visibility
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetVisible( bool bVisible )
{
	m_bVisible = bVisible;
}

//-----------------------------------------------------------------------------
// Purpose: Get panel visibility
//-----------------------------------------------------------------------------
bool CEditorUIPanel::GetVisible( void ) const
{
	return m_bVisible;
}

//-----------------------------------------------------------------------------
// Purpose: Set panel enabled state
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetEnabled( bool bEnabled )
{
	m_bEnabled = bEnabled;
}

//-----------------------------------------------------------------------------
// Purpose: Get panel enabled state
//-----------------------------------------------------------------------------
bool CEditorUIPanel::GetEnabled( void ) const
{
	return m_bEnabled;
}

//-----------------------------------------------------------------------------
// Purpose: Set panel greyed-out state
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetGreyedOut( bool bGreyedOut )
{
	m_bGreyedOut = bGreyedOut;
}

//-----------------------------------------------------------------------------
// Purpose: Get panel greyed-out state
//-----------------------------------------------------------------------------
bool CEditorUIPanel::GetGreyedOut( void ) const
{
	return m_bGreyedOut;
}

//-----------------------------------------------------------------------------
// Purpose: Set panel border visibility
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetBorderVisible( bool bBorder )
{
	m_bDrawBorder = bBorder;
}

//-----------------------------------------------------------------------------
// Purpose: Get panel border visibility
//-----------------------------------------------------------------------------
bool CEditorUIPanel::GetBorderVisible( void ) const
{
	return m_bDrawBorder;
}

//-----------------------------------------------------------------------------
// Purpose: Set color for a specific panel color slot
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetColor( UI_ColorTypes_t colorType, const QColor &color )
{
	m_Colors[colorType] = color;
}

//-----------------------------------------------------------------------------
// Purpose: Get color for a specific panel color slot
//-----------------------------------------------------------------------------
QColor CEditorUIPanel::GetColor( UI_ColorTypes_t colorType ) const
{
	return m_Colors[colorType];
}

//-----------------------------------------------------------------------------
// Purpose: Set active color slot
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetCurrentColor( UI_ColorTypes_t colorType )
{
	m_eCurrentColor = colorType;
}

//-----------------------------------------------------------------------------
// Purpose: Get active color slot
//-----------------------------------------------------------------------------
UI_ColorTypes_t CEditorUIPanel::GetCurrentColor( void ) const
{
	return m_eCurrentColor;
}

//-----------------------------------------------------------------------------
// Purpose: Set panel texture ID
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetTexture( unsigned int uiTextureID )
{
	m_uiTextureID = uiTextureID;
}

//-----------------------------------------------------------------------------
// Purpose: Get panel texture ID
//-----------------------------------------------------------------------------
unsigned int CEditorUIPanel::GetTexture( void ) const
{
	return m_uiTextureID;
}

//-----------------------------------------------------------------------------
// Purpose: Set whether panel can take mouse focus
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetCanHaveFocus( bool bCanHaveFocus )
{
	m_bCanHaveFocus = bCanHaveFocus;
}

//-----------------------------------------------------------------------------
// Purpose: Return whether panel can take mouse focus
//-----------------------------------------------------------------------------
bool CEditorUIPanel::CanHaveFocus( void ) const
{
	return m_bCanHaveFocus;
}

//-----------------------------------------------------------------------------
// Purpose: Set focus state
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetFocus( bool bFocus )
{
	m_bHasFocus = bFocus;
}

//-----------------------------------------------------------------------------
// Purpose: Get focus state
//-----------------------------------------------------------------------------
bool CEditorUIPanel::GetFocus( void ) const
{
	return m_bHasFocus;
}

//-----------------------------------------------------------------------------
// Purpose: Process mouse movement and button transitions for this panel
//-----------------------------------------------------------------------------
void CEditorUIPanel::UpdateMouse( const UI_MouseState_t &mouseState )
{
	if ( m_bEnabled && !m_bGreyedOut )
	{
		bool bMouseInPanel = IsMouseInPanel( mouseState.m_nX, mouseState.m_nY );
		if ( bMouseInPanel )
		{
			if ( !m_bPrevMouseInPanel )
			{
				OnMouseEnter( mouseState );
			}
		}
		else if ( m_bPrevMouseInPanel )
		{
			OnMouseLeave( mouseState );
		}

		m_bPrevMouseInPanel = bMouseInPanel;

		if ( bMouseInPanel )
		{
			OnMouseHover( mouseState );

			for ( int i = 0; i < UI_MOUSE_BUTTON_COUNT; ++i )
			{
				if ( mouseState.m_Buttons[i] )
				{
					if ( !m_bPrevMouseButtons[i] )
					{
						if ( m_bCanHaveFocus && m_bEnabled )
						{
							g_pUIManager->SetFocusPanel( this );
						}
						OnMousePressed( mouseState.m_nX, mouseState.m_nY, (UI_MouseButtons)i );
					}
				}
				else if ( m_bPrevMouseButtons[i] )
				{
					OnMouseReleased( mouseState.m_nX, mouseState.m_nY, (UI_MouseButtons)i );
					if ( m_bCanHaveFocus )
					{
						g_pUIManager->SetFocusPanel( NULL );
					}
				}

				if ( mouseState.m_Buttons[i] )
				{
					OnMouseDown( mouseState.m_nX, mouseState.m_nY, (UI_MouseButtons)i );
				}
			}
		}
		else if ( m_bHasFocus )
		{
			for ( int i = 0; i < UI_MOUSE_BUTTON_COUNT; ++i )
			{
				if ( !mouseState.m_Buttons[i] && m_bPrevMouseButtons[i] )
				{
					OnMouseReleased( mouseState.m_nX, mouseState.m_nY, (UI_MouseButtons)i );
					if ( m_bCanHaveFocus )
					{
						g_pUIManager->SetFocusPanel( NULL );
					}
				}
			}
		}

		for ( int i = 0; i < UI_MOUSE_BUTTON_COUNT; ++i )
		{
			m_bPrevMouseButtons[i] = mouseState.m_Buttons[i];
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Hit-test mouse coordinates against panel bounds
//-----------------------------------------------------------------------------
bool CEditorUIPanel::IsMouseInPanel( int nMouseX, int nMouseY )
{
	if ( nMouseX >= m_nX && nMouseX < m_nX + m_nWidth &&
		 nMouseY >= m_nY && nMouseY < m_nY + m_nHeight )
	{
		return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Mouse enter handler
//-----------------------------------------------------------------------------
void CEditorUIPanel::OnMouseEnter( const UI_MouseState_t &mouseState )
{
	EmitCallback( UI_MOUSE_ENTER );
}

//-----------------------------------------------------------------------------
// Purpose: Mouse leave handler
//-----------------------------------------------------------------------------
void CEditorUIPanel::OnMouseLeave( const UI_MouseState_t &mouseState )
{
	EmitCallback( UI_MOUSE_LEAVE );
}

//-----------------------------------------------------------------------------
// Purpose: Mouse hover handler
//-----------------------------------------------------------------------------
void CEditorUIPanel::OnMouseHover( const UI_MouseState_t &mouseState )
{
	EmitCallback( UI_MOUSE_HOVER );
}

//-----------------------------------------------------------------------------
// Purpose: Mouse pressed handler
//-----------------------------------------------------------------------------
void CEditorUIPanel::OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	EmitCallback( UI_MOUSE_PRESSED );
}

//-----------------------------------------------------------------------------
// Purpose: Mouse released handler
//-----------------------------------------------------------------------------
void CEditorUIPanel::OnMouseReleased( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	if ( IsMouseInPanel( nMouseX, nMouseY ) )
	{
		EmitCallback( UI_MOUSE_RELEASED );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Mouse down handler
//-----------------------------------------------------------------------------
void CEditorUIPanel::OnMouseDown( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	EmitCallback( UI_MOUSE_DOWN );
}

//-----------------------------------------------------------------------------
// Purpose: Register a callback function for a UI event type
//-----------------------------------------------------------------------------
void CEditorUIPanel::SetCallback( UI_CallbackTypes_t callbackType, void (*pCallbackFunc)( CEditorUIPanel * ) )
{
	m_pCallbackFuncs[callbackType] = pCallbackFunc;
}

//-----------------------------------------------------------------------------
// Purpose: Invoke the registered callback for a UI event type
//-----------------------------------------------------------------------------
void CEditorUIPanel::EmitCallback( UI_CallbackTypes_t callbackType )
{
	if ( m_pCallbackFuncs[callbackType] != NULL )
	{
		m_pCallbackFuncs[callbackType]( this );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Resize panel in response to viewport dimension changes
//-----------------------------------------------------------------------------
void CEditorUIPanel::UpdateSize( int nViewportWidth, int nViewportHeight )
{
}
