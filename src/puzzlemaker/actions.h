//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Undo/redo editor action classes
//
//==========================================================================//

#ifndef ACTIONS_H
#define ACTIONS_H

#ifdef _WIN32
#pragma once
#endif

#include "puzzlemaker_internal.h"
#include "carat.h"
#include "editoritembase.h"

class CBatchActions;
class CEditorItemConnection;
class CEditorItemConnectionAntLine;
class CEditorUIPanel;
class CItemCatapult;

enum ActionType_t
{
	ACTION_DEFAULT = 0,
	ACTION_BATCH_DEFAULT = 1,
	ACTION_BATCH_EXTRUSION = 2,
};

//-----------------------------------------------------------------------------
// IEditorAction
//-----------------------------------------------------------------------------
class IEditorAction
{
public:
	IEditorAction( void ) : m_pBatch( NULL ) {}
	virtual ~IEditorAction( void ) {}

	virtual void Do( void ) = 0;
	virtual void Undo( void ) = 0;
	virtual QString GetName( void ) = 0;
	virtual ActionType_t GetType( void ) { return ACTION_DEFAULT; }
	virtual void SetBatch( CBatchActions *pBatch, int nBatchIndex ) { m_pBatch = pBatch; m_nBatchIndex = nBatchIndex; }
	virtual bool SubstantialAction( void ) const = 0;
	virtual void DeleteDeletedData( void ) = 0;
	virtual bool IsSelection( void ) const { return false; }

protected:
	CBatchActions	*m_pBatch;
	int				m_nBatchIndex;
};

//-----------------------------------------------------------------------------
// Concrete editor actions
//-----------------------------------------------------------------------------
class CAddObject : public IEditorAction
{
public:
	CAddObject( bool bAddObject, const QString &strItemType, const IntVector3D &ivPos, const IntVector3D &ivAngles );
	CAddObject( bool bAddObject, CEditorItemBase *pItem );
	virtual ~CAddObject( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CAddObject" ); }
	CEditorItemBase *GetItem( void ) { return m_pItem; }
	virtual bool SubstantialAction( void ) const;
	virtual void DeleteDeletedData( void );

private:
	void AddObject( void );
	void RemoveObject( void );

	QString			m_strItemType;
	IntVector3D		m_ivPos;
	IntVector3D		m_ivAngles;
	CEditorItemBase	*m_pItem;
	bool			m_bAddObject;
};

class CMoveObject : public IEditorAction
{
public:
	CMoveObject( CEditorItemBase *pItem, bool bShouldCallOnMove = true );
	virtual ~CMoveObject( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void );

	void SetStartData( void );
	bool SetEndData( const IntVector3D &ivEndVoxelPos, const QVector3D &vEndLocalPos, const IntVector3D &ivEndAngles );
	bool SetEndData( void );

	virtual bool SubstantialAction( void ) const;
	virtual void DeleteDeletedData( void ) {}

private:
	CEditorItemBase	*m_pItem;
	IntVector3D		m_ivStartingAngles;
	IntVector3D		m_ivEndingAngles;
	IntVector3D		m_ivStartingVoxelPosition;
	QVector3D		m_vStartingLocalPosition;
	IntVector3D		m_ivEndingVoxelPosition;
	QVector3D		m_vEndingLocalPosition;
	bool			m_bStartInit;
	bool			m_bEndInit;
	bool			m_bShouldCallOnMove;
};

class CPlaceConnection : public IEditorAction
{
public:
	CPlaceConnection( CEditorItemConnection *pConnection, bool bSetConnection );
	virtual ~CPlaceConnection( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CPlaceConnection" ); }
	void SetConnection( CEditorItemConnection *pConnection ) { m_pConnection = pConnection; }
	virtual bool SubstantialAction( void ) const { return true; }
	virtual void DeleteDeletedData( void );

private:
	void PlaceConnection( void );
	void RemoveConnection( void );

	CEditorItemBase			*m_pStartItem;
	CEditorItemBase			*m_pEndItem;
	CEditorItemConnection	*m_pConnection;
	bool					m_bSetConnection;
};

class CSetSolid : public IEditorAction
{
public:
	CSetSolid( bool bSetSolid, const IntVector3D &ivPos );
	virtual ~CSetSolid( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CSetSolid" ); }
	virtual bool SubstantialAction( void ) const { return true; }
	virtual void DeleteDeletedData( void ) {}

private:
	bool		m_bSetSolid;
	IntVector3D	m_ivPos;
};

class CSetPortalable : public IEditorAction
{
public:
	CSetPortalable( bool bPortalable, const IntVector3D &ivPos, Orientation_t nSide );
	virtual ~CSetPortalable( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CSetPortalable" ); }
	virtual bool SubstantialAction( void ) const { return m_bChange; }
	virtual void DeleteDeletedData( void ) {}

private:
	bool			m_bPortalable;
	IntVector3D		m_ivPos;
	Orientation_t	m_nSide;
	bool			m_bChange;
};

class CSetChamberSize : public IEditorAction
{
public:
	CSetChamberSize( const IntVector3D &ivOffset );
	virtual ~CSetChamberSize( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CSetChamberSize" ); }
	virtual bool SubstantialAction( void ) const { return true; }
	virtual void DeleteDeletedData( void ) {}

private:
	IntVector3D m_ivOffset;
};

class CMoveCarat : public IEditorAction
{
public:
	CMoveCarat( const CaratData_t &startFrom, const CaratData_t &currentFrom, const CaratData_t &startTo, const CaratData_t &currentTo );
	virtual ~CMoveCarat( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CMoveCarat" ); }
	virtual bool SubstantialAction( void ) const;
	virtual void DeleteDeletedData( void ) {}
	virtual bool IsSelection( void ) const { return true; }

private:
	CaratData_t	m_startFrom;
	CaratData_t	m_currentFrom;
	CaratData_t	m_startTo;
	CaratData_t	m_currentTo;
};

class CSelectItem : public IEditorAction
{
public:
	CSelectItem( CEditorItemBase *pItem, SelectState_t toState );
	virtual ~CSelectItem( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CSelectItem" ); }
	virtual bool SubstantialAction( void ) const;
	virtual void DeleteDeletedData( void ) {}
	virtual bool IsSelection( void ) const { return true; }

private:
	CEditorItemBase	*m_pItem;
	SelectState_t	m_fromSelectState;
	SelectState_t	m_toSelectState;
};

class CMoveCamera : public IEditorAction
{
public:
	CMoveCamera( const QVector3D &vFrom, const QVector3D &vTo );
	virtual ~CMoveCamera( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CMoveWorld" ); }
	virtual bool SubstantialAction( void ) const;
	virtual void DeleteDeletedData( void ) {}

private:
	QVector3D	m_vFrom;
	QVector3D	m_vTo;
};

class CSetItemProperty : public IEditorAction
{
public:
	CSetItemProperty( CEditorItemBase *pItem, ItemPropertyType_t type, QString strValueTo );
	virtual ~CSetItemProperty( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CSetItemProperty" ); }
	virtual bool SubstantialAction( void ) const;
	virtual void DeleteDeletedData( void ) {}

private:
	CEditorItemBase		*m_pItem;
	ItemPropertyType_t	m_type;
	QString				m_strValueFrom;
	QString				m_strValueTo;
};

class CTransmuteItem : public IEditorAction
{
public:
	CTransmuteItem( CEditorItemBase *pItem, QString strTransmuteTo );
	virtual ~CTransmuteItem( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CTransmuteItem" ); }
	virtual bool SubstantialAction( void ) const;
	virtual void DeleteDeletedData( void ) {}

private:
	CEditorItemBase	*m_pItem;
	QString			m_strTransmuteFrom;
	QString			m_strTransmuteTo;
};

class CSetConfig : public IEditorAction
{
public:
	CSetConfig( CEditorItemBase *pItem, int nNewConfig );
	virtual ~CSetConfig( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CSetConfig" ); }
	virtual bool SubstantialAction( void ) const;
	virtual void DeleteDeletedData( void ) {}

private:
	CEditorItemBase	*m_pItem;
	int				m_nOldConfig;
	int				m_nNewConfig;
};

class CMoveAntLine : public IEditorAction
{
public:
	CMoveAntLine( CEditorItemConnectionAntLine *pConnection, const IntVector3D &ivDirection );
	virtual ~CMoveAntLine( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CMoveConnection" ); }
	virtual bool SubstantialAction( void ) const;
	virtual void DeleteDeletedData( void ) {}

private:
	CEditorItemConnectionAntLine	*m_pConnection;
	IntVector3D						m_ivDirection;
};

class CSetConnectionVisibility : public IEditorAction
{
public:
	CSetConnectionVisibility( CEditorItemBase *pItem, ConnectionVisibility_t eVisibilityTo );
	virtual ~CSetConnectionVisibility( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CSetConnectionVisibility" ); }
	virtual bool SubstantialAction( void ) const;
	virtual void DeleteDeletedData( void ) {}

private:
	CEditorItemBase			*m_pItem;
	ConnectionVisibility_t	m_eVisibilityFrom;
	ConnectionVisibility_t	m_eVisibilityTo;
};

class CAdjustCatapultHeight : public IEditorAction
{
public:
	CAdjustCatapultHeight( CItemCatapult *pCatapult, float flPreviousHeight, float flNewHeight );
	virtual ~CAdjustCatapultHeight( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CAdjustCatapultHeight" ); }
	virtual bool SubstantialAction( void ) const;
	virtual void DeleteDeletedData( void ) {}

private:
	CItemCatapult	*m_pCatapult;
	float			m_flPreviousHeight;
	float			m_flNewHeight;
};

class CToggleUIItem : public IEditorAction
{
public:
	CToggleUIItem( void ( *pFunc )( CEditorUIPanel * ) );
	virtual ~CToggleUIItem( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( "CToggleUIItem" ); }
	virtual bool SubstantialAction( void ) const { return true; }
	virtual void DeleteDeletedData( void ) {}

private:
	void ( *m_pFunc )( CEditorUIPanel * );
};

class CBatchActions : public IEditorAction
{
public:
	CBatchActions( ActionType_t batchType = ACTION_BATCH_DEFAULT );
	virtual ~CBatchActions( void );

	virtual void Do( void );
	virtual void Undo( void );
	virtual QString GetName( void ) { return QString( ( m_batchType == ACTION_BATCH_EXTRUSION ) ? "EXTRUSION_BATCH" : "DEFAULT_BATCH" ); }
	virtual ActionType_t GetType( void ) { return m_batchType; }

	void AddAction( IEditorAction *pAction );
	int Count( void ) const { return m_vActionBatch.size(); }
	IEditorAction *GetActionAtIndex( int nIndex );
	void RemoveActionAtIndex( int nIndex );

	virtual bool SubstantialAction( void ) const;
	virtual void DeleteDeletedData( void ) {}
	virtual bool IsSelection( void ) const { return m_bIsSelection; }

private:
	QVector< IEditorAction * >	m_vActionBatch;
	bool						m_bIsSelection;
	ActionType_t				m_batchType;
};

#endif // ACTIONS_H
