//========= Portal 2 VR ============//
//
// Purpose: Win32 calls used by the VR system, kept in their own file so the
//          rest of the VR code doesn't include windows.h (its macros clash
//          with Source headers, e.g. GetObject or PostMessage).
//
//=============================================================================//

#ifndef VR_WIN32_H
#define VR_WIN32_H
#ifdef _WIN32
#pragma once
#endif

enum VRKey_t
{
	VR_KEY_RETURN,
	VR_KEY_ESCAPE,
	VR_KEY_UP,
	VR_KEY_DOWN,
	VR_KEY_LEFT,
	VR_KEY_RIGHT,
};

// Background thread calling pfnTick about every nIntervalMs until VR_StopThread
typedef void ( *VRThreadTick_t )();
void VR_StartThread( VRThreadTick_t pfnTick, int nIntervalMs );
void VR_StopThread();

// Lock shared by the game thread and the background thread (SteamVR compositor calls)
void VR_LockCompositor();
void VR_UnlockCompositor();

// Simulated keyboard / mouse input for the menus
void VR_SendKey( VRKey_t key );
void VR_SendMouseButton( bool bDown );
void VR_SendMouseWheel( float flDelta );

#endif // VR_WIN32_H
