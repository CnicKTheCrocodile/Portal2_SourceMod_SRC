//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Aerial Faith Plate (catapult) editor item
//
//==========================================================================//

#ifndef ITEMCATAPULT_H
#define ITEMCATAPULT_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemCatapultTarget;

class CItemCatapult : public CEditorItemBase
{
	friend class CItemCatapultTarget;

public:
	CItemCatapult( void );
	~CItemCatapult( void );

	virtual bool IsFullyFormed( void ) const;
	virtual void OnMoveStart( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void OnMoveEnd( void );
	virtual void OnWorldChanged( void );
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );
	virtual void OnUpdate( void );
	virtual void OnDeleted( void );
	virtual void OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue );
	virtual void Validate( void );
	virtual CEditorItemBase *GetPartner( void );
	virtual void RenderTranslucent( void );
	virtual void RenderGhost( void );
	virtual void SaveExtraData( CKeyValues *pItemKey ) const;
	virtual void LoadExtraData( CKeyValues *pItemKey );
	virtual void AddOutput( CEditorItemConnection *pOutput );

	float GetCatapultHeight( void ) const { return m_flCatapultHeight; }
	void AdjustCatapultWithHeight( float *pflHeight = NULL );
	QVector3D GetCatapultHandlePosition( void );
	float ComputeCatapultApexHeightFromHandle( const QVector3D &vHandlePos );

protected:
	virtual void CopyItemData( const CEditorItemBase *pOther );

private:
	void CreateCatapultTarget( void );
	void MoveTarget( void );
	void RenderArc( void );
	float GetCatapultSpeed( float flHeight, bool bPlayer );
	void CreateCatapultTriggerTarget( const QString &strTriggerName, const QString &strLaunchTarget, ExportLimitData_t &limit, QString *pStrExport );
	void CreateCatapultTriggerHelper( const QString &strTriggerName, const QString &strLaunchTarget, ExportLimitData_t &limit, QString *pStrExport );

	CItemCatapultTarget *m_pTarget;
	float m_flCatapultHeight;
	float m_flPreviousCatapultHeight;
};

#endif // ITEMCATAPULT_H
