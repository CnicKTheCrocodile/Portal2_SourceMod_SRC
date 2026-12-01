//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Localized text label control for the Puzzle Maker editor UI
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruilabel.h"
#include "editoruimanager.h"
#include "viewport.h"
#include "render_utils.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUILabel::CEditorUILabel( void )
	: m_TextColor( 0, 0, 0, 255 )
	, m_TextFont( UI_MEDIUM_FONT )
	, m_pwcsLocalizedText( NULL )
	, m_nXPos( 0 )
	, m_nYPos( 0 )
	, m_nWidth( 0 )
	, m_nHeight( 0 )
	, m_bVisible( false )
	, m_bDrawBorder( false )
{
	SetTextSize();
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorUILabel::~CEditorUILabel( void )
{
	delete [] m_pwcsLocalizedText;
}

//-----------------------------------------------------------------------------
// Purpose: Set localized label text and recompute extents
//-----------------------------------------------------------------------------
void CEditorUILabel::SetText( const QString &strText, bool bLocalize )
{
	if ( m_pwcsLocalizedText != NULL )
	{
		delete [] m_pwcsLocalizedText;
	}

	g_pUIManager->GetLocalizedString( strText, &m_pwcsLocalizedText, bLocalize );
	SetTextSize();
}

//-----------------------------------------------------------------------------
// Purpose: Append localized text to the existing label text
//-----------------------------------------------------------------------------
void CEditorUILabel::AddText( const QString &strText, bool bLocalize )
{
	wchar_t *pwcsNewString = NULL;
	g_pUIManager->GetLocalizedString( strText, &pwcsNewString, bLocalize );

	int nOldLength = V_wcslen( m_pwcsLocalizedText );
	int nNewLength = V_wcslen( pwcsNewString );
	int nTotalLength = nOldLength + nNewLength + 1;

	wchar_t *pwcsFullString = new wchar_t[nTotalLength];
	V_wcsncpy( pwcsFullString, m_pwcsLocalizedText, nTotalLength * sizeof( wchar_t ) );
	V_wcsncat( pwcsFullString, pwcsNewString, nTotalLength * sizeof( wchar_t ) );

	delete [] pwcsNewString;
	delete [] m_pwcsLocalizedText;

	m_pwcsLocalizedText = pwcsFullString;
	SetTextSize();
}

//-----------------------------------------------------------------------------
// Purpose: Set text color
//-----------------------------------------------------------------------------
void CEditorUILabel::SetTextColor( const QColor &textColor )
{
	m_TextColor = textColor;
}

//-----------------------------------------------------------------------------
// Purpose: Get text color
//-----------------------------------------------------------------------------
QColor CEditorUILabel::GetTextColor( void ) const
{
	return m_TextColor;
}

//-----------------------------------------------------------------------------
// Purpose: Set text font and recompute extents
//-----------------------------------------------------------------------------
void CEditorUILabel::SetTextFont( UI_TextFont_t fontType )
{
	m_TextFont = fontType;
	SetTextSize();
}

//-----------------------------------------------------------------------------
// Purpose: Recompute text dimensions after a font/viewport resize
//-----------------------------------------------------------------------------
void CEditorUILabel::UpdateSize( void )
{
	SetTextSize();
}

//-----------------------------------------------------------------------------
// Purpose: Set label position
//-----------------------------------------------------------------------------
void CEditorUILabel::SetPos( int x, int y )
{
	m_nXPos = x;
	m_nYPos = y;
}

//-----------------------------------------------------------------------------
// Purpose: Get label position
//-----------------------------------------------------------------------------
void CEditorUILabel::GetPos( int &x, int &y )
{
	x = m_nXPos;
	y = m_nYPos;
}

//-----------------------------------------------------------------------------
// Purpose: Set label visibility
//-----------------------------------------------------------------------------
void CEditorUILabel::SetVisible( bool bVisible )
{
	m_bVisible = bVisible;
}

//-----------------------------------------------------------------------------
// Purpose: Get label visibility
//-----------------------------------------------------------------------------
bool CEditorUILabel::GetVisible( void ) const
{
	return m_bVisible;
}

//-----------------------------------------------------------------------------
// Purpose: Queue label text for rendering and optionally draw debug border
//-----------------------------------------------------------------------------
void CEditorUILabel::Render( void )
{
	if ( m_bVisible )
	{
		g_pUIManager->AddText( m_pwcsLocalizedText, m_nXPos, m_nYPos, m_TextFont, m_TextColor );

		if ( m_bDrawBorder )
		{
			GetViewport()->Draw2DBoxOutline( m_nXPos, m_nYPos, m_nWidth, m_nHeight, m_TextColor );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Compute text bounding dimensions using the active UI font
//-----------------------------------------------------------------------------
void CEditorUILabel::SetTextSize( void )
{
	if ( m_pwcsLocalizedText != NULL )
	{
		QFontMetrics fontMetrics( g_pUIManager->GetFont( m_TextFont ) );
		QRect textRect = fontMetrics.tightBoundingRect( m_pwcsLocalizedText );
		m_nWidth = textRect.width();
		m_nHeight = textRect.height();
	}
	else
	{
		m_nWidth = 0;
		m_nHeight = 0;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Get computed text dimensions
//-----------------------------------------------------------------------------
void CEditorUILabel::GetTextSize( int &nWidth, int &nHeight )
{
	nWidth = m_nWidth;
	nHeight = m_nHeight;
}

//-----------------------------------------------------------------------------
// Purpose: Set whether to draw a border around the label
//-----------------------------------------------------------------------------
void CEditorUILabel::SetDrawBorder( bool bDrawBorder )
{
	m_bDrawBorder = bDrawBorder;
}

//-----------------------------------------------------------------------------
// Purpose: Get whether a border is drawn around the label
//-----------------------------------------------------------------------------
bool CEditorUILabel::GetDrawBorder( void ) const
{
	return m_bDrawBorder;
}
