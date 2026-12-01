//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Chamber resource budget progress bar and limit warnings UI
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruibudgetbar.h"
#include "editoruilabel.h"
#include "editoruimanager.h"
#include "editoruipalette.h"
#include "editoruibordercontrols.h"
#include "datamodel.h"
#include "mainwindow.h"
#include "viewport.h"
#include "render_utils.h"
#include "utils.h"
#include "viewcolors.h"

static const float BUDGET_BAR_WARN_THRESHOLD = 0.7f;
static const QColor BUDGET_BAR_NORMAL_COLOR( 0, 0, 0, 128 );
static const QColor BUDGET_BAR_WARN_COLOR( 255, 0, 0, 128 );
static const QColor BUDGET_BAR_ERROR_COLOR( 255, 0, 0, 255 );

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUIBudgetBar::CEditorUIBudgetBar( void )
	: m_flProgress( 0.0f )
{
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorUIBudgetBar::~CEditorUIBudgetBar( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Load textures and initialize budget bar labels and limit panels
//-----------------------------------------------------------------------------
void CEditorUIBudgetBar::LoadResources( void )
{
	SetColor( UI_BORDER_COLOR, QColor( 0, 0, 0, 200 ) );

	CQP2EditorViewport *pViewport = GetViewport();
	m_uiLimitTexture[BUDGET_WARNING_PANEL] = pViewport->LoadOpenGLTexture( "palette/budget_warning.png" );
	m_uiLimitTexture[BUDGET_ERROR_PANEL] = pViewport->LoadOpenGLTexture( "palette/budget_error.png" );

	m_pLimitPanel = g_pUIManager->CreateUIPanel();
	m_pLimitPanel->SetVisible( false );
	m_pLimitPanel->SetEnabled( false );

	for ( int i = 0; i < BUDGET_BAR_COUNT; ++i )
	{
		m_pLimitLabels[i] = g_pUIManager->CreateLabel();
		m_pLimitLabels[i]->SetTextFont( UI_FIXED_SMALL_FONT );
		m_pLimitLabels[i]->SetTextColor( QColor( 0, 0, 0, 255 ) );
		m_pLimitLabels[i]->SetVisible( false );
		m_pLimitLabels[i]->SetText( "Warning!", false );
	}

	m_strLimitStrings[BUDGET_ERROR_PANEL][BUDGET_BAR_EDICT_COUNT] = "#PORTAL2_PuzzleEditor_Budget_Error_Edicts";
	m_strLimitStrings[BUDGET_ERROR_PANEL][BUDGET_BAR_BRUSH_COUNT] = "#PORTAL2_PuzzleEditor_Budget_Error_Brushes";
	m_strLimitStrings[BUDGET_ERROR_PANEL][BUDGET_BAR_BRUSH_SIDE_COUNT] = "#PORTAL2_PuzzleEditor_Budget_Error_Brushes";
	m_strLimitStrings[BUDGET_ERROR_PANEL][BUDGET_BAR_OVERLAY_COUNT] = "#PORTAL2_PuzzleEditor_Budget_Error_Overlays";

	m_strLimitStrings[BUDGET_WARNING_PANEL][BUDGET_BAR_EDICT_COUNT] = "#PORTAL2_PuzzleEditor_Budget_Warning_Edicts";
	m_strLimitStrings[BUDGET_WARNING_PANEL][BUDGET_BAR_BRUSH_COUNT] = "#PORTAL2_PuzzleEditor_Budget_Warning_Brushes";
	m_strLimitStrings[BUDGET_WARNING_PANEL][BUDGET_BAR_BRUSH_SIDE_COUNT] = "#PORTAL2_PuzzleEditor_Budget_Warning_Brushes";
	m_strLimitStrings[BUDGET_WARNING_PANEL][BUDGET_BAR_OVERLAY_COUNT] = "#PORTAL2_PuzzleEditor_Budget_Warning_Overlays";

	for ( int i = 0; i < BUDGET_BAR_COUNT; ++i )
	{
		m_pBudgetLabels[i] = g_pUIManager->CreateLabel();
		m_pBudgetLabels[i]->SetTextFont( UI_FIXED_SMALL_FONT );
		m_pBudgetLabels[i]->SetTextColor( QColor( 0, 0, 0, 255 ) );
		m_pBudgetLabels[i]->SetText( "Budget: ", false );
		m_pBudgetLabels[i]->SetVisible( true );
	}

	m_pAverageLabel = g_pUIManager->CreateLabel();
	m_pAverageLabel->SetTextFont( UI_FIXED_SMALL_FONT );
	m_pAverageLabel->SetTextColor( QColor( 0, 0, 0, 255 ) );
	m_pAverageLabel->SetText( "Average: ", false );
	m_pAverageLabel->SetVisible( true );

	m_pProgressLabel = g_pUIManager->CreateLabel();
	m_pProgressLabel->SetTextFont( UI_FIXED_SMALL_FONT );
	m_pProgressLabel->SetTextColor( QColor( 0, 0, 0, 255 ) );
	m_pProgressLabel->SetText( "Progress: ", false );
	m_pProgressLabel->SetVisible( true );
}

//-----------------------------------------------------------------------------
// Purpose: Resize and position the budget bar and its labels
//-----------------------------------------------------------------------------
void CEditorUIBudgetBar::UpdateSize( int nViewportWidth, int nViewportHeight )
{
	m_nX = nViewportHeight / 80;
	m_nBarHeight = qMax( nViewportHeight / 90, 2 );

	int nPaletteWidth = g_pUIManager->GetPallete()->GetPaletteWidth();
	m_nHeight = m_nBarHeight + 8;
	m_nY = nViewportHeight - ( nViewportHeight / 40 ) - m_nHeight;
	m_nBarY = m_nY + 4;
	m_nBarX = m_nX + 4;
	m_nWidth = nPaletteWidth;
	m_nBarWidth = nPaletteWidth - 4;

	int nLimitPanelSize = nViewportHeight / 40;
	m_pLimitPanel->SetSize( nLimitPanelSize, nLimitPanelSize );
	m_pLimitPanel->SetPos( m_nX, m_nY - nLimitPanelSize - 3 );

	int nLimitLabelXPos = m_nX + nLimitPanelSize + 3;
	int nLimitLabelYPos = m_nY;
	for ( int i = 0; i < BUDGET_BAR_COUNT; ++i )
	{
		int nLabelWidth = 0;
		int nLabelHeight = 0;
		m_pLimitLabels[i]->GetTextSize( nLabelWidth, nLabelHeight );
		nLimitLabelYPos -= nLabelHeight + 3;
		m_pLimitLabels[i]->SetPos( nLimitLabelXPos, nLimitLabelYPos );
	}

	int nTextWidth = 0;
	int nTextHeight = 0;
	m_pProgressLabel->GetTextSize( nTextWidth, nTextHeight );

	int nTextX = m_nX + m_nWidth;
	int nTextY = m_nY - 6 * nTextHeight;
	for ( int i = 0; i < BUDGET_BAR_COUNT; ++i )
	{
		m_pBudgetLabels[i]->SetPos( nTextX, nTextY );
		nTextY += nTextHeight;
	}

	m_pAverageLabel->SetPos( nTextX, nTextY );
	nTextY += nTextHeight;
	m_pProgressLabel->SetPos( nTextX, nTextY );
}

//-----------------------------------------------------------------------------
// Purpose: Render the budget bar, warning gradient, overflow bar, and labels
//-----------------------------------------------------------------------------
void CEditorUIBudgetBar::Render( void )
{
	if ( !m_bVisible || !GetMainWindow()->IsBudgetBarEnabled() )
	{
		return;
	}

	CQP2EditorViewport *pViewport = GetViewport();
	int nProgressWidth = (int)( m_flProgress * (float)m_nBarWidth );

	if ( m_flProgress >= BUDGET_BAR_WARN_THRESHOLD )
	{
		nProgressWidth = (int)( (float)m_nBarWidth * BUDGET_BAR_WARN_THRESHOLD );
		float flOverflow = m_flProgress - BUDGET_BAR_WARN_THRESHOLD;
		float flWarnWidth = qMin( (float)( m_nBarWidth - nProgressWidth ), flOverflow * (float)m_nBarWidth );

		int x1 = m_nBarX + nProgressWidth;
		int y1 = pViewport->GetViewportHeight() - m_nBarY - m_nBarHeight;
		int x2 = x1 + (int)flWarnWidth;
		int y2 = y1 + m_nBarHeight;

		float flWarnColorScale = flOverflow / ( 1.0f - BUDGET_BAR_WARN_THRESHOLD );
		if ( flWarnColorScale > 1.0f )
		{
			flWarnColorScale = 1.0f;
		}

		QColor warnEndColor = QColorLerp( BUDGET_BAR_NORMAL_COLOR, BUDGET_BAR_WARN_COLOR, flWarnColorScale );

		glBegin( GL_QUADS, 1 );
		qglColor( BUDGET_BAR_NORMAL_COLOR );
		glVertex3f( (float)x1, (float)y1, 0.0f );
		qglColor( warnEndColor );
		glVertex3f( (float)x2, (float)y1, 0.0f );
		qglColor( warnEndColor );
		glVertex3f( (float)x2, (float)y2, 0.0f );
		qglColor( BUDGET_BAR_NORMAL_COLOR );
		glVertex3f( (float)x1, (float)y2, 0.0f );
		glEnd();
	}

	if ( m_flProgress >= 1.0f )
	{
		int nErrorWidth = (int)( ( m_flProgress - 1.0f ) * (float)m_nBarWidth );
		QColor errorColor = BUDGET_BAR_ERROR_COLOR;
		errorColor.setAlpha( (int)( GetPulsingAlpha() * 255.0f ) );
		pViewport->Draw2DQuadFilled( m_nBarX + m_nBarWidth, m_nBarY, nErrorWidth, m_nBarHeight, errorColor );
	}

	pViewport->Draw2DQuadFilled( m_nBarX, m_nBarY, nProgressWidth, m_nBarHeight, BUDGET_BAR_NORMAL_COLOR );
	pViewport->Draw2DBoxOutline( m_nX, m_nY, m_nWidth, m_nHeight, m_Colors[UI_BORDER_COLOR] );

	for ( int i = 0; i < BUDGET_BAR_COUNT; ++i )
	{
		if ( m_pLimitLabels[i]->GetVisible() )
		{
			int nTextX = 0;
			int nTextY = 0;
			int nTextWidth = 0;
			int nTextHeight = 0;
			m_pLimitLabels[i]->GetPos( nTextX, nTextY );
			m_pLimitLabels[i]->GetTextSize( nTextWidth, nTextHeight );
			pViewport->Draw2DQuadFilled( nTextX, nTextY, nTextWidth, nTextHeight, QColor( 205, 208, 206, 128 ) );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Update budget progress, warning/error indicators, and debug labels
//-----------------------------------------------------------------------------
void CEditorUIBudgetBar::FrameUpdate( void )
{
	float flBudgetLimits[BUDGET_BAR_COUNT];
	flBudgetLimits[BUDGET_BAR_EDICT_COUNT] = g_TestChamber.GetEntityLimitScale();
	flBudgetLimits[BUDGET_BAR_BRUSH_COUNT] = g_TestChamber.GetBrushLimitScale();
	flBudgetLimits[BUDGET_BAR_BRUSH_SIDE_COUNT] = g_TestChamber.GetBrushSideLimitScale();
	flBudgetLimits[BUDGET_BAR_OVERLAY_COUNT] = g_TestChamber.GetOverlayLimitScale();

	float flAverageLimit = ( flBudgetLimits[BUDGET_BAR_EDICT_COUNT] +
							 flBudgetLimits[BUDGET_BAR_BRUSH_COUNT] +
							 flBudgetLimits[BUDGET_BAR_BRUSH_SIDE_COUNT] +
							 flBudgetLimits[BUDGET_BAR_OVERLAY_COUNT] ) * 0.25f;

	float flMaxLimit = 0.0f;
	for ( int i = 0; i < BUDGET_BAR_COUNT; ++i )
	{
		if ( flBudgetLimits[i] > flMaxLimit )
		{
			flMaxLimit = flBudgetLimits[i];
		}
	}

	float t = qMin( flMaxLimit, 1.0f );
	m_flProgress = ( ( 1.0f - t ) * flAverageLimit ) + ( t * flMaxLimit );

	if ( GetMainWindow()->IsBudgetBarEnabled() )
	{
		unsigned int uiLimitPanelTextureID = 0;
		if ( flMaxLimit > 1.0f )
		{
			uiLimitPanelTextureID = m_uiLimitTexture[BUDGET_ERROR_PANEL];
		}
		else if ( flMaxLimit > BUDGET_BAR_WARN_THRESHOLD )
		{
			uiLimitPanelTextureID = m_uiLimitTexture[BUDGET_WARNING_PANEL];
		}

		int nIsBarInError[BUDGET_BAR_COUNT];
		for ( int i = 0; i < BUDGET_BAR_COUNT; ++i )
		{
			nIsBarInError[i] = INT_MAX;
		}

		float flLimitThreshold[BUDGET_LIMIT_PANEL_COUNT];
		flLimitThreshold[BUDGET_ERROR_PANEL] = 1.0f;
		flLimitThreshold[BUDGET_WARNING_PANEL] = BUDGET_BAR_WARN_THRESHOLD;

		int nCurLabel = 0;
		for ( int i = 0; i < BUDGET_LIMIT_PANEL_COUNT; ++i )
		{
			for ( int j = 0; j < BUDGET_BAR_COUNT; ++j )
			{
				if ( nIsBarInError[j] > i && flBudgetLimits[j] > flLimitThreshold[i] )
				{
					nIsBarInError[j] = i;
					if ( j == BUDGET_BAR_BRUSH_COUNT )
					{
						nIsBarInError[BUDGET_BAR_BRUSH_SIDE_COUNT] = i;
					}
					else if ( j == BUDGET_BAR_BRUSH_SIDE_COUNT )
					{
						nIsBarInError[BUDGET_BAR_BRUSH_COUNT] = i;
					}

					if ( nCurLabel < BUDGET_BAR_COUNT )
					{
						m_pLimitLabels[nCurLabel]->SetText( m_strLimitStrings[i][j], true );
						++nCurLabel;
					}
				}
			}
		}

		bool bShowLabels = false;
		int nMouseX = 0;
		int nMouseY = 0;
		g_pUIManager->GetMousePos( nMouseX, nMouseY );

		if ( uiLimitPanelTextureID != 0 )
		{
			m_pLimitPanel->SetTexture( uiLimitPanelTextureID );
			m_pLimitPanel->SetVisible( true );
			m_pLimitPanel->SetEnabled( true );

			if ( m_pLimitPanel->IsMouseInPanel( nMouseX, nMouseY ) )
			{
				bShowLabels = true;
			}
		}
		else
		{
			m_pLimitPanel->SetVisible( false );
			m_pLimitPanel->SetEnabled( false );
		}

		for ( int i = 0; i < nCurLabel; ++i )
		{
			m_pLimitLabels[i]->SetVisible( bShowLabels );
		}
	}
	else
	{
		for ( int i = 0; i < BUDGET_BAR_COUNT; ++i )
		{
			m_pLimitLabels[i]->SetVisible( false );
		}
		m_pLimitPanel->SetVisible( false );
	}

	m_pBudgetLabels[BUDGET_BAR_EDICT_COUNT]->SetText( QString( "Edict: " ) + QString::number( flBudgetLimits[BUDGET_BAR_EDICT_COUNT] ), false );
	m_pBudgetLabels[BUDGET_BAR_BRUSH_COUNT]->SetText( QString( "Brush: " ) + QString::number( flBudgetLimits[BUDGET_BAR_BRUSH_COUNT] ), false );
	m_pBudgetLabels[BUDGET_BAR_BRUSH_SIDE_COUNT]->SetText( QString( "BrushSide: " ) + QString::number( flBudgetLimits[BUDGET_BAR_BRUSH_SIDE_COUNT] ), false );
	m_pBudgetLabels[BUDGET_BAR_OVERLAY_COUNT]->SetText( QString( "Overlay: " ) + QString::number( flBudgetLimits[BUDGET_BAR_OVERLAY_COUNT] ), false );
	m_pAverageLabel->SetText( QString( "Average: " ) + QString::number( flAverageLimit ), false );
	m_pProgressLabel->SetText( QString( "Progress: " ) + QString::number( m_flProgress ), false );

	bool bShowDebugLabels = GetMainWindow()->ShouldShowBudgetNumbers();
	for ( int i = 0; i < BUDGET_BAR_COUNT; ++i )
	{
		m_pBudgetLabels[i]->SetVisible( bShowDebugLabels );
	}
	m_pAverageLabel->SetVisible( bShowDebugLabels );
	m_pProgressLabel->SetVisible( bShowDebugLabels );
}

//-----------------------------------------------------------------------------
// Purpose: Check if chamber resource usage exceeds export limits
//-----------------------------------------------------------------------------
bool CEditorUIBudgetBar::IsOverLimits( void ) const
{
	return ( m_flProgress > 1.0f ) && GetMainWindow()->IsBudgetBarEnabled();
}
