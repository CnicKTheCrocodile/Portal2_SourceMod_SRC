//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Turret editor item
//
//==========================================================================//

#ifndef ITEMTURRET_H
#define ITEMTURRET_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemTurret : public CEditorItemBase
{
public:
	CItemTurret( void );
	~CItemTurret( void );

	virtual void RenderTranslucent( void );
	void SweepLine( int angle, int range, QVector3D &start, QVector3D &end );
};

#endif // ITEMTURRET_H
