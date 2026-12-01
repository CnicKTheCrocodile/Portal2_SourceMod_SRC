//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Pedestal button editor item
//
//==========================================================================//

#ifndef ITEMPEDESTALBUTTON_H
#define ITEMPEDESTALBUTTON_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemPedestalButton : public CEditorItemBase
{
public:
	CItemPedestalButton( void );
	~CItemPedestalButton( void );

	virtual void OnPreExport( void );
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );

private:
	void ExportPedestal( ExportLimitData_t &limit, QString *pStrExport );

	int m_nOverlayFace;
};

#endif // ITEMPEDESTALBUTTON_H
