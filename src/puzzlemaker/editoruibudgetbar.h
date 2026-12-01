//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Chamber resource budget progress bar and limit warnings UI
//
//==========================================================================//

#ifndef EDITORUIBUDGETBAR_H
#define EDITORUIBUDGETBAR_H

#ifdef _WIN32
#pragma once
#endif

#include "editoruipanel.h"

class CEditorUILabel;

enum BudgetBarType_t
{
	BUDGET_BAR_EDICT_COUNT = 0,
	BUDGET_BAR_BRUSH_COUNT = 1,
	BUDGET_BAR_BRUSH_SIDE_COUNT = 2,
	BUDGET_BAR_OVERLAY_COUNT = 3,
	BUDGET_BAR_COUNT = 4,
};

enum BudgetLimitPanel_t
{
	BUDGET_ERROR_PANEL = 0,
	BUDGET_WARNING_PANEL = 1,
	BUDGET_LIMIT_PANEL_COUNT = 2,
};

class CEditorUIBudgetBar : public CEditorUIPanel
{
public:
	CEditorUIBudgetBar( void );
	~CEditorUIBudgetBar( void );

	virtual void LoadResources( void );
	virtual void Render( void );
	virtual void FrameUpdate( void );
	virtual void UpdateSize( int nViewportWidth, int nViewportHeight );

	bool IsOverLimits( void ) const;

private:
	float			m_flProgress;
	int				m_nBarX;
	int				m_nBarY;
	int				m_nBarWidth;
	int				m_nBarHeight;
	CEditorUIPanel	*m_pLimitPanel;
	unsigned int	m_uiLimitTexture[BUDGET_LIMIT_PANEL_COUNT];
	CEditorUILabel	*m_pLimitLabels[BUDGET_BAR_COUNT];
	QString			m_strLimitStrings[BUDGET_LIMIT_PANEL_COUNT][BUDGET_BAR_COUNT];
	CEditorUILabel	*m_pBudgetLabels[BUDGET_BAR_COUNT];
	CEditorUILabel	*m_pAverageLabel;
	CEditorUILabel	*m_pProgressLabel;
};

#endif // EDITORUIBUDGETBAR_H
