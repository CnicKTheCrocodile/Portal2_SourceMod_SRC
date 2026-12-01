//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Floor button editor item
//
//==========================================================================//

#ifndef ITEMBUTTONFLOOR_H
#define ITEMBUTTONFLOOR_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemButtonFloor : public CEditorItemBase
{
public:
	CItemButtonFloor( void );
	~CItemButtonFloor( void );

	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );

private:
	bool IsButtonOnPortalableSurface( void );
};

#endif // ITEMBUTTONFLOOR_H
