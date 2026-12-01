//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Gel (paint) splat editor item
//
//==========================================================================//

#ifndef ITEMPAINTSPLAT_H
#define ITEMPAINTSPLAT_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemPaintDropper;

class CItemPaintSplat : public CEditorItemBase
{
	friend class CItemPaintDropper;

public:
	CItemPaintSplat( void );
	~CItemPaintSplat( void );

	virtual void Copy( const CEditorItemBase *pOther );
	virtual void CreateSubItems( void );
	virtual bool IsFullyFormed( void ) const;
	virtual void OnMoveStart( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void SetGroupValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal );
	virtual void OnMoveEnd( void );
	virtual void AddOutput( CEditorItemConnection *pOutput );
	virtual void OnDeleted( void );
	virtual void OnUnDeleted( void );
	virtual void OnWorldChanged( void );
	virtual CEditorItemBase *GetPartner( void );
	virtual void RenderOpaque( void );
	virtual void OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue );
	virtual void OnPreExport( void );
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );
	virtual void Validate( void );
	virtual bool ShouldHighlightValidPlacementSurface( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal );
	virtual void RecomputeCollisionVoxels( void );

protected:
	virtual void CopyItemData( const CEditorItemBase *pOther );

private:
	bool IsSurfaceInValidWallPaintDropperRange( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal );
	void MoveDropper( void );
	void GetPredictedDropperPosition( IntVector3D &ivVoxelPos, IntVector3D &ivUp );

	CItemPaintDropper *m_pDropper;
	IntVector3D m_ivPreviousDropperPos;
	IntVector3D m_ivPreviousDropperUp;
};

#endif // ITEMPAINTSPLAT_H
