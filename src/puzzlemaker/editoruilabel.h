//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Localized text label control for the Puzzle Maker editor UI
//
//==========================================================================//

#ifndef EDITORUILABEL_H
#define EDITORUILABEL_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "editoruitextrendering.h"

class CEditorUILabel
{
public:
	CEditorUILabel( void );
	~CEditorUILabel( void );

	void SetPos( int x, int y );
	void GetPos( int &x, int &y );

	void SetText( const QString &strText, bool bLocalize = true );
	void AddText( const QString &strText, bool bLocalize = true );
	void SetTextColor( const QColor &textColor );
	QColor GetTextColor( void ) const;
	void SetTextFont( UI_TextFont_t fontType );
	void GetTextSize( int &nWidth, int &nHeight );

	void SetVisible( bool bVisible );
	bool GetVisible( void ) const;

	void SetDrawBorder( bool bDrawBorder );
	bool GetDrawBorder( void ) const;

	void UpdateSize( void );
	void Render( void );

private:
	void SetTextSize( void );

	QColor			m_TextColor;
	UI_TextFont_t	m_TextFont;
	wchar_t			*m_pwcsLocalizedText;
	int				m_nXPos;
	int				m_nYPos;
	int				m_nWidth;
	int				m_nHeight;
	bool			m_bVisible;
	bool			m_bDrawBorder;
};

#endif // EDITORUILABEL_H
