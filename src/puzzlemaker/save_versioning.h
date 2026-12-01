//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Puzzle save-file format version migration helpers
//
//==========================================================================//

#ifndef SAVE_VERSIONING_H
#define SAVE_VERSIONING_H

#ifdef _WIN32
#pragma once
#endif

#include "keyvalues_qt.h"

static QString VOXEL_PREFIX( "f" );

void UpdateVersionFrom9to10( CKeyValues *pKV );
void UpdateVersionFrom10to11( CKeyValues *pKV );
void UpdateVersionFrom11to12( CKeyValues *pKV );
void UpdateVersionFrom12to13( CKeyValues *pKV );
void UpdateVersionFrom13to14( CKeyValues *pKV );
void UpdateSaveFileVersionInternal( CKeyValues *pKV, const QString &strFileName );

#endif // SAVE_VERSIONING_H
