//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Piston platform editor item
//
//==========================================================================//

#ifndef ITEMPISTONPLATFORM_H
#define ITEMPISTONPLATFORM_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemPistonPlatformExtent;

extern const float g_flPlatformHandleOffset;

class CItemPistonPlatform : public CEditorItemBase
{
public:
	CItemPistonPlatform( void );
	~CItemPistonPlatform( void );

	virtual void CopyItemData( const CEditorItemBase *pOther );
	virtual void CreateSubItems( void );
	virtual bool IsFullyFormed( void ) const;
	virtual void OnDeleted( void );
	virtual void AddOutput( CEditorItemConnection *pOutput );
	virtual void OnMoveStart( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void OnMoveEnd( void );
	virtual void Validate( void );
	bool IsEndBelowStart( void ) const;
	bool AnyPartOfPlatformSelected( void ) const;
	virtual void RenderOpaque( void );
	virtual void RenderGhost( void );
	virtual void RenderTranslucent( void );
	virtual void RenderPickingHelpers( void );
	virtual bool ItemSurfaceBetweenVoxels( const IntVector3D &ivPos1, const IntVector3D &ivPos2, float &flOffset, int fCollisionFlags ) const;
	virtual void OnPreExport( void );

protected:
	virtual bool ShouldHighlight( void ) const;
	virtual void RecomputeCollisionVoxels( void );

private:
	void RenderHandles( void );
	void UpdateExtentDistances( int &nStartOffset, int &nEndOffset, const IntVector3D &ivVoxelPos, const IntVector3D &ivUp ) const;
	void UpdateExtentPosition( int nStartDist, int nEndDist, bool bUseActions );
	void GetMinAndMaxHeight( int &nMin, int &nMax );

	bool m_bIsMoving;
	int m_nStartOffset;
	int m_nEndOffset;
	CItemPistonPlatformExtent *m_pStartHandle;
	CItemPistonPlatformExtent *m_pEndHandle;
};

#endif // ITEMPISTONPLATFORM_H
