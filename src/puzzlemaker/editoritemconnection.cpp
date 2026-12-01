//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Base connection between two editor items
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoritemconnection.h"
#include "render_utils.h"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorItemConnection::CEditorItemConnection( void )
	: m_pSender( NULL )
	, m_pReceiver( NULL )
	, m_Type( CONNECTION_STANDARD )
	, m_bMarkedAsDeleted( false )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorItemConnection::~CEditorItemConnection( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Get the sender item
//-----------------------------------------------------------------------------
CEditorItemBase *CEditorItemConnection::GetSender( void ) const
{
	return m_pSender;
}

//-----------------------------------------------------------------------------
// Purpose: Set the sender item
//-----------------------------------------------------------------------------
void CEditorItemConnection::SetSender( CEditorItemBase *pSender )
{
	m_pSender = pSender;
}

//-----------------------------------------------------------------------------
// Purpose: Get the receiver item
//-----------------------------------------------------------------------------
CEditorItemBase *CEditorItemConnection::GetReceiver( void ) const
{
	return m_pReceiver;
}

//-----------------------------------------------------------------------------
// Purpose: Set the receiver item
//-----------------------------------------------------------------------------
void CEditorItemConnection::SetReceiver( CEditorItemBase *pReceiver )
{
	m_pReceiver = pReceiver;
}

//-----------------------------------------------------------------------------
// Purpose: Get the connection type
//-----------------------------------------------------------------------------
ConnectionType_t CEditorItemConnection::GetType( void ) const
{
	return m_Type;
}

//-----------------------------------------------------------------------------
// Purpose: Set the connection type
//-----------------------------------------------------------------------------
void CEditorItemConnection::SetType( ConnectionType_t type )
{
	m_Type = type;
}

//-----------------------------------------------------------------------------
// Purpose: Mark or unmark this connection as deleted
//-----------------------------------------------------------------------------
void CEditorItemConnection::MarkAsDeleted( bool bDeleted )
{
	m_bMarkedAsDeleted = bDeleted;
}
