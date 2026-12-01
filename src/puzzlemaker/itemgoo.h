//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Deadly goo editor item
//
//==========================================================================//

#ifndef ITEMGOO_H
#define ITEMGOO_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemGoo : public CEditorItemBase
{
public:
	CItemGoo( void );
	~CItemGoo( void );

	virtual void OnCreated( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void OnDeleted( void );
	virtual void OnUnDeleted( void );
	virtual void Validate( void );
	virtual void OnWorldChanged( void );
	virtual void RenderOpaque( void );
	virtual void RenderTranslucent( void );

private:
	void Flood( bool bIncludingThis );
};

#endif // ITEMGOO_H
