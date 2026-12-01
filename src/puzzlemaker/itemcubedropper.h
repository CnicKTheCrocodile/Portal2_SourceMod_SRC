//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Cube dropper editor item
//
//==========================================================================//

#ifndef ITEMCUBEDROPPER_H
#define ITEMCUBEDROPPER_H

#ifdef _WIN32
#pragma once
#endif

#include "itembasedropper.h"

class CItemCube;

class CItemCubeDropper : public CItemBaseDropper
{
	friend class CItemCube;

public:
	CItemCubeDropper( void );
	~CItemCubeDropper( void );

	virtual void AddInput( CEditorItemConnection *pInput, bool bDuringLoad = false );
	virtual void Copy( const CEditorItemBase *pItem );
	virtual void CreateSubItems( void );
	virtual void OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue );
	virtual bool IsFullyFormed( void ) const;
	virtual void SetValidPos( const IntVector3D &ivPos, const IntVector3D &ivNormal );
	virtual void OnMoveStart( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void OnMoveEnd( void );
	virtual void RenderOpaque( void );
	virtual void RenderIcons( void );
	virtual CEditorItemBase *GetPartner( void );
	virtual void LoadExtraData( CKeyValues *pItemKey );
	virtual void OnPreExport( void );
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );
	virtual void OnPostExport( void );
	virtual void Validate( void );
	virtual void AnimationEvent( AnimationAction_t action );

protected:
	virtual void CopyItemData( const CEditorItemBase *pOther );
	virtual void CheckValidStartingState( void );

private:
	CItemCube *m_pCube;
	bool m_bVisible;
};

#endif // ITEMCUBEDROPPER_H
