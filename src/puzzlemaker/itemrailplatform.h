//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Track (rail) platform editor item
//
//==========================================================================//

#ifndef ITEMRAILPLATFORM_H
#define ITEMRAILPLATFORM_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemRailPlatformExtent;

class CItemRailPlatform : public CEditorItemBase
{
public:
	CItemRailPlatform( void );
	~CItemRailPlatform( void );

	virtual void CopyItemData( const CEditorItemBase *pOther );
	virtual void CreateSubItems( void );
	virtual bool IsFullyFormed( void ) const;
	virtual void OnDeleted( void );
	virtual void AddOutput( CEditorItemConnection *pOutput );
	virtual void OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue );
	virtual void OnMoveStart( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void OnMoveEnd( void );
	virtual void Validate( void );
	bool AnyPartOfPlatformSelected( void ) const;
	IntVector3D GetExtendedAxis( void ) const;
	virtual void RenderOpaque( void );
	virtual void RenderPickingHelpers( void );
	virtual bool ItemSurfaceBetweenVoxels( const IntVector3D &ivPos1, const IntVector3D &ivPos2, float &flOffset, int fCollisionFlags ) const;
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );
	virtual void OnPreExport( void );

protected:
	virtual void SetConfig( int nConfig );
	virtual bool ShouldHighlight( void ) const;
	virtual void RecomputeCollisionVoxels( void );
	virtual void RecomputeConnectionPoints( void );

private:
	bool HasExtents( void ) const;
	void UpdateExtentDistances( int *nOffsets, const IntVector3D &ivVoxelPos ) const;
	void UpdateExtentPosition( int *nOffsets, bool bCreateActions );
	void GetMinsMaxs( IntVector3D &ivMins, IntVector3D &ivMaxs ) const;
	void ExportRail( int nInstanceID, const QString &strTargetName, const IntVector3D &ivPos, const IntVector3D &ivAngles, ExportLimitData_t &limit, QString *pStrExport, bool bShouldExportProperties ) const;
	void AddTransformedConnectionPoints( QVector< CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t > &points, const IntVector3D &iv1, const QVector3D &v1, const QVector3D &v2, const IntVector3D &iv2 );

	CItemRailPlatformExtent *m_pHandles[4];
	int m_nOffsets[4];
	bool m_bIsMoving;
};

#endif // ITEMRAILPLATFORM_H
