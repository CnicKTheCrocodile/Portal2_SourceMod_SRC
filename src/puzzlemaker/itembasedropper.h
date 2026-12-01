//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Base class for cube and paint dropper editor items
//
//==========================================================================//

#ifndef ITEMBASEDROPPER_H
#define ITEMBASEDROPPER_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemBaseDropper : public CEditorItemBase
{
	friend class CItemCube;
	friend class CItemPaintSplat;

public:
	CItemBaseDropper( void );

	virtual void MarkAsDeleted( bool bDeleted );

protected:
	virtual void RecomputeCollisionVoxels( void );
	virtual void RecomputeConnectionPoints( void );

	bool m_bEnabled;
};

#endif // ITEMBASEDROPPER_H
