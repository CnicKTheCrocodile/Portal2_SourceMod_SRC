//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Stairs editor item
//
//==========================================================================//

#ifndef ITEMSTAIRS_H
#define ITEMSTAIRS_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemStairs : public CEditorItemBase
{
public:
	CItemStairs( void );
	~CItemStairs( void );

	virtual void AddInput( CEditorItemConnection *pInput, bool bDuringLoad = false );
	virtual void RemoveInput( CEditorItemConnection *pInput );
	virtual void RenderOpaque( void );
	virtual void RecomputeCollisionVoxels( void );
};

#endif // ITEMSTAIRS_H
