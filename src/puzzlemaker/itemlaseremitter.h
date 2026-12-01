//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Thermal Discouragement Beam (laser emitter) editor item
//
//==========================================================================//

#ifndef ITEMLASEREMITTER_H
#define ITEMLASEREMITTER_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemLaserEmitter : public CEditorItemBase
{
public:
	CItemLaserEmitter( void );
	~CItemLaserEmitter( void );

	virtual void RenderTranslucent( void );
	virtual void AddInput( CEditorItemConnection *pInput, bool bDuringLoad = false );
	virtual void RemoveInput( CEditorItemConnection *pInput );
};

#endif // ITEMLASEREMITTER_H
