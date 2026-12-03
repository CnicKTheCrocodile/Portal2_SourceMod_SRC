//========= Copyright © 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
/*

===== h_export.cpp ========================================================

  Entity classes exported by Halflife.

*/

#if defined(_WIN32)

#include "winlite.h"
#include "datamap.h"
#include "tier0/dbg.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

HMODULE win32DLLHandle;

// Required DLL entry point
BOOL WINAPI DllMain( HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved )
{
	// ensure data sizes are stable
	if ( sizeof(inputfunc_t) != sizeof(int) )
	{
		Assert( sizeof(inputfunc_t) == sizeof(int) );
		return FALSE;
	}

	if ( fdwReason == DLL_PROCESS_ATTACH )
    {
		win32DLLHandle = hinstDLL;
    }
	else if ( fdwReason == DLL_PROCESS_DETACH )
    {
		// The process is exiting (lpvReserved != NULL: not a FreeLibrary). The engine has
		// already shut down and saved everything; the CRT exit cleanup of this DLL that runs
		// right after this call can jump into an already unloaded module (client.dll) and the
		// crash leaves a portal2.exe stuck in Windows. End the process now, without it.
		// The engine unloads server.dll with FreeLibrary at the very end of its shutdown
		// (lpvReserved == NULL then): DLLShutdown has run, nothing else uses the game anymore.
		extern bool g_bServerDLLShutdownDone;
		if ( lpvReserved != NULL || g_bServerDLLShutdownDone )
		{
			TerminateProcess( GetCurrentProcess(), 0 );
		}
    }
	return TRUE;
}

#endif

