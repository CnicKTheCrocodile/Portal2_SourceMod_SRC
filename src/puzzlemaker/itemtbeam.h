//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Excursion Funnel (tractor beam) editor item
//
//==========================================================================//

#ifndef ITEMTBEAM_H
#define ITEMTBEAM_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemTBeam : public CEditorItemBase
{
public:
	CItemTBeam( void );
	~CItemTBeam( void );

	virtual void RenderTranslucent( void );
	virtual void AddInput( CEditorItemConnection *pInput, bool bDuringLoad = false );
	virtual void RemoveInput( CEditorItemConnection *pInput );
	virtual void OnPreExport( void );
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );
};

#endif // ITEMTBEAM_H
