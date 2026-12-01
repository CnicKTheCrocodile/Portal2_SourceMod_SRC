//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Glass / grating barrier extent handle editor item
//
//==========================================================================//

#ifndef ITEMBARRIEREXTENT_H
#define ITEMBARRIEREXTENT_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemBarrierExtent : public CEditorItemBase
{
public:
	CItemBarrierExtent( void );
	~CItemBarrierExtent( void );

	virtual void AddInput( CEditorItemConnection *pInput, bool bDuringLoad = false );
	virtual bool IsFullyFormed( void ) const;
	virtual void SetValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal );
	virtual void OnUpdate( void );
	virtual void RenderOpaque( void );
	virtual void RenderPickingHelpers( void );
	virtual void RenderTranslucent( void );
	virtual void RenderGhost( void );
	virtual void OnMoveStart( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void OnMoveEnd( void );

private:
	void RenderModel( void );

	CEditorItemBase *m_pAnchor;
};

#endif // ITEMBARRIEREXTENT_H
