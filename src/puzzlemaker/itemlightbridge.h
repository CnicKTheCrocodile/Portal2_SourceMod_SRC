//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Hard Light Bridge editor item
//
//==========================================================================//

#ifndef ITEMLIGHTBRIDGE_H
#define ITEMLIGHTBRIDGE_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemLightBridge : public CEditorItemBase
{
public:
	CItemLightBridge( void );
	~CItemLightBridge( void );

	virtual void OnDeleted( void );
	virtual void OnUnDeleted( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngle );
	virtual void RenderTranslucent( void );
	virtual void RenderPickingHelpers( void );
	virtual void AddInput( CEditorItemConnection *pInput, bool bDuringLoad = false );
	virtual void RemoveInput( CEditorItemConnection *pInput );
	virtual void OnUpdate( void );
	virtual void OnWorldChanged( void );
	virtual void Validate( void );
	virtual bool ItemSurfaceBetweenVoxels( const IntVector3D &ivPos1, const IntVector3D &ivPos2, float &flOffset, int fCollisionFlags ) const;

protected:
	void RenderBridgeSurface( void ) const;
	float GetSurfaceOffset( void ) const;
	virtual void RecomputeCollisionVoxels( void );

	IntVector3D m_ivAcrossPos;
};

#endif // ITEMLIGHTBRIDGE_H
