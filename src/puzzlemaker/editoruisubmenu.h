//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Submenu container panel for Puzzle Maker context and top menus
//
//==========================================================================//

#ifndef EDITORUISUBMENU_H
#define EDITORUISUBMENU_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruipanel.h"

class CEditorItemBase;
class CEditorUILabel;
class CEditorUIMenu;
class CEditorUISubMenuItem;

class CEditorUISubMenu : public CEditorUIPanel
{
public:
	CEditorUISubMenu( const QString &strTitle );
	~CEditorUISubMenu( void );

	void AddItem( CEditorUISubMenuItem *pSubMenuItem );
	void AddSeparator( void );

	void SetParentMenu( CEditorUIMenu *pParentMenu );
	CEditorUIMenu *GetParentMenu( void ) const;
	void SetParentMenuItem( CEditorUISubMenuItem *pParentMenuItem );
	void SetIsConnectionsFlyout( void );

	void SetItem( CEditorItemBase *pItem );
	CEditorItemBase *GetItem( void ) const { return m_pItem; }
	CEditorUILabel *GetTitleLabel( void ) const;

	void HideMenu( void );
	void ShowMenu( int x, int y, int nGrowX, int nGrowY );

	void SetCheckedItemIndex( int nItemIndex );
	void SetDefaultCheckedItemIndex( int nItemIndex );
	void RevertToDefaultItemIndex( void );
	bool IsFlyOut( void ) const;

	virtual void UpdateMouse( const UI_MouseState_t &mouseState );
	virtual void UpdateSize( int nViewportWidth, int nViewportHeight );
	virtual void Render( void );
	virtual void SetPos( int x, int y );
	virtual void SetVisible( bool bVisible );
	virtual void SetEnabled( bool bEnabled );
	virtual bool IsMouseInPanel( int nMouseX, int nMouseY );
	virtual void FrameUpdate( void );

	void GetSubMenuSize( int &nWidth, int &nHeight, int &nItemWidth, int &nShortcutWidth );
	void SetMaxSizes( int nMaxItemWidth, int nMaxShortcutWidth );
	void ItemClicked( void );
	void RenderFlyOuts( void );

	const QVector< CEditorUISubMenuItem * > &GetItems( void ) const;

private:
	void UpdateSubMenuSize( void );
	int GetHeightAtIndex( int nIndex );
	void CheckItemForErrors( void );
	void RenderErrors( void );

	bool								m_bShouldUpdateSize;
	int									m_nMaxItemWidth;
	int									m_nMaxShortcutWidth;
	CEditorUILabel						*m_pTitleLabel;
	int									m_nTitleBarHeight;
	QVector< CEditorUISubMenuItem * >	m_pSubMenuItems;
	QVector< int >						m_SeparatorIndices;
	CEditorUIMenu						*m_pParentMenu;
	CEditorUISubMenuItem				*m_pParentMenuItem;
	bool								m_bIsFlyOut;
	float								m_flGrowTimer;
	float								m_flGrowRateX;
	float								m_flGrowRateY;
	float								m_flCurWidth;
	float								m_flCurHeight;
	int									m_nGrowX;
	int									m_nGrowY;
	bool								m_bFullyVisible;
	bool								m_bIsConnectionsFlyout;
	int									m_nInitialCheckedIndex;
	CEditorItemBase						*m_pItem;
	unsigned int						m_uiErrorTexture;
	QVector< CEditorUILabel * >			m_vErrorLabels;
};

#endif // EDITORUISUBMENU_H
