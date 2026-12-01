//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Common editor UI declarations and input state structures
//
//==========================================================================//

#ifndef EDITORUIDECLARATIONS_H
#define EDITORUIDECLARATIONS_H

#ifdef _WIN32
#pragma once
#endif

enum UI_MouseButtons
{
	UI_MOUSE_LEFT = 0,
	UI_MOUSE_RIGHT = 1,
	UI_MOUSE_MID = 2,
	UI_MOUSE_BUTTON_COUNT = 3,
};

enum UI_ColorScheme_t
{
	UI_COLOR_SCHEME_BUTTON = 0,
	UI_COLOR_SCHEME_MENU_ITEM = 1,
};

struct UI_MouseState_t
{
	int		m_nX;
	int		m_nY;
	bool	m_Buttons[UI_MOUSE_BUTTON_COUNT];
};

#endif // EDITORUIDECLARATIONS_H
