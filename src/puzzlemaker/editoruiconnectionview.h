//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: 2D connection line preview overlay while connecting chamber items
//
//==========================================================================//

#ifndef EDITORUICONNECTIONVIEW_H
#define EDITORUICONNECTIONVIEW_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruipanel.h"

class CEditorItemBase;

class CEditorUIConnectionView : public CEditorUIPanel
{
public:
	CEditorUIConnectionView( void );

	void SetStartItem( CEditorItemBase *pItem );
	void SetEndItem( CEditorItemBase *pItem );

	virtual void Render( void );
	virtual void FrameUpdate( void );

private:
	void ComputeStartPos( void );

	int				m_nStartX;
	int				m_nStartY;
	CEditorItemBase	*m_pStartItem;
	CEditorItemBase	*m_pEndItem;
};

#endif // EDITORUICONNECTIONVIEW_H
