//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Draggable item palette button for the Puzzle Maker editor UI
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruidraggablebutton.h"
#include "editoruipalette.h"
#include "editoruimanager.h"
#include "editoritemfactory.h"
#include "viewport.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUIDraggableButton::CEditorUIDraggableButton( CEditorUIPalette *pPalette )
	: CEditorUIPushButton()
	, m_nMousePressX( 0 )
	, m_nMousePressY( 0 )
	, m_bIsMouseOver( false )
	, m_flAlphaScale( 1.0f )
	, m_nItemDataIndex( -1 )
	, m_nItemSubType( -1 )
	, m_pPalette( pPalette )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorUIDraggableButton::~CEditorUIDraggableButton( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Set item data index and subtype represented by this button
//-----------------------------------------------------------------------------
void CEditorUIDraggableButton::SetIndex( int nItemDataIndex, int nItemSubType )
{
	m_nItemDataIndex = nItemDataIndex;
	m_nItemSubType = nItemSubType;
}

//-----------------------------------------------------------------------------
// Purpose: Record drag start position on left mouse button press
//-----------------------------------------------------------------------------
void CEditorUIDraggableButton::OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	if ( !m_pPalette->IsSliding() )
	{
		if ( eButton == UI_MOUSE_LEFT )
		{
			m_nMousePressX = nMouseX;
			m_nMousePressY = nMouseY;
		}

		CEditorUIPushButton::OnMousePressed( nMouseX, nMouseY, eButton );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Place item at cursor when clicked without dragging
//-----------------------------------------------------------------------------
void CEditorUIDraggableButton::ButtonClicked( void )
{
	if ( !m_pPalette->IsSliding() )
	{
		if ( m_nItemDataIndex != -1 )
		{
			GetViewport()->ClearSelection();
			GetViewport()->PlaceItemAtMouseCursor( m_nItemDataIndex, m_nItemSubType );
			g_ItemManager.EmitSound( SOUND_MENU_SELECT );
		}

		g_pUIManager->HidePalette();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Get item data index and subtype represented by this button
//-----------------------------------------------------------------------------
void CEditorUIDraggableButton::GetIndex( int &nItemDataIndex, int &nItemSubType ) const
{
	nItemDataIndex = m_nItemDataIndex;
	nItemSubType = m_nItemSubType;
}

//-----------------------------------------------------------------------------
// Purpose: Notify palette and play focus sound when cursor enters button
//-----------------------------------------------------------------------------
void CEditorUIDraggableButton::OnMouseEnter( const UI_MouseState_t &mouseState )
{
	if ( !m_pPalette->IsSliding() )
	{
		m_pPalette->SetActiveItemButton( this );
		g_ItemManager.EmitSound( SOUND_MENU_FOCUS );
		m_bIsMouseOver = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Clear hover state when cursor leaves button
//-----------------------------------------------------------------------------
void CEditorUIDraggableButton::OnMouseLeave( const UI_MouseState_t &mouseState )
{
	m_bIsMouseOver = false;
}

//-----------------------------------------------------------------------------
// Purpose: Render button clipped to the sliding palette bounds
//-----------------------------------------------------------------------------
void CEditorUIDraggableButton::Render( void )
{
	if ( m_bEnabled && m_bVisible )
	{
		CQP2EditorViewport *pViewport = GetViewport();
		int y1 = pViewport->GetViewportHeight() - m_nY - m_nHeight;
		int y2 = pViewport->GetViewportHeight() - m_nY;

		glEnable( GL_TEXTURE_2D );
		glBindTexture( GL_TEXTURE_2D, m_uiTextureID );

		QColor currentColor = m_Colors[m_eCurrentColor];
		glColor4ub( currentColor.red(), currentColor.blue(), currentColor.green(), (unsigned char)(int)( currentColor.alpha() * m_flAlphaScale ) );

		float flCurPaletteWidth = m_pPalette->GetCurrentPaletteWidth();
		int nPaletteWidth = m_pPalette->GetPaletteWidth();
		int nPaletteX = m_pPalette->GetPaletteXPos();

		if ( flCurPaletteWidth > ( nPaletteWidth + nPaletteX - m_nWidth - m_nX ) )
		{
			int x1;
			if ( flCurPaletteWidth >= (float)( nPaletteWidth + nPaletteX - m_nX ) )
			{
				x1 = (int)( flCurPaletteWidth - (float)( nPaletteWidth - m_nX ) );
			}
			else
			{
				x1 = nPaletteX;
			}

			int x2 = (int)( flCurPaletteWidth - (float)( nPaletteWidth - m_nWidth - m_nX ) );
			float flU1 = 1.0f - ( (float)( x2 - x1 ) / (float)m_nWidth );

			if ( m_bIsMouseOver )
			{
				glBegin( GL_QUADS, 1 );
					glTexCoord2f( 0.05f, 0.05f );
					glVertex3f( (float)x1, (float)y1, 0.0f );
					glTexCoord2f( 0.95f, 0.05f );
					glVertex3f( (float)x2, (float)y1, 0.0f );
					glTexCoord2f( 0.95f, 0.95f );
					glVertex3f( (float)x2, (float)y2, 0.0f );
					glTexCoord2f( 0.05f, 0.95f );
					glVertex3f( (float)x1, (float)y2, 0.0f );
				glEnd();
			}
			else
			{
				glBegin( GL_QUADS, 1 );
					glTexCoord2f( flU1, 0.0f );
					glVertex3f( (float)x1, (float)y1, 0.0f );
					glTexCoord2f( 1.0f, 0.0f );
					glVertex3f( (float)x2, (float)y1, 0.0f );
					glTexCoord2f( 1.0f, 1.0f );
					glVertex3f( (float)x2, (float)y2, 0.0f );
					glTexCoord2f( flU1, 1.0f );
					glVertex3f( (float)x1, (float)y2, 0.0f );
				glEnd();
			}
		}

		glDisable( GL_TEXTURE_2D );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set visibility and reset hover state
//-----------------------------------------------------------------------------
void CEditorUIDraggableButton::SetVisible( bool bVisible )
{
	CEditorUIPushButton::SetVisible( bVisible );
	m_bIsMouseOver = false;
}

//-----------------------------------------------------------------------------
// Purpose: Set alpha fade scale used during palette transitions
//-----------------------------------------------------------------------------
void CEditorUIDraggableButton::SetAlphaScale( float flAlphaScale )
{
	m_flAlphaScale = flAlphaScale;
}

//-----------------------------------------------------------------------------
// Purpose: Start item drag-creation once cursor moves past threshold while pressed
//-----------------------------------------------------------------------------
void CEditorUIDraggableButton::OnMouseHover( const UI_MouseState_t &mouseState )
{
	if ( !m_pPalette->IsSliding() && m_eButtonState == BUTTON_PRESSED && mouseState.m_Buttons[UI_MOUSE_LEFT] )
	{
		QVector2D vecDragStart( (float)m_nMousePressX, (float)m_nMousePressY );
		QVector2D vecDragEnd( (float)mouseState.m_nX, (float)mouseState.m_nY );

		if ( ( vecDragEnd - vecDragStart ).LengthSqr() > 64.0f )
		{
			m_eButtonState = BUTTON_NONE;

			if ( m_nItemDataIndex != -1 )
			{
				GetViewport()->ClearSelection();
				GetViewport()->StartItemDragCreation( mouseState.m_nX, mouseState.m_nY, m_nItemDataIndex, m_nItemSubType );
				g_ItemManager.EmitSound( SOUND_MENU_SELECT );
			}

			g_pUIManager->HidePalette();
		}
	}
}
