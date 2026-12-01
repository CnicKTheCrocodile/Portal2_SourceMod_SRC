//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Piston platform extent handle editor item
//
//==========================================================================//

#ifndef ITEMPISTONPLATFORMEXTENT_H
#define ITEMPISTONPLATFORMEXTENT_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemPistonPlatform;

class CItemPistonPlatformExtent : public CEditorItemBase
{
public:
	CItemPistonPlatformExtent( void );
	~CItemPistonPlatformExtent( void );

	virtual void AddInput( CEditorItemConnection *pInput, bool bDuringLoad = false );
	virtual bool IsFullyFormed( void ) const;
	virtual void OnMoveStart( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void OnMoveEnd( void );
	virtual void SetValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal );
	virtual void OnWorldChanged( void );
	virtual void Validate( void );
	virtual void RenderOpaque( void );
	virtual void RenderTranslucent( void );
	virtual void RenderGhost( void );
	virtual void RenderPickingHelpers( void );
	virtual void SaveExtraData( CKeyValues *pItemKey ) const;
	virtual void LoadExtraData( CKeyValues *pItemKey );

	void SetEnd( bool bEnd ) { m_bEnd = bEnd; }
	bool IsEnd( void ) { return m_bEnd; }

private:
	void RenderModel( void );
	bool InvalidVoxel( const IntVector3D ivPos ) const;

	CItemPistonPlatform *m_pPlatform;
	bool m_bEnd;
};

#endif // ITEMPISTONPLATFORMEXTENT_H
