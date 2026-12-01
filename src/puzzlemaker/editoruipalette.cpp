//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Sliding item palette panel for the Portal 2 Puzzle Maker editor
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruipalette.h"
#include "editoruibordercontrols.h"
#include "editoruidraggablebutton.h"
#include "editoruilabel.h"
#include "editoruimanager.h"
#include "editoritemfactory.h"
#include "datamodel.h"
#include "utils.h"
#include "viewcolors.h"
#include "viewport.h"

bool g_bAnimateMenus = true;

static const float PALETTE_SLIDE_OUT_TIME = 0.15f;
static const float PALETTE_SLIDE_IN_TIME = 0.15f;
static const float PALETTE_HIDE_TIME = 0.0f;

static const QColor SIDEBAR_BUTTON_NORMAL_COLOR = BORDER_CONTROL_HOVER_COLOR;
static const QColor SIDEBAR_BUTTON_HOVER_COLOR = BORDER_CONTROL_ACTIVE_COLOR;
static const QColor PALETTE_BORDER_COLOR = BORDER_CONTROL_ACTIVE_TEXT_COLOR;

static const QColor PALETTE_BACKGROUND_COLOR( 255, 255, 255, 196 );
static const QColor PALETTE_ACTIVE_TAB_COLOR( 255, 255, 255, 196 );
static const QColor PALETTE_INACTIVE_TAB_COLOR( 196, 196, 196, 196 );
static const QColor GRID_LINE_COLOR( 0, 0, 0, 56 );

static const QString BLANK_IMAGE( "palette/_blank.png" );

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUIPalette::CEditorUIPalette( void )
	: m_flPaletteAlphaScale( 1.0f )
	, m_nSlideDir( 0 )
	, m_flSlideTotalTime( 0.0f )
	, m_flSlideFinishTime( 0.0f )
	, m_flCurPaletteWidth( 0.0f )
	, m_flPaletteHideTime( 0.0f )
	, m_bDrawFooterNameBorder( false )
	, m_uiCurrentOrderNumber( 0 )
	, m_pActiveItemButton( NULL )
	, m_bPaletteVisible( false )
	, m_eCurrentTab( UI_PALETTE_TAB_ITEMS )
{
	SetColor( UI_BORDER_COLOR, PALETTE_BORDER_COLOR );
	SetColor( UI_BACKGROUND_COLOR, PALETTE_BACKGROUND_COLOR );

	for ( int i = 0; i < UI_PALETTE_TAB_COUNT; ++i )
	{
		m_pTabLabels[i] = NULL;
		m_pTabPanels[i] = g_pUIManager->CreateUIPanel();
		m_pTabPanels[i]->SetVisible( false );
	}

	InitTab( UI_PALETTE_TAB_ITEMS, "#PORTAL2_PuzzleEditor_Palette_tab_items" );
	InitFooter();
	SetCanHaveFocus( false );
}

//-----------------------------------------------------------------------------
// Purpose: Load item button icons and populate palette grid slots
//-----------------------------------------------------------------------------
void CEditorUIPalette::LoadResources( void )
{
	CQP2EditorViewport *pViewport = GetViewport();
	unsigned int uiDummyTexture = pViewport->LoadOpenGLTexture( BLANK_IMAGE );

	for ( int i = 0; i < 32; ++i )
	{
		CEditorUIDraggableButton *pDummyButton = g_pUIManager->CreateUIDraggableButton();
		pDummyButton->SetTexture( uiDummyTexture );
		pDummyButton->SetEnabled( false );
		m_pItemButtons.push_back( pDummyButton );
	}

	unsigned int uiItemDataCount = g_ItemManager.GetItemDataCount();
	for ( unsigned int uiItemDataIndex = 0; uiItemDataIndex < uiItemDataCount; ++uiItemDataIndex )
	{
		const CEditorItemFactory::ItemData &data = g_ItemManager.GetItemDataFromIndex( uiItemDataIndex );
		for ( int i = 0; i < data.m_SubTypes.size(); ++i )
		{
			if ( data.m_SubTypes[i].m_strPaletteImage.length() != 0 )
			{
				IntVector3D ivPos = data.m_SubTypes[i].m_ivPalettePosition;
				CEditorUIDraggableButton *pItemButton = m_pItemButtons[4 * ivPos.y() + ivPos.x() + ivPos.z()];
				unsigned int uiTex = pViewport->LoadOpenGLTexture( data.m_SubTypes[i].m_strPaletteImage );
				pItemButton->SetTexture( uiTex );
				pItemButton->SetIndex( uiItemDataIndex, i );
				pItemButton->SetEnabled( false );
				m_pItemButtons.push_back( pItemButton );
			}
		}
	}

	m_pPaletteFrame = g_pUIManager->CreateUIPanel();
	m_pPaletteFrame->SetEnabled( false );
	m_pPaletteFrame->SetVisible( false );
	HidePalette( false );
}

//-----------------------------------------------------------------------------
// Purpose: Layout item buttons, footer labels, sidebar, and tabs for viewport size
//-----------------------------------------------------------------------------
void CEditorUIPalette::UpdateSize( int nViewportWidth, int nViewportHeight )
{
	m_nButtonSize = nViewportHeight / 12;

	int nSidebarTabWidth = nViewportHeight / 80;
	int nSidebarButtonWidth = qMax( nViewportHeight / 80, 10 );

	SetPos( 0, 0 );

	m_nPaletteX = nSidebarTabWidth + nSidebarButtonWidth;

	int nFooterItemNameWidth = 0;
	int nFooterItemNameHeight = 0;
	m_pFooterItemNameLabel->GetTextSize( nFooterItemNameWidth, nFooterItemNameHeight );

	int nPaletteFooterHeight = nFooterItemNameHeight + 5;
	m_nPaletteHeight = 8 * m_nButtonSize + 13 + nPaletteFooterHeight;
	m_nPaletteY = ( nViewportHeight / 2 ) - ( m_nPaletteHeight / 2 );
	m_nPaletteWidth = 4 * m_nButtonSize + 14;

	int nStartX = m_nPaletteX + 6;
	int nStartY = m_nPaletteY + 5;
	int nCurrentY = nStartY;
	int i = 0;

	for ( int row = 0; row < 8; ++row )
	{
		int nCurrentX = nStartX;
		for ( int col = 0; col < 4; ++col )
		{
			CEditorUIDraggableButton *pButton = m_pItemButtons[i];
			pButton->SetSize( m_nButtonSize, m_nButtonSize );
			pButton->SetPos( nCurrentX, nCurrentY );
			++i;
			nCurrentX += m_nButtonSize + 1;
		}
		nCurrentY += m_nButtonSize + 1;
	}

	m_pFooterItemNameLabel->SetPos( m_nPaletteX + 10, m_nPaletteY + m_nPaletteHeight - nPaletteFooterHeight + 2 );

	int nCostWidth = 0;
	int nCostHeight = 0;
	m_pFooterItemCostLabel->GetTextSize( nCostWidth, nCostHeight );
	m_pFooterItemCostLabel->SetPos( m_nPaletteX + 10, m_nPaletteY + m_nPaletteHeight - nCostHeight - 5 );

	int nOrderWidth = 0;
	int nOrderHeight = 0;
	m_pFooterOrderNumberLabel->GetTextSize( nOrderWidth, nOrderHeight );
	m_pFooterOrderNumberLabel->SetPos( m_nPaletteX + 10, m_nPaletteY + m_nPaletteHeight - nOrderHeight - nCostHeight - 9 );

	m_nSidebarTabAngle = (int)( (float)nSidebarTabWidth / BORDER_TRIANGLE_SLOPE_FACTOR );
	m_nSidebarButtonAngle = (int)( (float)nSidebarButtonWidth / BORDER_TRIANGLE_SLOPE_FACTOR );
	m_nSidebarTabHeight = m_nPaletteHeight + 2 * m_nSidebarButtonAngle;
	m_nSidebarTabY = m_nPaletteY - m_nSidebarButtonAngle;
	m_nSidebarTabWidth = nSidebarTabWidth;
	m_nSidebarTabX = 0;

	m_nSidebarButtonHeight = m_nPaletteHeight;
	m_nSidebarButtonWidth = nSidebarButtonWidth;
	m_nSidebarButtonPosX = nSidebarTabWidth;
	m_nSidebarButtonPosY = m_nPaletteY;

	m_pPaletteFrame->SetPos( 0, m_nSidebarTabY );
	m_pPaletteFrame->SetSize( m_nPaletteWidth + m_nSidebarTabWidth, m_nPaletteHeight );

	SetSize( m_nPaletteWidth + m_nSidebarButtonWidth + nSidebarTabWidth + 30, nViewportHeight );

	UpdateTabs();
}

//-----------------------------------------------------------------------------
// Purpose: Hide the palette, optionally sliding it closed
//-----------------------------------------------------------------------------
void CEditorUIPalette::HidePalette( bool bSlideIn )
{
	if ( !m_bPaletteVisible )
	{
		return;
	}

	m_pPaletteFrame->SetEnabled( false );
	m_pActiveItemButton = NULL;

	for ( int i = 0; i < UI_PALETTE_TAB_COUNT; ++i )
	{
		m_pTabLabels[i]->SetVisible( false );
		m_pTabPanels[i]->SetEnabled( false );
	}

	m_pFooterOrderNumberLabel->SetVisible( false );
	m_pFooterItemNameLabel->SetVisible( false );
	m_pFooterItemCostLabel->SetVisible( false );

	if ( bSlideIn && g_bAnimateMenus )
	{
		if ( m_nSlideDir == 0 )
		{
			m_flSlideTotalTime = PALETTE_SLIDE_IN_TIME;
			m_nSlideDir = -1;
			m_flSlideFinishTime = (float)( g_flCurTime + PALETTE_SLIDE_IN_TIME );
			m_flCurPaletteWidth = (float)m_nPaletteWidth;
		}
	}
	else
	{
		m_bPaletteVisible = false;
		m_flCurPaletteWidth = 0.0f;
		for ( int i = 0; i < m_pItemButtons.size(); ++i )
		{
			m_pItemButtons[i]->SetEnabled( false );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Show the palette, sliding it open when menu animation is enabled
//-----------------------------------------------------------------------------
void CEditorUIPalette::ShowPalette( void )
{
	if ( m_bPaletteVisible )
	{
		return;
	}

	for ( int i = 0; i < m_pItemButtons.size(); ++i )
	{
		m_pItemButtons[i]->SetEnabled( true );
	}

	m_pPaletteFrame->SetEnabled( true );
	m_pActiveItemButton = NULL;

	QString strOrderNumber;
	UpdateOrderNumber( strOrderNumber );
	m_pFooterOrderNumberLabel->SetText( strOrderNumber, true );
	m_pFooterOrderNumberLabel->SetVisible( false );

	if ( g_bAnimateMenus )
	{
		if ( m_nSlideDir == 0 )
		{
			m_flSlideTotalTime = PALETTE_SLIDE_OUT_TIME;
			m_nSlideDir = 1;
			m_flSlideFinishTime = (float)( g_flCurTime + PALETTE_SLIDE_OUT_TIME );
			m_flCurPaletteWidth = 0.0f;
		}
	}
	else
	{
		m_nSlideDir = 0;
		m_flCurPaletteWidth = (float)m_nPaletteWidth;
		for ( int i = 0; i < UI_PALETTE_TAB_COUNT; ++i )
		{
			m_pTabLabels[i]->SetVisible( true );
			m_pTabPanels[i]->SetEnabled( true );
		}
	}

	g_ItemManager.EmitSound( SOUND_MENU_FOCUS );
	m_bPaletteVisible = true;
}

//-----------------------------------------------------------------------------
// Purpose: Render the palette sidebar, background, grid, tabs, and border
//-----------------------------------------------------------------------------
void CEditorUIPalette::Render( void )
{
	if ( !m_bVisible )
	{
		return;
	}

	CQP2EditorViewport *pViewport = GetViewport();

	QColor sidebarColor = SIDEBAR_BUTTON_NORMAL_COLOR;
	if ( m_bPaletteVisible && m_nSlideDir != -1 )
	{
		sidebarColor = SIDEBAR_BUTTON_HOVER_COLOR;
	}

	pViewport->Draw2DQuadFilled( m_nSidebarTabX, m_nSidebarTabY, m_nSidebarTabWidth, m_nSidebarTabHeight, sidebarColor );
	pViewport->Draw2DTriangleFilled(
		m_nSidebarTabX, m_nSidebarTabY - m_nSidebarTabAngle,
		m_nSidebarTabX, m_nSidebarTabY,
		m_nSidebarTabX + m_nSidebarTabWidth, m_nSidebarTabY,
		sidebarColor );

	int nBottomTriangleY = m_nSidebarTabY + m_nSidebarTabHeight;
	pViewport->Draw2DTriangleFilled(
		m_nSidebarTabX, nBottomTriangleY,
		m_nSidebarTabX, nBottomTriangleY + m_nSidebarTabAngle,
		m_nSidebarTabX + m_nSidebarTabWidth, nBottomTriangleY,
		sidebarColor );

	pViewport->Draw2DTriangleFilled(
		m_nSidebarButtonPosX, m_nSidebarButtonPosY - m_nSidebarButtonAngle,
		m_nSidebarButtonPosX, m_nSidebarButtonPosY,
		m_nSidebarButtonPosX + m_nSidebarButtonWidth, m_nSidebarButtonPosY,
		sidebarColor );

	int nButtonBottomY = m_nSidebarButtonPosY + m_nSidebarButtonHeight;
	pViewport->Draw2DTriangleFilled(
		m_nSidebarButtonPosX, nButtonBottomY,
		m_nSidebarButtonPosX, nButtonBottomY + m_nSidebarButtonAngle,
		m_nSidebarButtonPosX + m_nSidebarButtonWidth, nButtonBottomY,
		sidebarColor );

	int nCurrentSidebarButtonX = (int)( (float)( m_nSidebarTabX + m_nSidebarTabWidth ) + m_flCurPaletteWidth );
	if ( m_bPaletteVisible )
	{
		nCurrentSidebarButtonX += m_nSidebarButtonWidth;
	}

	pViewport->Draw2DQuadFilled( nCurrentSidebarButtonX, m_nSidebarButtonPosY, m_nSidebarButtonWidth, m_nSidebarButtonHeight, sidebarColor );

	int nLineStartY = m_nSidebarButtonPosY + ( m_nSidebarButtonHeight / 2 ) - 15;
	int nLineEndY = nLineStartY + 30;
	int nNumLines = ( m_nSidebarButtonWidth / 3 ) - 1;
	int nLineX = nCurrentSidebarButtonX + ( m_nSidebarButtonWidth / 2 ) - ( 3 * nNumLines / 2 );

	for ( int i = 0; i < nNumLines; ++i )
	{
		pViewport->Draw2DLine( nLineX, nLineStartY, nLineX, nLineEndY, QColor( 255, 255, 255, 255 ) );
		nLineX += 3;
	}

	if ( m_bPaletteVisible )
	{
		bool bPaletteFullyVisible = ( m_flCurPaletteWidth == (float)m_nPaletteWidth );

		pViewport->Draw2DQuadFilled( m_nSidebarButtonPosX, m_nSidebarButtonPosY, m_nSidebarButtonWidth, m_nSidebarButtonHeight, sidebarColor );

		QColor backgroundColor = m_Colors[UI_BACKGROUND_COLOR];
		backgroundColor.setAlpha( (int)( (float)backgroundColor.alpha() * m_flPaletteAlphaScale ) );
		pViewport->Draw2DQuadFilled( m_nPaletteX, m_nPaletteY, (int)m_flCurPaletteWidth, m_nPaletteHeight, backgroundColor );

		QColor shadowColor( 0, 0, 0, (int)( 81.0f * m_flPaletteAlphaScale ) );
		pViewport->Draw2DQuadFilled( m_nPaletteX, m_nPaletteY + m_nPaletteHeight, (int)( m_flCurPaletteWidth - 3.0f ), 4, shadowColor );

		QColor borderColor = m_Colors[UI_BORDER_COLOR];
		borderColor.setAlpha( (int)( (float)borderColor.alpha() * m_flPaletteAlphaScale ) );

		int nRightBorderX = (int)( (float)m_nPaletteX + m_flCurPaletteWidth );
		pViewport->Draw2DLine( m_nPaletteX, m_nPaletteY + m_nPaletteHeight, nRightBorderX, m_nPaletteY + m_nPaletteHeight, borderColor );
		pViewport->Draw2DLine( nRightBorderX, m_nPaletteY + m_nPaletteHeight, nRightBorderX, m_nPaletteY, borderColor );

		QColor gridLineColor = GRID_LINE_COLOR;
		gridLineColor.setAlpha( (int)( (float)gridLineColor.alpha() * m_flPaletteAlphaScale ) );

		int nGridVertLineStartY = m_nPaletteY + 5;
		int nGridVertLineEndY = nGridVertLineStartY + 8 * m_nButtonSize + 8;
		int nGridVertLineX = m_nButtonSize + 6;
		for ( int i = 0; i < 3; ++i )
		{
			float flDistFromRight = (float)( m_nPaletteWidth - nGridVertLineX );
			if ( m_flCurPaletteWidth > flDistFromRight )
			{
				int nCurLineX = (int)( ( (float)m_nPaletteX + m_flCurPaletteWidth ) - flDistFromRight );
				pViewport->Draw2DLine( nCurLineX, nGridVertLineStartY, nCurLineX, nGridVertLineEndY, gridLineColor );
			}
			nGridVertLineX += m_nButtonSize + 1;
		}

		if ( m_flCurPaletteWidth > 5.0f )
		{
			int nGridHorizLineStartX = m_nPaletteX;
			if ( bPaletteFullyVisible )
			{
				nGridHorizLineStartX += 5;
			}
			int nCurGridWidth = (int)( m_flCurPaletteWidth - 10.0f );
			int nGridHorizLineEndX = nGridHorizLineStartX + nCurGridWidth;
			int nGridHorizLineY = m_nPaletteY + m_nButtonSize + 6;
			for ( int i = 0; i < 7; ++i )
			{
				pViewport->Draw2DLine( nGridHorizLineStartX, nGridHorizLineY, nGridHorizLineEndX, nGridHorizLineY, gridLineColor );
				nGridHorizLineY += m_nButtonSize + 1;
			}
		}

		if ( bPaletteFullyVisible )
		{
			QColor tabInsetColor = ( m_eCurrentTab == UI_PALETTE_TAB_ITEMS ) ? PALETTE_ACTIVE_TAB_COLOR : PALETTE_INACTIVE_TAB_COLOR;
			tabInsetColor.setAlpha( (int)( (float)tabInsetColor.alpha() * m_flPaletteAlphaScale ) );
			pViewport->Draw2DQuadFilled( m_nPaletteX, m_nPaletteY - 26, 5, 26, tabInsetColor );
			pViewport->Draw2DLine( m_nPaletteX, m_nPaletteY - 26, m_nPaletteX, m_nPaletteY + m_nPaletteHeight, borderColor );
			pViewport->Draw2DLine( m_nPaletteX, m_nPaletteY - 26, m_nPaletteX + 5, m_nPaletteY - 26, borderColor );

			int nTabX = m_nPaletteX + 5;
			int nTabY = m_nPaletteY - 26;
			int nTabWidth = m_nButtonSize;
			for ( int i = 0; i < UI_PALETTE_TAB_COUNT; ++i )
			{
				QColor tabButtonColor = ( m_eCurrentTab == i ) ? PALETTE_ACTIVE_TAB_COLOR : PALETTE_INACTIVE_TAB_COLOR;
				tabButtonColor.setAlpha( (int)( (float)tabButtonColor.alpha() * m_flPaletteAlphaScale ) );

				pViewport->Draw2DQuadFilled( nTabX, nTabY, nTabWidth, 26, tabButtonColor );
				pViewport->Draw2DLine( nTabX - 1, nTabY, nTabX + nTabWidth, nTabY, borderColor );
				pViewport->Draw2DLine( nTabX + nTabWidth, nTabY, nTabX + nTabWidth, m_nPaletteY, borderColor );
				if ( m_eCurrentTab != i )
				{
					pViewport->Draw2DLine( nTabX - 1, m_nPaletteY, nTabX + nTabWidth, m_nPaletteY, borderColor );
				}

				nTabX += nTabWidth + 1;
			}

			pViewport->Draw2DLine( nTabX - 1, m_nPaletteY, m_nPaletteX + m_nPaletteWidth, m_nPaletteY, borderColor );

			if ( m_bDrawFooterNameBorder )
			{
				pViewport->Draw2DBoxOutline( m_nPaletteX + 5, m_nPaletteY + 8 * m_nButtonSize + 18, (int)( (float)m_nButtonSize * 2.5f ), 26, gridLineColor );
			}
		}
		else
		{
			pViewport->Draw2DLine( m_nPaletteX, m_nPaletteY, (int)( (float)m_nPaletteX + m_flCurPaletteWidth ), m_nPaletteY, borderColor );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Handle mouse hover over sidebar and palette items
//-----------------------------------------------------------------------------
void CEditorUIPalette::OnMouseHover( const UI_MouseState_t &mouseState )
{
	if ( g_nOpState == VWPT_PLACEITEM_CLICKLOCKED || g_nOpState == VWPT_PRESS_PIECE_LOCK )
	{
		return;
	}

	if ( IsMouseOnSidebar( mouseState.m_nX, mouseState.m_nY ) )
	{
		ShowPalette();
	}
	else
	{
		UpdateFooter( mouseState.m_nX, mouseState.m_nY );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Scale alpha of all palette buttons and labels
//-----------------------------------------------------------------------------
void CEditorUIPalette::FadePalette( float flAlphaScale )
{
	for ( int i = 0; i < m_pItemButtons.size(); ++i )
	{
		m_pItemButtons[i]->SetAlphaScale( flAlphaScale );
	}

	for ( int i = 0; i < UI_PALETTE_TAB_COUNT; ++i )
	{
		QColor color = m_pTabLabels[i]->GetTextColor();
		color.setAlpha( (int)( flAlphaScale * 255.0f ) );
		m_pTabLabels[i]->SetTextColor( color );
	}

	QColor orderNumberColor = m_pFooterOrderNumberLabel->GetTextColor();
	orderNumberColor.setAlpha( (int)( flAlphaScale * 255.0f ) );
	m_pFooterOrderNumberLabel->SetTextColor( orderNumberColor );

	m_flPaletteAlphaScale = flAlphaScale;
}

//-----------------------------------------------------------------------------
// Purpose: Hit-test against the sidebar toggle button
//-----------------------------------------------------------------------------
bool CEditorUIPalette::IsMouseOnSidebarButton( int nMouseX, int nMouseY )
{
	return ( nMouseX >= m_nSidebarButtonPosX && nMouseX <= m_nSidebarButtonPosX + m_nSidebarButtonWidth &&
			 nMouseY >= m_nSidebarButtonPosY && nMouseY <= m_nSidebarButtonPosY + m_nSidebarButtonHeight );
}

//-----------------------------------------------------------------------------
// Purpose: Hit-test against the main palette body
//-----------------------------------------------------------------------------
bool CEditorUIPalette::IsMouseOnPalette( int nMouseX, int nMouseY )
{
	return ( nMouseX >= m_nPaletteX && nMouseX <= m_nPaletteX + m_nPaletteWidth &&
			 nMouseY >= m_nPaletteY && nMouseY <= m_nPaletteY + m_nPaletteHeight );
}

//-----------------------------------------------------------------------------
// Purpose: Hit-test against the top tab buttons
//-----------------------------------------------------------------------------
bool CEditorUIPalette::IsMouseOnTabButtons( int nMouseX, int nMouseY )
{
	int nTabX = m_nPaletteX;
	int nTabY = m_nPaletteY - 26;
	return ( nMouseX >= nTabX && nMouseX <= nTabX + UI_PALETTE_TAB_COUNT * ( m_nButtonSize + 1 ) + 5 &&
			 nMouseY >= nTabY && nMouseY <= m_nPaletteY );
}

//-----------------------------------------------------------------------------
// Purpose: Cancel pending auto-hide when cursor enters palette
//-----------------------------------------------------------------------------
void CEditorUIPalette::OnMouseEnter( const UI_MouseState_t &mouseState )
{
	m_flPaletteHideTime = 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose: Schedule auto-hide when cursor leaves palette
//-----------------------------------------------------------------------------
void CEditorUIPalette::OnMouseLeave( const UI_MouseState_t &mouseState )
{
	m_flPaletteHideTime = (float)( g_flCurTime + PALETTE_HIDE_TIME );
}

//-----------------------------------------------------------------------------
// Purpose: Create or update label for a palette tab
//-----------------------------------------------------------------------------
void CEditorUIPalette::InitTab( UI_PaletteTabs_t tab, const QString &strTabName )
{
	if ( m_pTabLabels[tab] != NULL )
	{
		m_pTabLabels[tab]->SetText( strTabName, true );
	}
	else
	{
		m_pTabLabels[tab] = g_pUIManager->CreateLabel();
		m_pTabLabels[tab]->SetText( strTabName, true );
		m_pTabLabels[tab]->SetTextFont( UI_FIXED_MEDIUM_FONT );
		m_pTabLabels[tab]->SetVisible( false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Reposition tab labels and tab backing panels
//-----------------------------------------------------------------------------
void CEditorUIPalette::UpdateTabs( void )
{
	int nTabX = m_nPaletteX;
	int nTabY = m_nPaletteY - 26;
	int nTabWidth = m_nButtonSize;

	for ( int i = 0; i < UI_PALETTE_TAB_COUNT; ++i )
	{
		int nTextWidth = 0;
		int nTextHeight = 0;
		m_pTabLabels[i]->GetTextSize( nTextWidth, nTextHeight );
		m_pTabLabels[i]->SetPos( nTabX + ( nTabWidth / 2 ) - ( nTextWidth / 2 ), nTabY + 13 - ( nTextHeight / 2 ) );
		m_pTabPanels[i]->SetPos( nTabX, nTabY );
		m_pTabPanels[i]->SetSize( nTabWidth, 26 );
		nTabX += nTabWidth + 1;
	}

	m_pTabPanels[0]->SetPos( m_nSidebarButtonPosX + m_nSidebarButtonWidth, nTabY );
	m_pTabPanels[0]->SetSize( nTabWidth + 5, 26 );
}

//-----------------------------------------------------------------------------
// Purpose: Create footer labels for hovered item name, cost, and order number
//-----------------------------------------------------------------------------
void CEditorUIPalette::InitFooter( void )
{
	m_pFooterItemNameLabel = g_pUIManager->CreateLabel();
	m_pFooterItemNameLabel->SetText( "", true );
	m_pFooterItemNameLabel->SetTextFont( UI_FIXED_SMALL_FONT );
	m_pFooterItemNameLabel->SetVisible( false );

	m_pFooterItemCostLabel = g_pUIManager->CreateLabel();
	m_pFooterItemCostLabel->SetText( "AAAA-000", true );
	m_pFooterItemCostLabel->SetTextFont( UI_FIXED_TINY_FONT );
	m_pFooterItemCostLabel->SetVisible( false );

	m_pFooterOrderNumberLabel = g_pUIManager->CreateLabel();
	m_pFooterOrderNumberLabel->SetText( "$100,200", true );
	m_pFooterOrderNumberLabel->SetTextFont( UI_FIXED_TINY_FONT );
	m_pFooterOrderNumberLabel->SetVisible( false );
}

//-----------------------------------------------------------------------------
// Purpose: Show or hide footer item tooltip based on active button hover
//-----------------------------------------------------------------------------
void CEditorUIPalette::UpdateFooter( int nMouseX, int nMouseY )
{
	if ( m_pActiveItemButton != NULL &&
		 m_pActiveItemButton->IsMouseInPanel( nMouseX, nMouseY ) &&
		 m_bPaletteVisible )
	{
		m_pFooterItemNameLabel->SetVisible( true );
		m_pFooterItemCostLabel->SetVisible( false );
		m_bDrawFooterNameBorder = false;
	}
	else
	{
		m_pFooterItemNameLabel->SetVisible( false );
		m_pFooterItemCostLabel->SetVisible( false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Set the currently hovered palette item button and update footer text
//-----------------------------------------------------------------------------
void CEditorUIPalette::SetActiveItemButton( CEditorUIDraggableButton *pButton )
{
	m_pActiveItemButton = pButton;
	if ( pButton == NULL )
	{
		return;
	}

	int nItemDataIndex = -1;
	int nItemSubType = -1;
	pButton->GetIndex( nItemDataIndex, nItemSubType );

	if ( nItemDataIndex == -1 )
	{
		m_pFooterItemNameLabel->SetText( "", true );
		m_pFooterItemCostLabel->SetText( "", true );
	}
	else
	{
		const CEditorItemFactory::ItemData &data = g_ItemManager.GetItemDataFromIndex( nItemDataIndex );
		m_pFooterItemNameLabel->SetText( data.m_SubTypes[nItemSubType].m_strToolTip, true );

		int nItemCost = GetNewItemCost( nItemDataIndex );
		m_pFooterItemCostLabel->SetText( QString( "$" ) + QString::number( nItemCost ), true );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Compute display cost for an item index
//-----------------------------------------------------------------------------
int CEditorUIPalette::GetNewItemCost( int nItemIndex )
{
	return 84353 * ( nItemIndex + 1 );
}

//-----------------------------------------------------------------------------
// Purpose: Generate sequential order number text for the palette footer
//-----------------------------------------------------------------------------
void CEditorUIPalette::UpdateOrderNumber( QString &strOrderNumber )
{
	int nNumberPart = ++m_uiCurrentOrderNumber % 1000;
	QString strNumberPart = QString::number( nNumberPart );
	int nNumberPartDiff = 3 - strNumberPart.length();
	for ( int i = 0; i < nNumberPartDiff; ++i )
	{
		strNumberPart = QString( "0" ) + strNumberPart;
	}

	QString strTextPart( "AAAA" );
	strOrderNumber = QString( "order no: " ) + strTextPart + "-" + strNumberPart;
}

//-----------------------------------------------------------------------------
// Purpose: Hide palette if user clicks outside sidebar, body, and tabs
//-----------------------------------------------------------------------------
void CEditorUIPalette::OnMousePressed( int nMouseX, int nMouseY, UI_MouseButtons eButton )
{
	if ( !IsMouseOnSidebar( nMouseX, nMouseY ) &&
		 !IsMouseOnPalette( nMouseX, nMouseY ) &&
		 !IsMouseOnTabButtons( nMouseX, nMouseY ) )
	{
		HidePalette( false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Palette geometry and visibility accessors
//-----------------------------------------------------------------------------
int CEditorUIPalette::GetTopYPos( void ) const
{
	return m_nSidebarTabY - m_nSidebarTabAngle;
}

int CEditorUIPalette::GetBottomYPos( void ) const
{
	return m_nSidebarTabY + m_nSidebarTabHeight + m_nSidebarTabAngle;
}

bool CEditorUIPalette::IsPaletteVisible( void )
{
	return m_bPaletteVisible;
}

bool CEditorUIPalette::IsMouseOnSidebar( int nMouseX, int nMouseY )
{
	return IsPointInQuad(
		m_nSidebarTabX,
		m_nSidebarTabY - m_nSidebarTabAngle,
		m_nSidebarTabWidth + m_nSidebarButtonWidth,
		m_nSidebarTabHeight + 2 * m_nSidebarTabAngle,
		nMouseX,
		nMouseY );
}

//-----------------------------------------------------------------------------
// Purpose: Per-frame slide animation and auto-hide update
//-----------------------------------------------------------------------------
void CEditorUIPalette::FrameUpdate( void )
{
	if ( m_nSlideDir != 0 )
	{
		CalculateCurrentPaletteWidth();

		if ( m_nSlideDir == 1 )
		{
			int nMouseX = 0;
			int nMouseY = 0;
			g_pUIManager->GetMousePos( nMouseX, nMouseY );
			bool bMouseInPalette = IsMouseOnPalette( nMouseX, nMouseY );

			if ( g_flCurTime >= m_flSlideFinishTime || bMouseInPalette )
			{
				m_nSlideDir = 0;
				m_flCurPaletteWidth = (float)m_nPaletteWidth;
				for ( int i = 0; i < UI_PALETTE_TAB_COUNT; ++i )
				{
					m_pTabLabels[i]->SetVisible( true );
					m_pTabPanels[i]->SetEnabled( true );
				}
			}
		}
		else if ( m_nSlideDir == -1 && g_flCurTime >= m_flSlideFinishTime )
		{
			m_bPaletteVisible = false;
			m_nSlideDir = 0;
			m_flCurPaletteWidth = 0.0f;
			for ( int i = 0; i < m_pItemButtons.size(); ++i )
			{
				m_pItemButtons[i]->SetEnabled( false );
			}
		}
	}

	if ( m_flPaletteHideTime != 0.0f && g_flCurTime > m_flPaletteHideTime )
	{
		HidePalette( true );
		m_flPaletteHideTime = 0.0f;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Palette width/position/state queries
//-----------------------------------------------------------------------------
int CEditorUIPalette::GetPaletteXPos( void )
{
	return m_nPaletteX;
}

int CEditorUIPalette::GetPaletteWidth( void )
{
	return m_nPaletteWidth;
}

float CEditorUIPalette::GetCurrentPaletteWidth( void )
{
	return m_flCurPaletteWidth;
}

bool CEditorUIPalette::IsSliding( void )
{
	return ( m_flCurPaletteWidth != (float)m_nPaletteWidth ) || ( m_flCurPaletteWidth == 0.0f );
}

//-----------------------------------------------------------------------------
// Purpose: Cubic ease-out interpolation
//-----------------------------------------------------------------------------
float EaseOutCubic( float t, float b, float c, float d )
{
	t = ( t / d ) - 1.0f;
	return c * ( t * t * t + 1.0f ) + b;
}

//-----------------------------------------------------------------------------
// Purpose: Compute animated palette width along slide curve
//-----------------------------------------------------------------------------
void CEditorUIPalette::CalculateCurrentPaletteWidth( void )
{
	float flScale = 1.0f - (float)( ( m_flSlideFinishTime - g_flCurTime ) / m_flSlideTotalTime );
	flScale = clamp( flScale, 0.0f, 1.0f );

	float flSplineScale = EaseOutCubic( flScale, 0.0f, 1.0f, 1.0f );

	if ( m_nSlideDir == 1 )
	{
		m_flCurPaletteWidth = ( (float)m_nPaletteWidth * flSplineScale ) + 0.5f;
	}
	else if ( m_nSlideDir == -1 )
	{
		m_flCurPaletteWidth = ( (float)m_nPaletteWidth - ( (float)m_nPaletteWidth * flSplineScale ) ) - 0.5f;
	}

	m_flCurPaletteWidth = clamp( m_flCurPaletteWidth, 0.0f, (float)m_nPaletteWidth );
}

//-----------------------------------------------------------------------------
// Purpose: Check whether the mouse is inside the active palette area
//-----------------------------------------------------------------------------
bool CEditorUIPalette::IsMouseInActivePalette( int nMouseX, int nMouseY )
{
	if ( m_bPaletteVisible )
	{
		return IsPointInQuad( 0, m_nSidebarButtonPosY, m_nWidth, m_nPaletteHeight, nMouseX, nMouseY );
	}
	else
	{
		return IsMouseOnSidebar( nMouseX, nMouseY );
	}
}
