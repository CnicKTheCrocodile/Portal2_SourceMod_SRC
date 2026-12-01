//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Editor UI text rendering structures and font enumerations
//
//==========================================================================//

#ifndef EDITORUITEXTRENDERING_H
#define EDITORUITEXTRENDERING_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"

enum UI_TextFont_t
{
	UI_SMALL_FONT = 0,
	UI_MEDIUM_FONT = 1,
	UI_LARGE_FONT = 2,
	UI_FIXED_SMALL_FONT = 3,
	UI_FIXED_SMALL_FONT_ITALIC = 4,
	UI_FIXED_TINY_FONT = 5,
	UI_FIXED_MENU_FONT_BOLD = 6,
	UI_FIXED_MEDIUM_FONT = 7,
	UI_TEXT_FONT_COUNT = 8,
};

struct TextRenderData_t
{
	wchar_t			*pwcsText;
	int				x;
	int				y;
	QColor			color;
	UI_TextFont_t	font;
};

#endif // EDITORUITEXTRENDERING_H
