//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Undo/redo action manager and batching stack
//
//==========================================================================//

#ifndef ACTIONFACTORY_H
#define ACTIONFACTORY_H

#ifdef _WIN32
#pragma once
#endif

#include "actions.h"

class CQP2EditorMainWindow;

class CActionFactory
{
public:
	CActionFactory( void );
	~CActionFactory( void );

	void Init( CQP2EditorMainWindow *pMainWindow ) { m_pMainWindow = pMainWindow; }
	void UndoActions( void );
	void RedoActions( void );
	void SetUndoStackSize( int nSize );

	static CActionFactory *Get( void );

	void ClearData( void );
	void AddAction( IEditorAction *pAction );
	void Undo_Extrusion( void );
	bool AbortPending( void );
	void DebugPrintStack( void );

	void BeginExtrusionActions( void ) { BeginBatch( ACTION_BATCH_EXTRUSION ); }
	void EndExtrusionActions( void ) { EndBatch( true ); }

	void MarkUndoPointNow( void );
	void MarkUndoPointAtFrameEnd( void ) { m_bMarkUndoAtFrameEnd = true; }
	void FrameUpdate( void );
	bool IsUndoingOrRedoing( void ) const { return m_bIgnoreNewActions; }
	int GetBatchStackCount( void ) const { return m_batchStack.size(); }

private:
	void BeginBatch( ActionType_t type );
	void EndBatch( bool bClearRedo );
	void CommitAction( IEditorAction *pAction, bool bClearRedo );

	QVector< CBatchActions * >	m_batchStack;

	void ClearStack( QList< IEditorAction * > &list );
	void AddUndoAction( IEditorAction *pAction );
	void CleanUpTempActions( void );

	QList< IEditorAction * >	m_tempUndoActions;
	QList< IEditorAction * >	m_tempRedoActions;
	QList< IEditorAction * >	m_lUndoList;
	QList< IEditorAction * >	m_lRedoList;

	static CActionFactory		*m_pActionFactory;
	CQP2EditorMainWindow		*m_pMainWindow;
	int							m_nMaxStackSize;
	bool						m_bIgnoreNewActions;
	bool						m_bMarkUndoAtFrameEnd;
};

#endif // ACTIONFACTORY_H
