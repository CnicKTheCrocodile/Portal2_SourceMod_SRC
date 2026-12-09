//========= Portal 2 VR ============//
//
// Purpose: Win32 calls used by the VR system.
//
//=============================================================================//

#include <windows.h>
#include "vr/vr_win32.h"

static HANDLE s_hThread = NULL;
static volatile LONG s_bStopThread = 0;
static VRThreadTick_t s_pfnThreadTick = NULL;
static int s_nThreadInterval = 10;

static CRITICAL_SECTION s_CompositorLock;
static bool s_bCompositorLockCreated = false;

static void VR_EnsureLock()
{
	if ( !s_bCompositorLockCreated )
	{
		InitializeCriticalSection( &s_CompositorLock );
		s_bCompositorLockCreated = true;
	}
}

static DWORD WINAPI VR_ThreadProc( LPVOID )
{
	while ( !s_bStopThread )
	{
		Sleep( s_nThreadInterval );
		if ( s_pfnThreadTick && !s_bStopThread )
			s_pfnThreadTick();
	}
	return 0;
}

void VR_StartThread( VRThreadTick_t pfnTick, int nIntervalMs )
{
	VR_EnsureLock();
	VR_StopThread();

	s_pfnThreadTick = pfnTick;
	s_nThreadInterval = nIntervalMs > 0 ? nIntervalMs : 10;
	s_bStopThread = 0;
	s_hThread = CreateThread( NULL, 0, VR_ThreadProc, NULL, 0, NULL );
}

void VR_StopThread()
{
	if ( !s_hThread )
		return;

	InterlockedExchange( &s_bStopThread, 1 );
	WaitForSingleObject( s_hThread, 2000 );
	CloseHandle( s_hThread );
	s_hThread = NULL;
	s_pfnThreadTick = NULL;
}

void VR_LockCompositor()
{
	VR_EnsureLock();
	EnterCriticalSection( &s_CompositorLock );
}

void VR_UnlockCompositor()
{
	LeaveCriticalSection( &s_CompositorLock );
}

void VR_SendKey( VRKey_t key )
{
	static const WORD s_VirtualKeys[] = { VK_RETURN, VK_ESCAPE, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT };

	INPUT input = {};
	input.type = INPUT_KEYBOARD;
	input.ki.wVk = s_VirtualKeys[key];
	SendInput( 1, &input, sizeof( INPUT ) );

	input.ki.dwFlags = KEYEVENTF_KEYUP;
	SendInput( 1, &input, sizeof( INPUT ) );
}

void VR_SendMouseButton( bool bDown )
{
	INPUT input = {};
	input.type = INPUT_MOUSE;
	input.mi.dwFlags = bDown ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
	SendInput( 1, &input, sizeof( INPUT ) );
}

void VR_SendMouseWheel( float flDelta )
{
	INPUT input = {};
	input.type = INPUT_MOUSE;
	input.mi.dwFlags = MOUSEEVENTF_WHEEL;
	input.mi.mouseData = (DWORD)(int)( flDelta * WHEEL_DELTA );
	SendInput( 1, &input, sizeof( INPUT ) );
}
