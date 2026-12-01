//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Gel (paint) dropper editor item
//
//==========================================================================//

#ifndef ITEMPAINTDROPPER_H
#define ITEMPAINTDROPPER_H

#ifdef _WIN32
#pragma once
#endif

#include "itembasedropper.h"

class CItemPaintSplat;

class CItemPaintDropper : public CItemBaseDropper
{
	friend class CItemPaintSplat;

public:
	CItemPaintDropper( void );
	~CItemPaintDropper( void );

	virtual void Copy( const CEditorItemBase *pOther );
	virtual void AddInput( CEditorItemConnection *pInput, bool bDuringLoad = false );
	virtual void CreateSubItems( void );
	virtual bool IsFullyFormed( void ) const;
	virtual void RemoveInput( CEditorItemConnection *pInput );
	virtual void OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue );
	virtual void OnMoveStart( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void OnWorldChanged( void );
	virtual void SetGroupValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal );
	virtual void OnMoveEnd( void );
	virtual CEditorItemBase *GetPartner( void );
	virtual void RenderOpaque( void );
	virtual void RenderTranslucent( void );
	virtual void RenderIcons( void );
	virtual void OnPreExport( void );
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );
	virtual void OnPostExport( void );
	virtual void Validate( void );
	virtual bool ShouldHighlightValidPlacementSurface( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal );
	virtual void LoadExtraData( CKeyValues *pItemKey );

	void RecomputeBlobSpeed( void );

protected:
	virtual void CopyItemData( const CEditorItemBase *pOther );

private:
	float GetMaxBlobSpeed( void );
	float GetBombSpeed( void );
	bool IsValidSurfaceForWallPaintDropper( const IntVector3D &ivVoxelPos, const IntVector3D &ivNormal );
	void MoveSplat( void );
	void GetPredictedPaintSplat( IntVector3D &ivVoxelPos, IntVector3D &ivUp, bool bWallDropper );
	void CreateCatapultTrigger( const QString &strTriggerName, const QString &strLaunchTarget, ExportLimitData_t &limit, QString *pStrExport );

	CItemPaintSplat *m_pPaintSplat;
	CEditorItemBase *m_pPlacementHelper;
	bool m_bShouldRecomputeSpeed;
	float m_flMaxBlobSpeed;
	float m_flTotalTime;
	IntVector3D m_ivPreviousSplatPos;
	IntVector3D m_ivPreviousSplatUp;
};

#endif // ITEMPAINTDROPPER_H
