//========= portal2_src lite (VS2022) =========================================
//
// Common header of the responserules_runtime rewrite.
// (The original library only exists as a VS2010 binary, without sources.)
//
//=============================================================================
#ifndef RRBASE_H
#define RRBASE_H
#ifdef _WIN32
#pragma once
#endif

class CBaseEntity; // CriteriaSet::WriteToEntity is implemented in server.dll

#include "tier0/platform.h"
#include "tier0/dbg.h"
#include "tier0/icommandline.h"
#include "tier1/strtools.h"
#include "tier1/utlvector.h"
#include "tier1/utlmap.h"
#include "tier1/utldict.h"
#include "tier1/utllinkedlist.h"
#include "tier1/utlsymbol.h"
#include "tier1/stringpool.h"
#include "tier1/generichash.h"
#include "tier1/convar.h"
#include "tier1/fmtstr.h"
#include "tier2/interval.h"
#include "vstdlib/random.h"
#include "filesystem.h"
#include "mathlib/mathlib.h"
#include "soundflags.h"

#include "responserules/response_types.h"
#include "response_types_internal.h"

// rr_debugresponses >= this value: special cases handled by the server
#define RR_DEBUGRESPONSES_SPECIALCASE 4

// Defined in rr_convars.cpp, in the global namespace (the server declares them "extern")
extern ConVar rr_debugresponses;
extern ConVar rr_debugrule;
extern ConVar rr_dumpresponses;
extern ConVar rr_debugresponseconcept;

#endif // RRBASE_H
