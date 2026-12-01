//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Flip panel editor item
//
//==========================================================================//

#ifndef ITEMPANELFLIP_H
#define ITEMPANELFLIP_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemPanelFlip : public CEditorItemBase
{
public:
	CItemPanelFlip( void );
	~CItemPanelFlip( void );

	virtual void OnUpdate( void );
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );
	virtual void RecomputeCollisionVoxels( void );

private:
	bool IsPanelOnPortableSurface( void );

	bool m_bShowTarget;
};

#endif // ITEMPANELFLIP_H
