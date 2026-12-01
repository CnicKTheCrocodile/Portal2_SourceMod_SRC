//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Base connection between two editor items
//
//==========================================================================//

#ifndef EDITORITEMCONNECTION_H
#define EDITORITEMCONNECTION_H

#ifdef _WIN32
#pragma once
#endif

#include "editoritembase.h"

class CEditorItemConnection
{
public:
	CEditorItemConnection( void );
	~CEditorItemConnection( void );

	CEditorItemBase *GetSender( void ) const;
	void SetSender( CEditorItemBase *pSender );
	CEditorItemBase *GetReceiver( void ) const;
	void SetReceiver( CEditorItemBase *pReceiver );
	QString GetName( void ) const { return m_strName; }
	ConnectionType_t GetType( void ) const;
	void SetType( ConnectionType_t type );
	void MarkAsDeleted( bool bDeleted );
	bool IsMarkedAsDeleted( void ) { return m_bMarkedAsDeleted; }

	virtual void OnUpdate( void ) {}
	virtual bool ShouldFrameUpdate( void ) const { return false; }
	virtual void FrameUpdate( void ) {}
	virtual void Render( void ) {}
	virtual void Export( ExportLimitData_t &exportLimit, QString *pOutput ) {}

protected:
	CEditorItemBase		*m_pSender;
	CEditorItemBase		*m_pReceiver;
	ConnectionType_t	m_Type;
	QString				m_strName;
	bool				m_bMarkedAsDeleted;
};

#endif // EDITORITEMCONNECTION_H
