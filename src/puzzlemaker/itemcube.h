//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Cube editor item
//
//==========================================================================//

#ifndef ITEMCUBE_H
#define ITEMCUBE_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemCubeDropper;

class CItemCube : public CEditorItemBase
{
	friend class CItemCubeDropper;

public:
	CItemCube( void );
	~CItemCube( void );

	virtual void Copy( const CEditorItemBase *pItem );
	virtual void CreateSubItems( void );
	virtual bool IsFullyFormed( void ) const;
	virtual void OnDeleted( void );
	virtual void OnUnDeleted( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void AddOutput( CEditorItemConnection *pOutput );
	virtual void OnUpdate( void );
	virtual void OnWorldChanged( void );
	virtual void Validate( void );
	virtual void OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue );
	virtual HandleType_t GetHandleType( void ) const;
	virtual void SetAnimation( AnimationSequence_t anim );
	virtual void QueueAnimation( AnimationSequence_t anim );
	virtual CEditorItemBase *GetPartner( void );
	virtual void LoadExtraData( CKeyValues *pItemKey );
	virtual void RenderOpaque( void );
	virtual void RenderTranslucent( void );
	virtual void RecomputeCollisionVoxels( void );
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );

private:
	void RenderBox( void );
	void RenderLineFromDropperToBox( void );
	void RenderRedirectionLine( void );
	AnimationSequence_t RemapAnimation( AnimationSequence_t anim ) const;
	void MoveDropper( void );
	CItemCubeDropper *CreateCubeDropper( void );

	CItemCubeDropper *m_pDropper;
	bool m_bDropperEnabled;

	void FindLandingVoxel( void );

	IntVector3D m_ivLandingVoxel;
	float m_flLandingOffset;
	bool m_bLandsEarly;

	CubeType_t GetCubeType( void ) const;

	CEditorItemFactory::OccupiedVoxel m_fallingCollisionTestVoxels[4];
};

#endif // ITEMCUBE_H
