//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Single-player and co-op entrance and exit door editor items
//
//==========================================================================//

#ifndef ITEMEXITDOOR_H
#define ITEMEXITDOOR_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

extern bool g_bIsDevPreview;

class CItemBaseDoor : public CEditorItemBase
{
public:
	virtual void OnCreated( void );
	virtual void LoadExtraData( CKeyValues *pItemKey );
	virtual void SaveExtraData( CKeyValues *pItemKey ) const;
	virtual void OnPropertyChanged( ItemPropertyType_t propertyType, const QString &strOldValue, const QString &strNewValue );
	virtual void CreateSubItems( void );
	virtual void RenderOpaque( void );
	virtual void Validate( void );
	virtual bool IsFullyFormed( void ) const;
	virtual void AddOutput( CEditorItemConnection *pOutput );

	int GetInstanceID( void ) const { return m_nInstanceID; }

protected:
	CItemBaseDoor( void );

	virtual int GetNumDoorInstances( void ) const = 0;
	virtual int GetFrameIndex( void ) const = 0;
	virtual const char *GetOtherDoorName( void ) const = 0;
	bool IsEnabled( void ) const;
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );
	virtual void RecomputeCollisionVoxels( void );
	virtual void RecomputeConnectionPoints( void );
	void TransferConnections( void );
	virtual void VMFInstanceElevators( ExportLimitData_t &limit, QString *pStrExport );

private:
	void GetNewInstanceID( void );

	int m_nInstanceID;
	CItemBaseDoor *m_pOtherDoor;
	bool m_bEnabled;
};

class CItemExitDoorBase : public CItemBaseDoor
{
protected:
	CItemExitDoorBase( void );
	~CItemExitDoorBase( void );

	virtual void RenderOpaque( void );
	virtual void DrawExitSignage( void );
	void FindExitSignagePoints( void );
	bool IsConnectionReady( void );
	virtual void ExportDoorSignage( ExportLimitData_t &limit, QString *pStrExport );
	virtual int GetFrameIndex( void ) const;
	virtual void InvalidateTransforms( void );
	virtual void OnWorldChanged( void );
	virtual void ConnectItemToConnectionPoint( CEditorItemBase *pItem, int nPriority, int nPointIndex );
	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );

private:
	bool m_bStartsOpen;
	bool m_bInvalidateSignagePoints;
	CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t m_stickmanPoint;
	CEditorItemFactory::ItemTransformedOffsetConnectionPoints_t m_arrowPoint;
};

class CItemExitDoor : public CItemExitDoorBase
{
public:
	CItemExitDoor( void ) {}

protected:
	virtual void AddInput( CEditorItemConnection *pInput, bool bDuringLoad = false );
	virtual void RemoveInput( CEditorItemConnection *pInput );
	virtual const char *GetOtherDoorName( void ) const { return "ITEM_COOP_EXIT_DOOR"; }
	virtual int GetNumDoorInstances( void ) const;
};

class CItemEntranceDoor : public CItemBaseDoor
{
public:
	CItemEntranceDoor( void ) {}

	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );

protected:
	virtual const char *GetOtherDoorName( void ) const { return "ITEM_COOP_ENTRY_DOOR"; }

private:
	virtual int GetNumDoorInstances( void ) const;
	virtual int GetFrameIndex( void ) const;
};

class CItemCoopEntranceDoor : public CItemBaseDoor
{
public:
	CItemCoopEntranceDoor( void ) {}

	virtual void Export( ExportLimitData_t &limit, QString *pStrExport );

protected:
	virtual int GetNumDoorInstances( void ) const { return 1; }
	virtual int GetFrameIndex( void ) const { return 1; }
	virtual const char *GetOtherDoorName( void ) const { return "ITEM_ENTRY_DOOR"; }
	virtual void VMFInstanceElevators( ExportLimitData_t &limit, QString *pStrExport );
};

class CItemCoopExitDoor : public CItemExitDoorBase
{
public:
	CItemCoopExitDoor( void ) {}

	virtual void DrawExitSignage( void );
	virtual void ExportDoorSignage( ExportLimitData_t &, QString * ) {}

protected:
	virtual int GetNumDoorInstances( void ) const;
	virtual const char *GetOtherDoorName( void ) const { return "ITEM_EXIT_DOOR"; }
	virtual void AddInput( CEditorItemConnection *pInput, bool bDuringLoad = false );
	virtual void RemoveInput( CEditorItemConnection *pInput );
};

#endif // ITEMEXITDOOR_H
