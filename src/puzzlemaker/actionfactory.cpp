//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Undo/redo action manager and batching stack
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "actionfactory.h"
#include "datamodel.h"
#include "editoritemfactory.h"
#include "mainwindow.h"
#include "utils.h"

CActionFactory *CActionFactory::m_pActionFactory = NULL;

//-----------------------------------------------------------------------------
// Purpose: Singleton accessor
//-----------------------------------------------------------------------------
CActionFactory *CActionFactory::Get( void )
{
	if ( !m_pActionFactory )
	{
		m_pActionFactory = new CActionFactory();
	}

	return m_pActionFactory;
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CActionFactory::CActionFactory( void )
	: m_pMainWindow( NULL )
	, m_nMaxStackSize( 1000 )
	, m_bIgnoreNewActions( false )
	, m_bMarkUndoAtFrameEnd( false )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CActionFactory::~CActionFactory( void )
{
	ClearData();

	if ( m_pActionFactory )
	{
		CActionFactory *pFactory = m_pActionFactory;
		m_pActionFactory = NULL;
		if ( pFactory != this )
		{
			delete pFactory;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Push an action onto the main undo list, capping at m_nMaxStackSize
//-----------------------------------------------------------------------------
void CActionFactory::AddUndoAction( IEditorAction *pAction )
{
	if ( m_lUndoList.count() == m_nMaxStackSize )
	{
		m_lUndoList.pop_front();
	}

	m_lUndoList.push_back( pAction );
}

//-----------------------------------------------------------------------------
// Purpose: Commit a finished action/batch to the selection or main undo stack
//-----------------------------------------------------------------------------
void CActionFactory::CommitAction( IEditorAction *pAction, bool bClearRedo )
{
	if ( pAction->IsSelection() )
	{
		m_tempUndoActions.push_back( pAction );
	}
	else
	{
		while ( !m_tempUndoActions.isEmpty() )
		{
			AddUndoAction( m_tempUndoActions.front() );
			m_tempUndoActions.pop_front();
		}

		AddUndoAction( pAction );

		g_TestChamber.MarkAllDirty();

		if ( bClearRedo )
		{
			ClearStack( m_lRedoList );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Undo the top action from either the temporary or main undo stack
//-----------------------------------------------------------------------------
void CActionFactory::UndoActions( void )
{
	bool bIsRealAction = m_tempUndoActions.isEmpty();
	QList< IEditorAction * > &undoList = bIsRealAction ? m_lUndoList : m_tempUndoActions;
	if ( undoList.isEmpty() )
	{
		return;
	}

	m_bIgnoreNewActions = true;

	IEditorAction *pCurrentAction = undoList.back();
	undoList.pop_back();

	pCurrentAction->Undo();

	QList< IEditorAction * > &redoList = bIsRealAction ? m_lRedoList : m_tempRedoActions;
	redoList.push_back( pCurrentAction );

	if ( !pCurrentAction->IsSelection() )
	{
		g_TestChamber.MarkAllDirty();
	}

	g_ItemManager.ItemsNeedUpdating();

	m_bIgnoreNewActions = false;
}

//-----------------------------------------------------------------------------
// Purpose: Clear temporary selection undo/redo stacks
//-----------------------------------------------------------------------------
void CActionFactory::CleanUpTempActions( void )
{
	ClearStack( m_tempUndoActions );
	ClearStack( m_tempRedoActions );
}

//-----------------------------------------------------------------------------
// Purpose: Redo the top action from either the main or temporary redo stack
//-----------------------------------------------------------------------------
void CActionFactory::RedoActions( void )
{
	bool bIsRealAction = !m_lRedoList.isEmpty();
	QList< IEditorAction * > &undoList = bIsRealAction ? m_lUndoList : m_tempUndoActions;
	QList< IEditorAction * > &redoList = bIsRealAction ? m_lRedoList : m_tempRedoActions;

	if ( bIsRealAction )
	{
		CleanUpTempActions();
	}

	if ( redoList.isEmpty() )
	{
		return;
	}

	m_bIgnoreNewActions = true;

	IEditorAction *pCurrentAction = redoList.back();
	redoList.pop_back();

	pCurrentAction->Do();

	undoList.push_back( pCurrentAction );

	if ( !pCurrentAction->IsSelection() )
	{
		g_TestChamber.MarkAllDirty();
	}

	g_ItemManager.ItemsNeedUpdating();

	m_bIgnoreNewActions = false;
}

//-----------------------------------------------------------------------------
// Purpose: Set the maximum undo stack size and trim excess entries
//-----------------------------------------------------------------------------
void CActionFactory::SetUndoStackSize( int nStackSize )
{
	if ( nStackSize < m_nMaxStackSize )
	{
		int nRemovalCount = m_nMaxStackSize - nStackSize;
		for ( int i = 0; i < nRemovalCount && !m_lUndoList.isEmpty(); ++i )
		{
			m_lUndoList.pop_front();
		}
	}

	m_nMaxStackSize = nStackSize;
}

//-----------------------------------------------------------------------------
// Purpose: Finalize deletions and destroy all actions in an undo/redo stack
//-----------------------------------------------------------------------------
void CActionFactory::ClearStack( QList< IEditorAction * > &lList )
{
	while ( !lList.isEmpty() )
	{
		IEditorAction *pCurrentAction = lList.back();
		pCurrentAction->DeleteDeletedData();
		delete pCurrentAction;
		lList.pop_back();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Clear all undo/redo lists and active action batches
//-----------------------------------------------------------------------------
void CActionFactory::ClearData( void )
{
	ClearStack( m_lUndoList );
	ClearStack( m_lRedoList );
	ClearStack( m_tempUndoActions );
	ClearStack( m_tempRedoActions );

	for ( int i = 0; i < m_batchStack.size(); ++i )
	{
		delete m_batchStack[i];
	}
	m_batchStack.clear();
}

//-----------------------------------------------------------------------------
// Purpose: Recursively print an action or batch hierarchy for debugging
//-----------------------------------------------------------------------------
void PrintAction( IEditorAction *pAction, int nStackDepth )
{
	CBatchActions *pBatch = dynamic_cast< CBatchActions * >( pAction );
	if ( pBatch )
	{
		PrintTab( nStackDepth, pBatch->GetName() );
		PrintTab( nStackDepth, QString( "{" ) );
		for ( int i = 0; i < pBatch->Count(); ++i )
		{
			PrintAction( pBatch->GetActionAtIndex( i ), nStackDepth + 1 );
		}
		PrintTab( nStackDepth, QString( "}" ) );
	}
	else
	{
		PrintTab( nStackDepth, pAction->GetName() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Dump the current batch stack to debug output
//-----------------------------------------------------------------------------
void CActionFactory::DebugPrintStack( void )
{
	for ( int i = 0; i < m_batchStack.size(); ++i )
	{
		PrintAction( m_batchStack[i], i );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Push a new batch onto the batch stack
//-----------------------------------------------------------------------------
void CActionFactory::BeginBatch( ActionType_t type )
{
	CBatchActions *pBatch = new CBatchActions( type );
	m_batchStack.push_back( pBatch );
}

//-----------------------------------------------------------------------------
// Purpose: Pop the top batch and fold it into its parent or commit it
//-----------------------------------------------------------------------------
void CActionFactory::EndBatch( bool bClearRedo )
{
	if ( m_batchStack.isEmpty() )
	{
		return;
	}

	CBatchActions *pCurrentBatch = m_batchStack.last();
	m_batchStack.pop_back();

	if ( !m_batchStack.isEmpty() )
	{
		m_batchStack.last()->AddAction( pCurrentBatch );
	}
	else if ( pCurrentBatch->Count() > 0 )
	{
		CommitAction( pCurrentBatch, bClearRedo );
	}
	else
	{
		delete pCurrentBatch;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Execute and record a new editor action in the active batch
//-----------------------------------------------------------------------------
void CActionFactory::AddAction( IEditorAction *pAction )
{
	if ( !pAction )
	{
		return;
	}

	if ( !pAction->SubstantialAction() )
	{
		delete pAction;
		return;
	}

	pAction->Do();

	if ( m_bIgnoreNewActions )
	{
		delete pAction;
		return;
	}

	if ( m_batchStack.isEmpty() )
	{
		BeginBatch( ACTION_BATCH_DEFAULT );
	}

	m_batchStack.last()->AddAction( pAction );
}

//-----------------------------------------------------------------------------
// Purpose: Undo actions back through the most recent extrusion batch
//-----------------------------------------------------------------------------
void CActionFactory::Undo_Extrusion( void )
{
	m_bIgnoreNewActions = true;

	CBatchActions *pCurrentBatch = m_batchStack.last();
	for ( int i = pCurrentBatch->Count() - 1; i >= 0; --i )
	{
		IEditorAction *pAction = pCurrentBatch->GetActionAtIndex( i );
		bool bIsLastBatch = ( pAction->GetType() == ACTION_BATCH_EXTRUSION );
		pAction->Undo();
		pCurrentBatch->RemoveActionAtIndex( i );

		if ( bIsLastBatch )
		{
			break;
		}
	}

	m_bIgnoreNewActions = false;
}

//-----------------------------------------------------------------------------
// Purpose: Undo and discard any pending batched actions
//-----------------------------------------------------------------------------
bool CActionFactory::AbortPending( void )
{
	bool bSubstantial = false;
	m_bIgnoreNewActions = true;

	for ( int i = 0; i < m_batchStack.size(); ++i )
	{
		CBatchActions *pBatch = m_batchStack.last();
		m_batchStack.pop_back();

		bSubstantial |= pBatch->SubstantialAction();
		pBatch->Undo();
		delete pBatch;
	}

	m_bIgnoreNewActions = false;
	return bSubstantial;
}

//-----------------------------------------------------------------------------
// Purpose: Commit all open batches and begin a fresh default batch
//-----------------------------------------------------------------------------
void CActionFactory::MarkUndoPointNow( void )
{
	while ( !m_batchStack.isEmpty() )
	{
		EndBatch( true );
	}

	BeginBatch( ACTION_BATCH_DEFAULT );
}

//-----------------------------------------------------------------------------
// Purpose: Per-frame update to commit deferred undo points
//-----------------------------------------------------------------------------
void CActionFactory::FrameUpdate( void )
{
	if ( m_bMarkUndoAtFrameEnd )
	{
		m_bMarkUndoAtFrameEnd = false;
		MarkUndoPointNow();
	}
}
