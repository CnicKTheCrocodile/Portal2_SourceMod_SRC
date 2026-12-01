//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Aerial Faith Plate (catapult) landing target editor item
//
//==========================================================================//

#ifndef ITEMCATAPULTTARGET_H
#define ITEMCATAPULTTARGET_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CItemCatapult;

class CItemCatapultTarget : public CEditorItemBase
{
public:
	CItemCatapultTarget( void );
	~CItemCatapultTarget( void );

	virtual void AddInput( CEditorItemConnection *pInput, bool bDuringLoad = false );
	virtual bool IsFullyFormed( void ) const;
	virtual void CopyItemData( const CEditorItemBase *pOther );
	virtual void OnDeleted( void );
	virtual void OnMoveStart( void );
	virtual void OnMoved( const IntVector3D &ivStartPos, const QVector3D &vStartLocalPos, const IntVector3D &ivStartAngles, const IntVector3D &ivEndPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	virtual void OnMoveEnd( void );
	virtual void OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue );
	virtual void Validate( void );
	virtual CEditorItemBase *GetPartner( void );
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );

private:
	void CreateCatapult( void );

	CItemCatapult *m_pCatapult;
};

#endif // ITEMCATAPULTTARGET_H
