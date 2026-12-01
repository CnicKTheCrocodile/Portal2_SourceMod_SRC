//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Light strip editor item
//
//==========================================================================//

#ifndef ITEMLIGHTSTRIP_H
#define ITEMLIGHTSTRIP_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemLightStrip : public CEditorItemBase
{
public:
	CItemLightStrip( void );
	~CItemLightStrip( void );

protected:
	virtual void RecomputeCollisionVoxels( void );
};

#endif // ITEMLIGHTSTRIP_H
