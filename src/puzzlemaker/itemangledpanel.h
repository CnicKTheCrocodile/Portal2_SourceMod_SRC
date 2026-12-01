//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Angled panel editor item
//
//==========================================================================//

#ifndef ITEMANGLEDPANEL_H
#define ITEMANGLEDPANEL_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemAngledPanel : public CEditorItemBase
{
public:
	CItemAngledPanel( void );
	~CItemAngledPanel( void );

	virtual void OnCreated( void );
	virtual void OnPortalabilityChanged( void );
	virtual void OnMoved( const IntVector3D &ivOldVoxelPos, const QVector3D &vOldLocalPos, const IntVector3D &ivOldAngles, const IntVector3D &ivNewVoxelPos, const QVector3D &vNewLocalPos, const IntVector3D &ivNewAngles );
	virtual bool CanSurfaceChangePortalability( void ) const;
	virtual void AddInput( CEditorItemConnection *pInput, bool bDuringLoad = false );
	virtual void Validate( void );
	virtual void OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue );
	virtual void RemoveInput( CEditorItemConnection *pInput );
	virtual void RenderOpaque( void );
	virtual void RenderPickingHelpers( void );
	virtual bool ItemSurfaceBetweenVoxels( const IntVector3D &ivPos1, const IntVector3D &ivPos2, float &flOffset, int fCollisionFlags ) const;
	virtual void RecomputeCollisionVoxels( void );
	virtual void Export( ExportLimitData_t &exportLimit, QString *pOutput );

private:
	bool ValidSurface( void ) const;
	void CreateAngledPanelBrush( ExportLimitData_t &exportLimit, QString *pOutput );
	bool IsPanelOnPortableSurface( void );
	void SetPortalable( bool bPortalable );
	int GetModelIndex( void );
	void SetAnimationName( void );
};

#endif // ITEMANGLEDPANEL_H
