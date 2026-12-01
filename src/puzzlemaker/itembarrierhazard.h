//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Fizzler / laser field barrier hazard editor item
//
//==========================================================================//

#ifndef ITEMBARRIERHAZARD_H
#define ITEMBARRIERHAZARD_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemBarrierHazardExtent;

class CItemBarrierHazard : public CEditorItemBase
{
public:
	CItemBarrierHazard( void );
	~CItemBarrierHazard( void );

	virtual void CopyItemData( const CEditorItemBase *pOther );
	virtual void OnCreated( void );
	virtual void CreateSubItems( void );
	virtual bool IsFullyFormed( void ) const;
	virtual void OnDeleted( void );
	virtual void RemoveInput( CEditorItemConnection *pInput );
	virtual void AddOutput( CEditorItemConnection *pOutput );
	virtual void SetValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal );
	virtual void OnMoveStart( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void OnMoveEnd( void );
	virtual void Validate( void );
	virtual void OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue );
	virtual void LoadExtraData( CKeyValues *pItemKey );
	virtual void RenderTranslucent( void );
	virtual void RenderGhost( void );
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );
	void GetExtentsInLine( const IntVector3D &ivStartPos, IntVector3D &ivPos1, IntVector3D &ivPos2 );
	void UpdateExtentDistances( int &nUpDist, int &nDownDist, const IntVector3D &ivVoxelPos ) const;
	bool ShouldRenderHandles( void );
	bool IsPosOnExtents( const IntVector3D &ivPos, IntVector3D &ivOut );

protected:
	virtual void SetConfig( int nConfig );
	virtual bool ShouldHighlight( void ) const;
	virtual void RecomputeCollisionVoxels( void );

private:
	int m_nUpDist;
	int m_nDownDist;
	bool m_bIsMoving;

	struct ExtentsInLine_t
	{
		IntVector3D m_ivBottom;
		IntVector3D m_ivTop;
	};

	void GetAllExtents( QVector< ExtentsInLine_t > &extentsvec );
	void UpdateExtentPositions( int nUpDist, int nDownDist, bool bUseActions );
	void RenderPlanes( bool bGhost );
	void RenderHandleLines( bool bGhost );
	bool AnyPartOfBarrierHazardSelected( void ) const;

	BarrierHazardType_t m_eHazardType;

	void SetHazardType( const QString &strType );

	CItemBarrierHazardExtent *m_pUpExtent;
	CItemBarrierHazardExtent *m_pDownExtent;

	IntVector3D GetAbsRight( void );
	void CreateHazardEntities( const QString &strName, const IntVector3D &iv1, const IntVector3D &iv2, const IntVector3D &iv3, const IntVector3D &iv4, const IntVector3D &iv5, ExportLimitData_t &limit, QString *pStrExport );
	void CreateFizzlerEntities( const QString &strName, const IntVector3D &iv1, const IntVector3D &iv2, const IntVector3D &iv3, const IntVector3D &iv4, const IntVector3D &iv5, ExportLimitData_t &limit, QString *pStrExport );
	void CreateLaserFieldEntities( const QString &strName, const IntVector3D &iv1, const IntVector3D &iv2, const IntVector3D &iv3, const IntVector3D &iv4, const IntVector3D &iv5, ExportLimitData_t &limit, QString *pStrExport );
	void CreateHazardModel( const QString &strName, const QVector3D &vPos, const IntVector3D &ivAngles, ExportLimitData_t &limit, QString *pStrExport );
};

#endif // ITEMBARRIERHAZARD_H
