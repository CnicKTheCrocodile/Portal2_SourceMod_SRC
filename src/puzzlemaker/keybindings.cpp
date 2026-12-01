//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Editor keyboard action bindings
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "keybindings.h"

int SHIFT = Qt::ShiftModifier;
int CONTROL = Qt::ControlModifier;
int ALT = Qt::AltModifier;
int SPACE = Qt::MetaModifier;

bool USER = false;
bool DEVELOPER = true;

KeyBinding_t s_DefaultKeyBindings[64] =
{
	{ KEYACTION_FILE_SAVE_AS,				"file_save_as",				USER,		Qt::Key_S,				CONTROL | SHIFT },
	{ KEYACTION_FILE_SAVE,					"file_save",				USER,		Qt::Key_S,				CONTROL },
	{ KEYACTION_FILE_OPEN,					"file_open",				USER,		Qt::Key_O,				CONTROL },
	{ KEYACTION_FILE_NEW,					"file_new",					USER,		Qt::Key_N,				CONTROL },
	{ KEYACTION_PREVIEW,					"export_preview",			USER,		Qt::Key_F9,				0 },
	{ KEYACTION_EXPORT_AGAIN,				"export_again",				USER,		Qt::Key_F11,			0 },
	{ KEYACTION_QUIT,						"quit",						USER,		Qt::Key_Q,				CONTROL },
	{ KEYACTION_UNDO,						"undo",						USER,		Qt::Key_Z,				CONTROL },
	{ KEYACTION_REDO,						"redo",						USER,		Qt::Key_Y,				CONTROL },
	{ KEYACTION_SELECT_ALL,					"select_all",				USER,		Qt::Key_A,				CONTROL },
	{ KEYACTION_CANCEL_CURRENT_ACTION,		"cancel_current_action",	USER,		Qt::Key_Escape,			0 },
	{ KEYACTION_GAME_VIEW,					"switch_to_game_view",		USER,		Qt::Key_Tab,			0 },
	{ KEYACTION_CONTEXT_MENU,				"context_menu",				USER,		Qt::Key_Menu,			0 },

	{ KEYACTION_MAKE_SOLID,					"make_solid",				USER,		Qt::Key_Plus,			0 },
	{ KEYACTION_MAKE_SOLID,					"make_solid",				USER,		Qt::Key_Equal,			0 },
	{ KEYACTION_MAKE_SOLID,					"make_solid",				USER,		Qt::Key_Enter,			0 },
	{ KEYACTION_MAKE_VOID,					"make_void",				USER,		Qt::Key_Minus,			0 },
	{ KEYACTION_MAKE_VOID,					"make_void",				USER,		Qt::Key_Minus,			SHIFT },
	{ KEYACTION_MAKE_VOID,					"make_void",				USER,		Qt::Key_Underscore,		0 },

	{ KEYACTION_PORTALABLE_TOGGLE,			"portalable_toggle",		USER,		Qt::Key_P,				0 },
	{ KEYACTION_PORTALABLE_INVERT,			"portalable_invert",		USER,		Qt::Key_O,				0 },
	{ KEYACTION_PORTALABLE_TRUE,			"portalable_true",			USER,		Qt::Key_BracketLeft,	0 },
	{ KEYACTION_PORTALABLE_FALSE,			"portalable_false",			USER,		Qt::Key_BracketRight,	0 },

	{ KEYACTION_DELETE_SELECTED_ITEMS,		"delete_selected_items",	USER,		Qt::Key_Delete,			0 },
	{ KEYACTION_DELETE_SELECTED_ITEMS,		"delete_selected_items",	USER,		Qt::Key_Backspace,		0 },
	{ KEYACTION_CONNECT_SELECTED_TO,		"connect_selected_to",		USER,		Qt::Key_K,				0 },
	{ KEYACTION_CONNECT_SELECTED_TO,		"connect_selected_to",		USER,		Qt::Key_Asterisk,		0 },
	{ KEYACTION_CONNECT_SELECTED_TO,		"connect_selected_to",		USER,		Qt::Key_8,				SHIFT },

	{ KEYACTION_CURSOR_LEFT,				"cursor_left",				USER,		Qt::Key_Left,			0 },
	{ KEYACTION_CURSOR_RIGHT,				"cursor_right",				USER,		Qt::Key_Right,			0 },
	{ KEYACTION_CURSOR_UP,					"cursor_up",				USER,		Qt::Key_Up,				0 },
	{ KEYACTION_CURSOR_DOWN,				"cursor_down",				USER,		Qt::Key_Down,			0 },
	{ KEYACTION_CURSOR_IN,					"cursor_in",				USER,		Qt::Key_PageUp,			0 },
	{ KEYACTION_CURSOR_OUT,					"cursor_out",				USER,		Qt::Key_PageDown,		0 },

	{ KEYACTION_VIEW_RESET,					"view_reset",				USER,		Qt::Key_Home,			0 },
	{ KEYACTION_VIEW_RESET,					"view_reset",				USER,		Qt::Key_H,				0 },
	{ KEYACTION_VIEW_UP,					"view_up",					USER,		Qt::Key_W,				0 },
	{ KEYACTION_VIEW_DOWN,					"view_down",				USER,		Qt::Key_S,				0 },
	{ KEYACTION_VIEW_LEFT,					"view_left",				USER,		Qt::Key_A,				0 },
	{ KEYACTION_VIEW_RIGHT,					"view_right",				USER,		Qt::Key_D,				0 },
	{ KEYACTION_VIEW_ORBIT_UP,				"view_orbit_up",			USER,		Qt::Key_R,				0 },
	{ KEYACTION_VIEW_ORBIT_DOWN,			"view_orbit_down",			USER,		Qt::Key_F,				0 },
	{ KEYACTION_VIEW_ORBIT_LEFT,			"view_orbit_left",			USER,		Qt::Key_Q,				0 },
	{ KEYACTION_VIEW_ORBIT_RIGHT,			"view_orbit_right",			USER,		Qt::Key_E,				0 },

	{ KEYACTION_ITEM_0,						"item_0",					USER,		Qt::Key_0,				0 },
	{ KEYACTION_ITEM_1,						"item_1",					USER,		Qt::Key_1,				0 },
	{ KEYACTION_ITEM_2,						"item_2",					USER,		Qt::Key_2,				0 },
	{ KEYACTION_ITEM_3,						"item_3",					USER,		Qt::Key_3,				0 },
	{ KEYACTION_ITEM_4,						"item_4",					USER,		Qt::Key_4,				0 },
	{ KEYACTION_ITEM_5,						"item_5",					USER,		Qt::Key_5,				0 },
	{ KEYACTION_ITEM_6,						"item_6",					USER,		Qt::Key_6,				0 },
	{ KEYACTION_ITEM_7,						"item_7",					USER,		Qt::Key_7,				0 },
	{ KEYACTION_ITEM_8,						"item_8",					USER,		Qt::Key_8,				0 },
	{ KEYACTION_ITEM_9,						"item_9",					USER,		Qt::Key_9,				0 },
	{ KEYACTION_ITEM_DUPLICATE,				"item_duplicate",			USER,		Qt::Key_D,				CONTROL },
	{ KEYACTION_ITEM_DUPLICATE,				"item_duplicate",			USER,		Qt::Key_C,				0 },

	{ KEYACTION_TOGGLE_DEBUG_INFO,			"toggle_debug_info",		DEVELOPER,	Qt::Key_F3,				SHIFT },
	{ KEYACTION_TOGGLE_AMBIENT_FLOOR,		"toggle_ambient_floor",		DEVELOPER,	Qt::Key_F4,				SHIFT },
	{ KEYACTION_TOGGLE_AMBIENT_WALLS,		"toggle_ambient_walls",		DEVELOPER,	Qt::Key_F5,				SHIFT },
	{ KEYACTION_TOGGLE_VERTICAL_CUE,		"toggle_vertical_cue",		DEVELOPER,	Qt::Key_F6,				SHIFT },
	{ KEYACTION_TOGGLE_FOG,					"toggle_fog",				DEVELOPER,	Qt::Key_F7,				SHIFT },
	{ KEYACTION_TOGGLE_PROFILE_LINES,		"toggle_profile_lines",		DEVELOPER,	Qt::Key_F8,				SHIFT },
	{ KEYACTION_TOGGLE_DROP_SHADOWS,		"toggle_drop_shadows",		DEVELOPER,	Qt::Key_F9,				SHIFT },
	{ KEYACTION_TOGGLE_VISIBLE_SELECTION,	"toggle_visible_selection",	DEVELOPER,	Qt::Key_F12,			SHIFT },
};

QVector< KeyBinding_t > g_KeyBindings;

//-----------------------------------------------------------------------------
// Purpose: Build shortcut strings and populate the active keybindings table
//-----------------------------------------------------------------------------
void KeyBindings_Initialize( void )
{
	for ( int i = 0; i < ARRAYSIZE( s_DefaultKeyBindings ); ++i )
	{
		KeyBinding_t &kb = s_DefaultKeyBindings[i];

		if ( ( kb.modifiers & Qt::ControlModifier ) != 0 )
		{
			kb.shortcutString += "Ctrl+";
		}
		if ( ( kb.modifiers & Qt::AltModifier ) != 0 )
		{
			kb.shortcutString += "Alt+";
		}
		if ( ( kb.modifiers & Qt::ShiftModifier ) != 0 )
		{
			kb.shortcutString += "Shift+";
		}
		if ( ( kb.modifiers & Qt::MetaModifier ) != 0 )
		{
			kb.shortcutString += "Space+";
		}

		if ( kb.key >= Qt::Key_Space && kb.key <= Qt::Key_Underscore )
		{
			kb.shortcutString += (char)kb.key;
		}
		else
		{
			switch ( kb.key )
			{
			case Qt::Key_Escape:		kb.shortcutString += "Escape";		break;
			case Qt::Key_Tab:			kb.shortcutString += "Tab";			break;
			case Qt::Key_Backspace:		kb.shortcutString += "Backspace";	break;
			case Qt::Key_Enter:			kb.shortcutString += "Enter";		break;
			case Qt::Key_Insert:		kb.shortcutString += "Insert";		break;
			case Qt::Key_Delete:		kb.shortcutString += "Delete";		break;
			case Qt::Key_Pause:			kb.shortcutString += "Pause";		break;
			case Qt::Key_Print:			kb.shortcutString += "Print";		break;
			case Qt::Key_Home:			kb.shortcutString += "Home";		break;
			case Qt::Key_End:			kb.shortcutString += "End";			break;
			case Qt::Key_Left:			kb.shortcutString += "Left";		break;
			case Qt::Key_Up:			kb.shortcutString += "Up";			break;
			case Qt::Key_Right:			kb.shortcutString += "Right";		break;
			case Qt::Key_Down:			kb.shortcutString += "Down";		break;
			case Qt::Key_PageUp:		kb.shortcutString += "PageUp";		break;
			case Qt::Key_PageDown:		kb.shortcutString += "PageDown";	break;
			case Qt::Key_Shift:			kb.shortcutString += "Shift";		break;
			case Qt::Key_Control:		kb.shortcutString += "Control";		break;
			case Qt::Key_Alt:			kb.shortcutString += "Alt";			break;
			case Qt::Key_F1:			kb.shortcutString += "F1";			break;
			case Qt::Key_F2:			kb.shortcutString += "F2";			break;
			case Qt::Key_F3:			kb.shortcutString += "F3";			break;
			case Qt::Key_F4:			kb.shortcutString += "F4";			break;
			case Qt::Key_F5:			kb.shortcutString += "F5";			break;
			case Qt::Key_F6:			kb.shortcutString += "F6";			break;
			case Qt::Key_F7:			kb.shortcutString += "F7";			break;
			case Qt::Key_F8:			kb.shortcutString += "F8";			break;
			case Qt::Key_F9:			kb.shortcutString += "F9";			break;
			case Qt::Key_F10:			kb.shortcutString += "F10";			break;
			case Qt::Key_F11:			kb.shortcutString += "F11";			break;
			case Qt::Key_F12:			kb.shortcutString += "F12";			break;
			case Qt::Key_Menu:			kb.shortcutString += "Menu";		break;
			default:					kb.shortcutString += "key";			break;
			}
		}

		g_KeyBindings.push_back( kb );
	}

	// Verify every key action has at least one registered binding
	for ( int i = KEYACTION_NONE + 1; i < KEYACTION_MAX; ++i )
	{
		QString strShortcut = KeyBinding_GetShortcutStringForKeyAction( (KeyAction_t)i );
		Assert( !( strShortcut == "key" ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Look up the key action bound to a key + modifier combination
//-----------------------------------------------------------------------------
KeyAction_t KeyBindings_GetKeyActionForKey( Qt::Key key, Qt::KeyboardModifiers modifiers )
{
	KeyAction_t result = KEYACTION_NONE;

	for ( int i = 0; i < g_KeyBindings.size(); ++i )
	{
		if ( g_KeyBindings[i].key == key )
		{
			if ( g_KeyBindings[i].modifiers != 0 )
			{
				if ( g_KeyBindings[i].modifiers == (int)modifiers )
				{
					return g_KeyBindings[i].action;
				}
			}
			else
			{
				result = g_KeyBindings[i].action;
			}
		}
	}

	return result;
}

//-----------------------------------------------------------------------------
// Purpose: Look up a key action by its string name
//-----------------------------------------------------------------------------
KeyAction_t KeyBindings_GetKeyActionForName( const char *pActionName )
{
	for ( int i = 0; i < g_KeyBindings.size(); ++i )
	{
		if ( V_stricmp( pActionName, g_KeyBindings[i].name ) == 0 )
		{
			return g_KeyBindings[i].action;
		}
	}

	return KEYACTION_NONE;
}

//-----------------------------------------------------------------------------
// Purpose: Return the display shortcut string for a key action
//-----------------------------------------------------------------------------
QString KeyBinding_GetShortcutStringForKeyAction( KeyAction_t action )
{
	for ( int i = 0; i < g_KeyBindings.size(); ++i )
	{
		if ( g_KeyBindings[i].action == action )
		{
			return g_KeyBindings[i].shortcutString;
		}
	}

	return QString( "key" );
}
