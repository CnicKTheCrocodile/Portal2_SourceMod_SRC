//========= portal2_src lite (VS2022) =========================================
//
// Compatibility for third-party .libs built with older Visual Studio versions
// (nvtc.lib, ati_compress_mt_vc8.lib...). __iob_func no longer exists since VS2015.
//
//=============================================================================
#if defined( _MSC_VER ) && ( _MSC_VER >= 1900 )

#include <stdio.h>

extern "C"
{
	FILE * __cdecl __iob_func( void )
	{
		static FILE s_iob[3];
		s_iob[0] = *stdin;
		s_iob[1] = *stdout;
		s_iob[2] = *stderr;
		return s_iob;
	}
}

#endif
