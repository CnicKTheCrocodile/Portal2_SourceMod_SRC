//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Track (rail) platform extent handle editor item
//
//==========================================================================//

#ifndef ITEMRAILPLATFORMEXTENT_H
#define ITEMRAILPLATFORMEXTENT_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemRailPlatform;

class CItemRailPlatformExtent : public CEditorItemBase
{
public:
	CItemRailPlatformExtent( void );
	~CItemRailPlatformExtent( void );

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

	void SetEnd( bool bEnd ) { m_bEnd = bEnd; }
	bool IsEnd( void ) { return m_bEnd; }

private:
	void RenderModel( void );
	bool InvalidVoxel( const IntVector3D &ivPos ) const;

	CItemRailPlatform *m_pPlatform;
	bool m_bEnd;
};

#endif // ITEMRAILPLATFORMEXTENT_H
