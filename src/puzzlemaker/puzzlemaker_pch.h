//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Precompiled header for the Portal 2 Puzzle Maker
//
//==========================================================================//

#ifndef PUZZLEMAKER_PCH_H
#define PUZZLEMAKER_PCH_H

#ifdef _WIN32
#pragma once
#endif

#include <math.h>
#include <float.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <setjmp.h>
#include <typeinfo>

#include "tier0/platform.h"
#include "tier0/basetypes.h"
#include "tier0/commonmacros.h"
#include "tier0/dbg.h"
#include "tier0/fasttimer.h"
#include "tier0/icommandline.h"
#include "tier0/threadtools.h"
#include "tier0/tslist.h"

#include "tier1/tier1.h"
#include "tier1/strtools.h"
#include "tier1/utlmemory.h"
#include "tier1/utlvector.h"
#include "tier1/utlrbtree.h"
#include "tier1/utlmap.h"
#include "tier1/utllinkedlist.h"
#include "tier1/utlqueue.h"
#include "tier1/utlstring.h"
#include "tier1/utlbuffer.h"
#include "tier1/keyvalues.h"
#include "tier1/convar.h"
#include "tier1/fmtstr.h"
#include "tier1/checksum_crc.h"
#include "tier1/interface.h"

#include "tier2/tier2.h"
#include "tier2/meshutils.h"
#include "tier3/tier3.h"

#include "mathlib/mathlib.h"
#include "mathlib/vector.h"
#include "mathlib/vector2d.h"
#include "mathlib/vector4d.h"
#include "mathlib/vmatrix.h"
#include "mathlib/vplane.h"
#include "mathlib/lightdesc.h"
#include "color.h"
#include "bitvec.h"
#include "const.h"
#include "coordsize.h"
#include "worldsize.h"
#include "bspflags.h"
#include "cmodel.h"
#include "gametrace.h"

#include "filesystem.h"
#include "cdll_int.h"
#include "globalvars_base.h"
#include "icvar.h"
#include "iclientrenderable.h"
#include "bone_setup.h"
#include "studio.h"
#include "istudiorender.h"
#include "datacache/imdlcache.h"
#include "engine/ivmodelinfo.h"
#include "engine/ivmodelrender.h"
#include "engine/ishadowmgr.h"
#include "engine/iclientleafsystem.h"
#include "toolframework/itoolentity.h"
#include "texture_group_names.h"

#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imaterialsystemhardwareconfig.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imesh.h"
#include "materialsystem/itexture.h"
#include "materialsystem/materialsystemutil.h"
#include "materialsystem/meshreader.h"

#include "bitmap/imageformat.h"
#include "bitmap/tgawriter.h"
#include "vtf/vtf.h"

#include "vgui/vgui.h"
#include "vgui/isurface.h"
#include "vgui/iinput.h"
#include "vgui/ilocalize.h"
#include "vgui/ischeme.h"
#include "vgui/cursor.h"
#include "vgui/keycode.h"
#include "vgui/mousecode.h"
#include "vguimatsurface/imatsystemsurface.h"

#include "vstdlib/vstdlib.h"
#include "vstdlib/random.h"
#include "vstdlib/iprocessutils.h"

#endif // PUZZLEMAKER_PCH_H
