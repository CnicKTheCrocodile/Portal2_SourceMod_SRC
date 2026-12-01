//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Barrier hazard extent handle editor item
//
//==========================================================================//

#ifndef ITEMBARRIERHAZARDEXTENT_H
#define ITEMBARRIERHAZARDEXTENT_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemBarrierHazard;

class CItemBarrierHazardExtent : public CEditorItemBase
{
	friend class CItemBarrierHazard;

public:
	CItemBarrierHazardExtent( void );
	~CItemBarrierHazardExtent( void );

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
	virtual void OnWorldChanged( void );

	QVector3D GetRenderPos( void ) { return m_vRenderPos; }

private:
	void UpdateRenderPos( void );
	void RenderModel( void );

	CItemBarrierHazard *m_pHazard;
	QVector3D m_vRenderPos;
};

#endif // ITEMBARRIERHAZARDEXTENT_H
