//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Viewport operation state enumeration
//
//==========================================================================//

#ifndef VIEWPORTSTATE_H
#define VIEWPORTSTATE_H

#ifdef _WIN32
#pragma once
#endif

enum ViewportOperationState_t
{
	OPRT_READY = 0,
	VWPT_CREATECONNECTIONPICKSOURCE = 1,
	VWPT_CREATECONNECTIONPICKTARGET = 2,
	VWPT_ROTATING = 3,
	VWPT_EXTRUDING = 4,
	VWPT_RESIZING_SELECTION = 5,
	VWPT_DRAG_CREATING = 6,
	VWPT_PRESS_BACKGROUND = 7,
	VWPT_PRESS_SURFACE = 8,
	VWPT_PRESS_PIECE = 9,
	VWPT_PRESS_PIECE_LOCK = 10,
	VWPT_PRESS_CONNECTOR = 11,
	VWPT_PRESS_CONNECTION = 12,
	VWPT_PRESS_ORBIT = 13,
	VWPT_PRESS_PAN = 14,
	VWPT_PRESS_ZOOM = 15,
	VWPT_PRESS_RMB = 16,
	VWPT_PRESS_SELECTIONVOLUME = 17,
	VWPT_PLACEITEM_CLICKLOCKED = 18,
	VWPT_ORBIT_CLICKLOCKED = 19,
	VWPT_PAN_CLICKLOCKED = 20,
};

enum ViewportBorderControls_t
{
	BORD_NONE = 0,
	BORD_ORBIT = 1,
	BORD_PAN = 2,
	BORD_ZOOM = 3,
	BORD_TOOLBAR = 4,
	BORD_ITEM_PALETTE = 5,
	BORD_MENU = 6,
};

enum ViewportViewState_t
{
	VIEW_READY = 0,
	VIEW_ORBIT = 1,
	VIEW_ORBIT_BACKGROUND = 2,
	VIEW_PAN = 3,
	VIEW_ZOOM = 4,
	VIEW_PANZOOM = 5,
	VIEW_TOOLBAR = 6,
	VIEW_MENU = 7,
	VIEW_ITEM_PALETTE = 8,
};

extern ViewportOperationState_t g_nOpState;
extern ViewportOperationState_t g_nOpState_BeforeView;

#endif // VIEWPORTSTATE_H
