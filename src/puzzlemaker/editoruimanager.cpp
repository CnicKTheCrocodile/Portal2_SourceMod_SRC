//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: Central manager for all Portal 2 Puzzle Maker editor UI controls
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruimanager.h"
#include "actionfactory.h"
#include "actions.h"
#include "datamodel.h"
#include "editoritembase.h"
#include "editoritemconnection.h"
#include "editoritemfactory.h"
#include "editoruibordercontrols.h"
#include "editoruibudgetbar.h"
#include "editoruicallbacks.h"
#include "editoruicheckbox.h"
#include "editoruiconnectionview.h"
#include "editoruidraggablebutton.h"
#include "editoruilabel.h"
#include "editoruimainmenu.h"
#include "editoruimenu.h"
#include "editoruipalette.h"
#include "editoruipanel.h"
#include "editoruipushbutton.h"
#include "editoruisubmenu.h"
#include "editoruisubmenuitem.h"
#include "editoruitimeritem.h"
#include "editoruitoolbar.h"
#include "keybindings.h"
#include "mainwindow.h"
#include "utils.h"
#include "viewcolors.h"
#include "viewport.h"

CEditorUIManager *g_pUIManager = NULL;

static const float BORDER_FADE_TIME = 0.2f;

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEditorUIManager::CEditorUIManager( void )
	: m_pContextMenu( NULL )
	, m_nMouseX( 0 )
	, m_nMouseY( 0 )
	, m_bMouseOverUI( false )
	, m_bMousePosChanged( false )
	, m_pFocusPanel( NULL )
	, m_pMainMenu( NULL )
	, m_pPalette( NULL )
	, m_pConnectionView( NULL )
	, m_pBorderControls( NULL )
	, m_pToolbar( NULL )
	, m_flBorderAlphaScale( 0.0f )
	, m_flBorderFadeEndTime( 0.0f )
	, m_bBorderFadingIn( false )
	, m_OldViewState( VIEW_READY )
	, m_pBudgetBar( NULL )
	, m_nViewportWidth( 0 )
	, m_nViewportHeight( 0 )
	, m_TBeamConnectionType( CONNECTION_STANDARD )
	, m_bTBeamConnectionDialogOpen( false )
	, m_pTBeamConnectionSender( NULL )
	, m_pTBeamConnectionReceiver( NULL )
{
	for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
	{
		m_pTopMenus[i] = NULL;
	}

	SetUpItemPropertyContextMenuStrings();
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEditorUIManager::~CEditorUIManager( void )
{
	if ( m_pMainMenu != NULL )
	{
		delete m_pMainMenu;
	}

	if ( m_pPalette != NULL )
	{
		delete m_pPalette;
	}

	if ( m_pContextMenu != NULL )
	{
		m_pContextMenu->Clear();
		delete m_pContextMenu;
	}

	for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
	{
		if ( m_pTopMenus[i] != NULL )
		{
			m_pTopMenus[i]->Clear();
			delete m_pTopMenus[i];
		}
	}

	for ( int i = 0; i < m_pUIPanels.size(); ++i )
	{
		if ( m_pUIPanels[i] != m_pMainMenu && m_pUIPanels[i] != m_pPalette )
		{
			delete m_pUIPanels[i];
		}
	}
	m_pUIPanels.clear();

	for ( int i = 0; i < m_pUILabels.size(); ++i )
	{
		if ( m_pUILabels[i] != NULL )
		{
			delete m_pUILabels[i];
		}
	}
	m_pUILabels.clear();

	for ( int i = 0; i < ITEM_PROPERTY_COUNT; ++i )
	{
		if ( m_pvItemPropertyFlyOutStrings[i] != NULL )
		{
			delete m_pvItemPropertyFlyOutStrings[i];
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Create all editor UI controls, precache textures, and perform initial layout
//-----------------------------------------------------------------------------
void CEditorUIManager::Initialize( int nViewportWidth, int nViewportHeight )
{
	CQP2EditorViewport *pViewport = GetViewport();
	m_nViewportWidth = nViewportWidth;
	m_nViewportHeight = nViewportHeight;

	m_pMainMenu = new CEditorUIMainMenu();
	m_pUIPanels.push_back( m_pMainMenu );

	m_pPalette = new CEditorUIPalette();
	m_pUIPanels.push_back( m_pPalette );

	m_pToolbar = new CEditorUIToolbar();
	m_pUIPanels.push_back( m_pToolbar );

	m_pConnectionView = new CEditorUIConnectionView();
	m_pUIPanels.push_back( m_pConnectionView );

	m_pBorderControls = new CEditorUIBorderControls();
	m_pUIPanels.push_back( m_pBorderControls );

	m_pBudgetBar = new CEditorUIBudgetBar();
	m_pUIPanels.push_back( m_pBudgetBar );

	m_pContextMenu = new CEditorUIMenu();
	m_pContextMenu->Clear();
	m_pContextMenu->SetVisible( false );
	AddMenu( m_pContextMenu );

	for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
	{
		m_pTopMenus[i] = new CEditorUIMenu();
		m_pTopMenus[i]->Clear();
		m_pTopMenus[i]->SetVisible( false );
		AddMenu( m_pTopMenus[i] );
	}

	m_uiUndoArrowTexture = pViewport->LoadOpenGLTexture( "palette/undo_arrow.png" );
	m_uiRedoArrowTexture = pViewport->LoadOpenGLTexture( "palette/redo_arrow.png" );
	m_uiCheckedTexture = pViewport->LoadOpenGLTexture( "palette/checkbox_checked.png" );
	m_uiUncheckedTexture = pViewport->LoadOpenGLTexture( "palette/checkbox_unchecked.png" );
	m_uiPartialTexture = pViewport->LoadOpenGLTexture( "palette/checkbox_partial.png" );
	m_uiMenuItemCheckMarkTexture = pViewport->LoadOpenGLTexture( "palette/menu_item_checkmark.png" );
	m_uiExtrudeTexture = pViewport->LoadOpenGLTexture( "palette/extrude_icon.png" );
	m_uiCarveTexture = pViewport->LoadOpenGLTexture( "palette/carve_icon.png" );

	pViewport->LoadOpenGLTexture( "palette/timer_button_up.png" );
	pViewport->LoadOpenGLTexture( "palette/timer_button_down.png" );
	pViewport->LoadOpenGLTexture( "palette/flyout_menu_icon.png" );
	pViewport->LoadOpenGLTexture( "palette/menu_item_radiobutton_unselected.png" );
	pViewport->LoadOpenGLTexture( "palette/item_error_icon.png" );
	pViewport->LoadOpenGLTexture( "palette/lcd_start.png" );
	pViewport->LoadOpenGLTexture( "palette/lcdnoreset.png" );
	pViewport->LoadOpenGLTexture( "palette/lcdtimer.png" );
	pViewport->LoadOpenGLTexture( "palette/lcd_null.png" );

	QString strDigitBaseName( "palette/lcd000" );
	for ( int i = 0; i < 10; ++i )
	{
		QString strCurDigitName = strDigitBaseName + QString::number( i ) + ".png";
		pViewport->LoadOpenGLTexture( strCurDigitName );
	}

	for ( int i = 0; i < m_pUIPanels.size(); ++i )
	{
		m_pUIPanels[i]->LoadResources();
	}

	Resize( nViewportWidth, nViewportHeight );
}

//-----------------------------------------------------------------------------
// Purpose: Resize all labels, panels, and menus to match new viewport dimensions
//-----------------------------------------------------------------------------
void CEditorUIManager::Resize( int nViewportWidth, int nViewportHeight )
{
	m_nViewportWidth = nViewportWidth;
	m_nViewportHeight = nViewportHeight;

	for ( int i = 0; i < m_pUILabels.size(); ++i )
	{
		m_pUILabels[i]->UpdateSize();
	}

	for ( int i = 0; i < m_pUIPanels.size(); ++i )
	{
		m_pUIPanels[i]->UpdateSize( nViewportWidth, nViewportHeight );
	}

	m_pContextMenu->UpdateSize( nViewportWidth, nViewportHeight );

	for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
	{
		m_pTopMenus[i]->UpdateSize( nViewportWidth, nViewportHeight );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Hide or show the item palette
//-----------------------------------------------------------------------------
void CEditorUIManager::HidePalette( void )
{
	m_pPalette->HidePalette( false );
	if ( m_pFocusPanel != NULL && !m_pFocusPanel->GetEnabled() )
	{
		SetFocusPanel( NULL );
	}
}

void CEditorUIManager::ShowPalette( void )
{
	m_pPalette->ShowPalette();
}

//-----------------------------------------------------------------------------
// Purpose: Mouse event routing
//-----------------------------------------------------------------------------
bool CEditorUIManager::MouseMoveEvent( const UI_MouseState_t &mouseState )
{
	if ( m_nMouseX != mouseState.m_nX || m_nMouseY != mouseState.m_nY )
	{
		m_bMousePosChanged = true;
	}

	m_nMouseX = mouseState.m_nX;
	m_nMouseY = mouseState.m_nY;

	return UpdateMouse( mouseState );
}

bool CEditorUIManager::MousePressEvent( const UI_MouseState_t &mouseState )
{
	for ( int i = 0; i < m_menus.size(); ++i )
	{
		if ( m_menus[i]->GetVisible() && !m_menus[i]->IsMouseInPanel( mouseState.m_nX, mouseState.m_nY ) )
		{
			m_menus[i]->Disable();
			if ( m_menus[i] == m_pContextMenu )
			{
				DisableContextMenu();
			}
		}
	}

	if ( !m_pPalette->IsMouseInActivePalette( mouseState.m_nX, mouseState.m_nY ) )
	{
		m_pPalette->HidePalette( true );
	}

	return UpdateMouse( mouseState );
}

void CEditorUIManager::MouseReleaseEvent( const UI_MouseState_t &mouseState )
{
	UpdateMouse( mouseState );
}

void CEditorUIManager::UpdateMousePos( int nMouseX, int nMouseY )
{
	m_nMouseX = nMouseX;
	m_nMouseY = nMouseY;
}

bool CEditorUIManager::IsMouseOverUI( void ) const
{
	return m_bMouseOverUI;
}

//-----------------------------------------------------------------------------
// Purpose: Per-frame UI update
//-----------------------------------------------------------------------------
void CEditorUIManager::Update( void )
{
	if ( m_bMousePosChanged )
	{
		m_bMouseOverUI = false;

		for ( int i = 0; i < m_pUIPanels.size(); ++i )
		{
			if ( m_pUIPanels[i]->GetEnabled() &&
				 m_pUIPanels[i]->CanHaveFocus() &&
				 m_pUIPanels[i]->IsMouseInPanel( m_nMouseX, m_nMouseY ) )
			{
				m_bMouseOverUI = true;
				break;
			}
		}

		for ( int i = 0; i < m_menus.size(); ++i )
		{
			if ( m_menus[i]->GetVisible() && m_menus[i]->IsMouseInPanel( m_nMouseX, m_nMouseY ) )
			{
				m_bMouseOverUI = true;
				break;
			}
		}
	}

	for ( int i = 0; i < m_pUIPanels.size(); ++i )
	{
		if ( m_pUIPanels[i]->GetVisible() )
		{
			m_pUIPanels[i]->FrameUpdate();
		}
	}

	for ( int i = 0; i < m_menus.size(); ++i )
	{
		if ( m_menus[i]->GetVisible() )
		{
			m_menus[i]->FrameUpdate();
		}
	}

	UpdateBorderAlphaScale();
}

//-----------------------------------------------------------------------------
// Purpose: Dispatch mouse state to active menu or UI panels
//-----------------------------------------------------------------------------
bool CEditorUIManager::UpdateMouse( const UI_MouseState_t &mouseState )
{
	bool bMenuVisible = false;
	for ( int i = 0; i < m_menus.size(); ++i )
	{
		if ( m_menus[i]->GetVisible() )
		{
			m_menus[i]->UpdateMouse( mouseState );
			bMenuVisible = true;
			break;
		}
	}

	if ( !bMenuVisible )
	{
		for ( int i = 0; i < m_pUIPanels.size(); ++i )
		{
			m_pUIPanels[i]->UpdateMouse( mouseState );
		}
	}

	m_PrevMouseState = mouseState;
	return ( m_pFocusPanel != NULL );
}

//-----------------------------------------------------------------------------
// Purpose: Render all UI panels, active menus, and standalone labels
//-----------------------------------------------------------------------------
void CEditorUIManager::Render( void )
{
	m_TextData.clear();

	for ( int i = 0; i < m_pUIPanels.size(); ++i )
	{
		m_pUIPanels[i]->Render();
	}

	for ( int i = 0; i < m_menus.size(); ++i )
	{
		m_menus[i]->Render();
	}

	for ( int i = 0; i < m_pUILabels.size(); ++i )
	{
		m_pUILabels[i]->Render();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Top menu management
//-----------------------------------------------------------------------------
void CEditorUIManager::ShowTopMenu( UITopMenus_t topMenuType )
{
	if ( m_pTopMenus[topMenuType]->GetVisible() )
	{
		return;
	}

	for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
	{
		m_pTopMenus[i]->Clear();
		m_pTopMenus[i]->SetVisible( false );
	}

	switch ( topMenuType )
	{
	case UI_FILE_MENU:
		ShowFileMenu();
		break;
	case UI_EDIT_MENU:
		ShowEditMenu();
		break;
	case UI_HELP_MENU:
		ShowHelpMenu();
		break;
	default:
		break;
	}
}

void CEditorUIManager::HideTopMenus( void )
{
	for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
	{
		m_pTopMenus[i]->Clear();
	}
}

bool CEditorUIManager::IsTopMenuVisible( UITopMenus_t topMenuType )
{
	return m_pTopMenus[topMenuType]->GetVisible();
}

bool CEditorUIManager::IsAnyTopMenuVisible( void )
{
	for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
	{
		if ( m_pTopMenus[i]->GetVisible() )
		{
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Construct and show the File top menu
//-----------------------------------------------------------------------------
void CEditorUIManager::ShowFileMenu( void )
{
	m_pTopMenus[UI_FILE_MENU]->Clear();

	CEditorUISubMenu *pSubMenu = new CEditorUISubMenu( "#PORTAL2_PuzzleEditor_MainMenu_FileMenu_Title" );

	CEditorUISubMenuItem *pNewChamber = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_MainMenu_NewChamber", pSubMenu );
	pNewChamber->SetShortcut( KEYACTION_FILE_NEW );
	pNewChamber->SetCallback( UI_MOUSE_CLICKED, NewChamberMenuItemCallback );
	pSubMenu->AddItem( pNewChamber );

	CEditorUISubMenuItem *pOpenChamber = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_MainMenu_OpenChamber", pSubMenu );
	pOpenChamber->SetShortcut( KEYACTION_FILE_OPEN );
	pOpenChamber->SetCallback( UI_MOUSE_CLICKED, OpenChamberMenuItemCallback );
	pSubMenu->AddItem( pOpenChamber );

	QDir dir( ( PUZZLE_PATH + GetMainWindow()->GetPuzzleInfo().m_strSteamIDPath.Get() ).Get() );
	QStringList stringList;
	stringList.push_back( "/*.p2c" );
	if ( dir.entryInfoList( stringList ).isEmpty() )
	{
		pOpenChamber->SetGreyedOut( true );
	}

	CEditorUISubMenuItem *pSave = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_MainMenu_Save", pSubMenu );
	pSave->SetShortcut( KEYACTION_FILE_SAVE );
	pSave->SetCallback( UI_MOUSE_CLICKED, SaveMenuItemCallback );
	pSubMenu->AddItem( pSave );

	CEditorUISubMenuItem *pSaveAs = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_MainMenu_SaveAs", pSubMenu );
	pSaveAs->SetShortcut( KEYACTION_FILE_SAVE_AS );
	pSaveAs->SetCallback( UI_MOUSE_CLICKED, SaveAsMenuItemCallback );
	pSubMenu->AddItem( pSaveAs );

	CEditorUISubMenuItem *pCoopSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_ContextMenu_coop_puzzle", pSubMenu );
	pCoopSubMenuItem->SetCallback( UI_MOUSE_CLICKED, CoopMenuItemCallback );

	CEditorUICheckBox *pCheckBox = new CEditorUICheckBox( m_uiCheckedTexture, m_uiPartialTexture, m_uiUncheckedTexture );
	pCheckBox->SetCheckBoxState( GetMainWindow()->IsCoop() ? CHECKBOX_CHECKED : CHECKBOX_UNCHECKED );
	pCoopSubMenuItem->SetCheckBox( pCheckBox );
	pSubMenu->AddItem( pCoopSubMenuItem );

	pSubMenu->AddSeparator();

	CEditorUISubMenuItem *pGameView = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_MainMenu_Game_View", pSubMenu );
	pGameView->SetShortcut( KEYACTION_GAME_VIEW );
	pGameView->SetCallback( UI_MOUSE_CLICKED, GameViewButtonCallback );
	pSubMenu->AddItem( pGameView );

	CEditorUISubMenuItem *pRebuild = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_MainMenu_Rebuild_Button", pSubMenu );
	pRebuild->SetShortcut( KEYACTION_PREVIEW );
	pRebuild->SetCallback( UI_MOUSE_CLICKED, PreviewMenuItemCallback );
	pSubMenu->AddItem( pRebuild );

	CEditorUISubMenuItem *pPublish = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_MainMenu_Publish", pSubMenu );
	pPublish->SetCallback( UI_MOUSE_CLICKED, PublishMenuItemCallback );
	pSubMenu->AddItem( pPublish );

	pSubMenu->AddSeparator();

	CEditorUISubMenuItem *pExit = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_MainMenu_Exit_Button", pSubMenu );
	pExit->SetShortcut( KEYACTION_QUIT );
	pExit->SetCallback( UI_MOUSE_CLICKED, ExitButtonCallback );
	pSubMenu->AddItem( pExit );

	m_pTopMenus[UI_FILE_MENU]->AddSubMenu( pSubMenu );
	m_pTopMenus[UI_FILE_MENU]->Enable(
		m_pMainMenu->GetTopMenuXPos( UI_FILE_MENU ),
		m_pMainMenu->GetTopMenuYPos() - 1,
		m_nViewportWidth,
		m_nViewportHeight );
}

//-----------------------------------------------------------------------------
// Purpose: Construct and show the Edit top menu
//-----------------------------------------------------------------------------
void CEditorUIManager::ShowEditMenu( void )
{
	m_pTopMenus[UI_EDIT_MENU]->Clear();

	CEditorUISubMenu *pSubMenu = new CEditorUISubMenu( "#PORTAL2_PuzzleEditor_MainMenu_EditMenu_Title" );

	CEditorUISubMenuItem *pUndoSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_MainMenu_Undo_Button", pSubMenu );
	pUndoSubMenuItem->SetShortcut( KEYACTION_UNDO );
	pUndoSubMenuItem->SetCallback( UI_MOUSE_CLICKED, UndoButtonCallback );

	CEditorUIPushButton *pUndoButton = new CEditorUIPushButton();
	pUndoButton->SetTexture( m_uiUndoArrowTexture );
	pUndoButton->SetCallback( UI_MOUSE_CLICKED, UndoButtonCallback );
	pUndoButton->SetColor( UI_NORMAL_COLOR, QColor( 210, 210, 210, 255 ) );
	pUndoButton->SetColor( UI_MOUSE_HOVER_COLOR, QColor( 230, 230, 230, 255 ) );
	pUndoButton->SetColor( UI_MOUSE_DOWN_COLOR, QColor( 255, 255, 255, 255 ) );
	pUndoButton->PlayClickSound( true );
	pUndoSubMenuItem->SetButton( pUndoButton );
	pSubMenu->AddItem( pUndoSubMenuItem );

	CEditorUISubMenuItem *pRedoSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_MainMenu_Redo_Button", pSubMenu );
	pRedoSubMenuItem->SetShortcut( KEYACTION_REDO );
	pRedoSubMenuItem->SetCallback( UI_MOUSE_CLICKED, RedoButtonCallback );

	CEditorUIPushButton *pRedoButton = new CEditorUIPushButton();
	pRedoButton->SetTexture( m_uiRedoArrowTexture );
	pRedoButton->SetCallback( UI_MOUSE_CLICKED, RedoButtonCallback );
	pRedoButton->SetColor( UI_NORMAL_COLOR, QColor( 210, 210, 210, 255 ) );
	pRedoButton->SetColor( UI_MOUSE_HOVER_COLOR, QColor( 230, 230, 230, 255 ) );
	pRedoButton->SetColor( UI_MOUSE_DOWN_COLOR, QColor( 255, 255, 255, 255 ) );
	pRedoButton->PlayClickSound( true );
	pRedoSubMenuItem->SetButton( pRedoButton );
	pSubMenu->AddItem( pRedoSubMenuItem );

	pSubMenu->AddSeparator();

	CEditorUISubMenuItem *pSelectAllSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_ContextMenu_select_all", pSubMenu );
	pSelectAllSubMenuItem->SetShortcut( KEYACTION_SELECT_ALL );
	pSelectAllSubMenuItem->SetCallback( UI_MOUSE_CLICKED, SelectAllMenuItemCallback );
	pSubMenu->AddItem( pSelectAllSubMenuItem );

	m_pTopMenus[UI_EDIT_MENU]->AddSubMenu( pSubMenu );
	m_pTopMenus[UI_EDIT_MENU]->Enable(
		m_pMainMenu->GetTopMenuXPos( UI_EDIT_MENU ),
		m_pMainMenu->GetTopMenuYPos() - 1,
		m_nViewportWidth,
		m_nViewportHeight );
}

//-----------------------------------------------------------------------------
// Purpose: Construct and show the Help top menu
//-----------------------------------------------------------------------------
void CEditorUIManager::ShowHelpMenu( void )
{
	m_pTopMenus[UI_HELP_MENU]->Clear();

	CEditorUISubMenu *pSubMenu = new CEditorUISubMenu( "#PORTAL2_PuzzleEditor_MainMenu_HelpMenu_Title" );

	CEditorUISubMenuItem *pHomeSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_HelpMenu_Home", pSubMenu );
	pHomeSubMenuItem->SetCallback( UI_MOUSE_CLICKED, PuzzlemakerHomeItemCallback );
	pSubMenu->AddItem( pHomeSubMenuItem );

	pSubMenu->AddSeparator();

	CEditorUISubMenuItem *pHintsSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_HelpMenu_Hints", pSubMenu );
	pHintsSubMenuItem->SetCallback( UI_MOUSE_CLICKED, HintMenuItemCallback );
	pSubMenu->AddItem( pHintsSubMenuItem );

	CEditorUISubMenuItem *pKeysSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_HelpMenu_Keys", pSubMenu );
	pKeysSubMenuItem->SetCallback( UI_MOUSE_CLICKED, KeysMenuItemCallback );
	pSubMenu->AddItem( pKeysSubMenuItem );

	CEditorUISubMenuItem *pWikiSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_HelpMenu_Wiki", pSubMenu );
	pWikiSubMenuItem->SetCallback( UI_MOUSE_CLICKED, WikiMenuItemCallback );
	pSubMenu->AddItem( pWikiSubMenuItem );

	m_pTopMenus[UI_HELP_MENU]->AddSubMenu( pSubMenu );
	m_pTopMenus[UI_HELP_MENU]->Enable(
		m_pMainMenu->GetTopMenuXPos( UI_HELP_MENU ),
		m_pMainMenu->GetTopMenuYPos() - 1,
		m_nViewportWidth,
		m_nViewportHeight );
}

//-----------------------------------------------------------------------------
// Purpose: Build and display the right-click context menu for background, item, or surface
//-----------------------------------------------------------------------------
void CEditorUIManager::ShowContextMenu( CEditorItemBase *pSelectedItem, bool bShowBackgroundMenu )
{
	bool bShowContextMenu = true;
	if ( IsAnyTopMenuVisible() )
	{
		for ( int i = 0; i < UI_TOP_MENU_COUNT; ++i )
		{
			if ( m_pTopMenus[i]->GetVisible() && m_pTopMenus[i]->IsMouseInPanel( m_nMouseX, m_nMouseY ) )
			{
				bShowContextMenu = false;
			}
		}
	}
	else if ( m_pPalette->IsPaletteVisible() && m_pPalette->IsMouseOnPalette( m_nMouseX, m_nMouseY ) )
	{
		bShowContextMenu = false;
	}

	if ( !bShowContextMenu )
	{
		return;
	}

	m_pContextMenu->Clear();

	bool bCaratInChamber = g_TestChamber.IsBoxInBound( g_TestChamber.m_carat.GetMins(), g_TestChamber.m_carat.GetMaxs() );
	int nItemCount = ( pSelectedItem != NULL ) ? 1 : g_TestChamber.SelectionItemCount();

	if ( ( !bCaratInChamber && nItemCount == 0 ) || bShowBackgroundMenu )
	{
		CEditorUISubMenu *pBackgroundSubMenu = CreateBackgroundSubMenu();
		m_pContextMenu->AddSubMenu( pBackgroundSubMenu );
	}
	else
	{
		if ( pSelectedItem != NULL )
		{
			pSelectedItem->SetAnimation( ANIM_EDITING_ACTIVATE );
			pSelectedItem->EmitSound( SOUND_EDITING_ACTIVATE );

			CEditorUISubMenu *pItemSubMenu = CreateItemSubMenu( 1, pSelectedItem );
			pItemSubMenu->SetCallback( UI_SUB_MENU_HIDE, ItemSubMenuDisabled );
			m_pContextMenu->AddSubMenu( pItemSubMenu );
		}
		else
		{
			int nSelectionItemCount = g_TestChamber.SelectionItemCount();
			if ( nSelectionItemCount != 0 )
			{
				CEditorUISubMenu *pItemSubMenu = CreateItemSubMenu( nSelectionItemCount, NULL );
				pItemSubMenu->SetCallback( UI_SUB_MENU_HIDE, ItemSubMenuDisabled );
				m_pContextMenu->AddSubMenu( pItemSubMenu );
			}
		}

		CEditorUISubMenu *pSurfaceSubMenu = CreateSurfaceSubMenu();
		m_pContextMenu->AddSubMenu( pSurfaceSubMenu );
	}

	m_pContextMenu->Enable( m_nMouseX, m_nMouseY, m_nViewportWidth, m_nViewportHeight );
}

//-----------------------------------------------------------------------------
// Purpose: Dismiss the context menu and commit any pending tractor beam dialog
//-----------------------------------------------------------------------------
void CEditorUIManager::DisableContextMenu( void )
{
	m_pContextMenu->Clear();
	if ( m_bTBeamConnectionDialogOpen )
	{
		CommitTBeamConnection();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Close all open menus and report whether any menu was visible
//-----------------------------------------------------------------------------
bool CEditorUIManager::DisableMenus( void )
{
	bool bMenuVisible = false;
	for ( int i = 0; i < m_menus.size(); ++i )
	{
		if ( m_menus[i]->GetVisible() )
		{
			bMenuVisible = true;
		}
		m_menus[i]->MarkForClose();
	}

	if ( m_bTBeamConnectionDialogOpen )
	{
		CommitTBeamConnection();
	}

	return bMenuVisible;
}

//-----------------------------------------------------------------------------
// Purpose: Text queue and font accessors
//-----------------------------------------------------------------------------
const QVector< TextRenderData_t > &CEditorUIManager::GetTextData( void )
{
	return m_TextData;
}

void CEditorUIManager::AddText( wchar_t *pwscText, int x, int y, UI_TextFont_t font, const QColor &color )
{
	TextRenderData_t textData;
	textData.pwcsText = pwscText;
	textData.x = x;
	textData.y = y;
	textData.color = color;
	textData.font = font;
	m_TextData.push_back( textData );
}

const QFont &CEditorUIManager::GetFont( UI_TextFont_t fontType )
{
	return m_Fonts[fontType];
}

void CEditorUIManager::SetFont( UI_TextFont_t fontType, const QFont &font )
{
	m_Fonts[fontType] = font;
}

//-----------------------------------------------------------------------------
// Purpose: Focus panel management
//-----------------------------------------------------------------------------
void CEditorUIManager::SetFocusPanel( CEditorUIPanel *pPanel )
{
	if ( m_pFocusPanel != NULL )
	{
		m_pFocusPanel->SetFocus( false );
	}

	m_pFocusPanel = pPanel;

	if ( pPanel != NULL )
	{
		pPanel->SetFocus( true );
	}
}

CEditorUIPanel *CEditorUIManager::GetFocusPanel( void ) const
{
	return m_pFocusPanel;
}

//-----------------------------------------------------------------------------
// Purpose: Managed UI control factory methods
//-----------------------------------------------------------------------------
CEditorUIPanel *CEditorUIManager::CreateUIPanel( void )
{
	CEditorUIPanel *pPanel = new CEditorUIPanel();
	m_pUIPanels.push_back( pPanel );
	return pPanel;
}

CEditorUIPushButton *CEditorUIManager::CreateUIPushButton( void )
{
	CEditorUIPushButton *pPushButton = new CEditorUIPushButton();
	m_pUIPanels.push_back( pPushButton );
	return pPushButton;
}

CEditorUIDraggableButton *CEditorUIManager::CreateUIDraggableButton( void )
{
	CEditorUIDraggableButton *pDraggableButton = new CEditorUIDraggableButton( m_pPalette );
	m_pUIPanels.push_back( pDraggableButton );
	return pDraggableButton;
}

CEditorUICheckBox *CEditorUIManager::CreateUICheckBox( void )
{
	CEditorUICheckBox *pCheckBox = new CEditorUICheckBox( m_uiCheckedTexture, m_uiPartialTexture, m_uiUncheckedTexture );
	m_pUIPanels.push_back( pCheckBox );
	return pCheckBox;
}

CEditorUILabel *CEditorUIManager::CreateLabel( void )
{
	CEditorUILabel *pLabel = new CEditorUILabel();
	m_pUILabels.push_back( pLabel );
	return pLabel;
}

//-----------------------------------------------------------------------------
// Purpose: Apply a preset UI color scheme to a panel
//-----------------------------------------------------------------------------
void CEditorUIManager::SetPanelColors( CEditorUIPanel *pPanel, UI_ColorScheme_t colorScheme )
{
	if ( colorScheme == UI_COLOR_SCHEME_BUTTON )
	{
		pPanel->SetColor( UI_NORMAL_COLOR, QColor( 255, 255, 255, 255 ) );
		pPanel->SetColor( UI_MOUSE_HOVER_COLOR, QColor( 0, 255, 0, 255 ) );
		pPanel->SetColor( UI_MOUSE_DOWN_COLOR, QColor( 255, 255, 0, 255 ) );
		pPanel->SetColor( UI_BORDER_COLOR, QColor( 0, 0, 0, 255 ) );
		pPanel->SetColor( UI_BACKGROUND_COLOR, QColor( 0, 0, 0, 255 ) );
	}
	else if ( colorScheme == UI_COLOR_SCHEME_MENU_ITEM )
	{
		pPanel->SetColor( UI_NORMAL_COLOR, QColor( 255, 255, 255, 255 ) );
		pPanel->SetColor( UI_MOUSE_HOVER_COLOR, QColor( 140, 140, 140, 255 ) );
		pPanel->SetColor( UI_MOUSE_DOWN_COLOR, QColor( 140, 140, 140, 255 ) );
		pPanel->SetColor( UI_BORDER_COLOR, QColor( 0, 0, 0, 255 ) );
		pPanel->SetColor( UI_BACKGROUND_COLOR, QColor( 160, 160, 160, 255 ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Resolve a localization token or ASCII string into a heap wchar_t buffer
//-----------------------------------------------------------------------------
void CEditorUIManager::GetLocalizedString( const QString &strText, wchar_t **ppwcsDest, bool bLocalize )
{
	wchar_t *str = bLocalize ? g_PuzzleMaker.FindLocalizedString( strText.Get() ) : NULL;
	if ( str != NULL )
	{
		int nLen = V_wcslen( str );
		int nSize = ( nLen + 1 ) * sizeof( wchar_t );
		*ppwcsDest = new wchar_t[nLen + 1];
		V_wcsncpy( *ppwcsDest, str, nSize );
	}
	else
	{
		int nLen = V_strlen( strText.Get() ) + 1;
		int nSize = nLen * sizeof( wchar_t );
		*ppwcsDest = new wchar_t[nLen];
		V_strtowcs( strText.Get(), nLen, *ppwcsDest, nSize );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Unused Qt initialization stubs (fonts and strings use VGUI)
//-----------------------------------------------------------------------------
void CEditorUIManager::InitQtFonts( int nViewportWidth, int nViewportHeight )
{
}

void CEditorUIManager::InitLocalizedStrings( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: Create the background (chamber) context submenu
//-----------------------------------------------------------------------------
CEditorUISubMenu *CEditorUIManager::CreateBackgroundSubMenu( void )
{
	CEditorUISubMenu *pSubMenu = new CEditorUISubMenu( "#PORTAL2_PuzzleEditor_ContextMenu_chamber" );

	CEditorUISubMenuItem *pUndoSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_ContextMenu_undo", pSubMenu );
	pUndoSubMenuItem->SetShortcut( KEYACTION_UNDO );
	pUndoSubMenuItem->SetCallback( UI_MOUSE_CLICKED, UndoButtonCallback );

	CEditorUIPushButton *pUndoButton = new CEditorUIPushButton();
	pUndoButton->SetTexture( m_uiUndoArrowTexture );
	pUndoButton->SetCallback( UI_MOUSE_CLICKED, UndoButtonCallback );
	pUndoButton->SetColor( UI_NORMAL_COLOR, QColor( 210, 210, 210, 255 ) );
	pUndoButton->SetColor( UI_MOUSE_HOVER_COLOR, QColor( 230, 230, 230, 255 ) );
	pUndoButton->SetColor( UI_MOUSE_DOWN_COLOR, QColor( 255, 255, 255, 255 ) );
	pUndoButton->PlayClickSound( true );
	pUndoSubMenuItem->SetButton( pUndoButton );
	pSubMenu->AddItem( pUndoSubMenuItem );

	CEditorUISubMenuItem *pRedoSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_ContextMenu_redo", pSubMenu );
	pRedoSubMenuItem->SetShortcut( KEYACTION_REDO );
	pRedoSubMenuItem->SetCallback( UI_MOUSE_CLICKED, RedoButtonCallback );

	CEditorUIPushButton *pRedoButton = new CEditorUIPushButton();
	pRedoButton->SetTexture( m_uiRedoArrowTexture );
	pRedoButton->SetCallback( UI_MOUSE_CLICKED, RedoButtonCallback );
	pRedoButton->SetColor( UI_NORMAL_COLOR, QColor( 210, 210, 210, 255 ) );
	pRedoButton->SetColor( UI_MOUSE_HOVER_COLOR, QColor( 230, 230, 230, 255 ) );
	pRedoButton->SetColor( UI_MOUSE_DOWN_COLOR, QColor( 255, 255, 255, 255 ) );
	pRedoButton->PlayClickSound( true );
	pRedoSubMenuItem->SetButton( pRedoButton );
	pSubMenu->AddItem( pRedoSubMenuItem );

	pSubMenu->AddSeparator();

	CEditorUISubMenuItem *pSelectAllSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_ContextMenu_select_all", pSubMenu );
	pSelectAllSubMenuItem->SetShortcut( KEYACTION_SELECT_ALL );
	pSelectAllSubMenuItem->SetCallback( UI_MOUSE_CLICKED, SelectAllMenuItemCallback );
	pSubMenu->AddItem( pSelectAllSubMenuItem );

	return pSubMenu;
}

//-----------------------------------------------------------------------------
// Purpose: Create the voxel surface / volume context submenu
//-----------------------------------------------------------------------------
CEditorUISubMenu *CEditorUIManager::CreateSurfaceSubMenu( void )
{
	QString strMenuTitle( "#PORTAL2_PuzzleEditor_ContextMenu_surface" );
	QString strExtrudeItemTitle( "#PORTAL2_PuzzleEditor_ContextMenu_extrude" );
	QString strCarvItemTitle( "#PORTAL2_PuzzleEditor_ContextMenu_carve" );

	bool bVolumeCarat = !g_TestChamber.m_carat.IsSurfaceSelection();
	if ( bVolumeCarat )
	{
		strMenuTitle = "#PORTAL2_PuzzleEditor_ContextMenu_volume";
		strExtrudeItemTitle = "#PORTAL2_PuzzleEditor_ContextMenu_fill";
		strCarvItemTitle = "#PORTAL2_PuzzleEditor_ContextMenu_void";
	}

	CEditorUISubMenu *pSubMenu = new CEditorUISubMenu( strMenuTitle );

	CEditorUISubMenuItem *pPortalableMenuItem = CreatePortalableMenuItem( pSubMenu );
	pSubMenu->AddItem( pPortalableMenuItem );
	pSubMenu->AddSeparator();

	CEditorUISubMenuItem *pExtrudeMenuItem = new CEditorUISubMenuItem( strExtrudeItemTitle, pSubMenu );
	pExtrudeMenuItem->SetShortcut( KEYACTION_MAKE_SOLID );
	pExtrudeMenuItem->SetCallback( UI_MOUSE_CLICKED, ExtrudeMenuItemCallback );

	if ( !bVolumeCarat )
	{
		CEditorUIPushButton *pExtrudeButton = new CEditorUIPushButton();
		pExtrudeButton->SetTexture( m_uiExtrudeTexture );
		pExtrudeButton->SetCallback( UI_MOUSE_CLICKED, ExtrudeMenuItemCallback );
		pExtrudeButton->SetColor( UI_BORDER_COLOR, QColor( 0, 0, 0, 128 ) );
		pExtrudeButton->SetColor( UI_NORMAL_COLOR, QColor( 210, 210, 210, 255 ) );
		pExtrudeButton->SetColor( UI_MOUSE_HOVER_COLOR, QColor( 230, 230, 230, 255 ) );
		pExtrudeButton->SetColor( UI_MOUSE_DOWN_COLOR, QColor( 255, 255, 255, 255 ) );
		pExtrudeMenuItem->SetButton( pExtrudeButton );
	}

	if ( g_TestChamber.m_carat.IsSurfaceSelection() )
	{
		pExtrudeMenuItem->SetGreyedOut( !g_TestChamber.CanExtrudeSolid() );
	}
	else
	{
		pExtrudeMenuItem->SetGreyedOut( g_TestChamber.IsSelectingEverything() );
	}

	pSubMenu->AddItem( pExtrudeMenuItem );

	CEditorUISubMenuItem *pCarveMenuItem = new CEditorUISubMenuItem( strCarvItemTitle, pSubMenu );
	pCarveMenuItem->SetShortcut( KEYACTION_MAKE_VOID );
	pCarveMenuItem->SetCallback( UI_MOUSE_CLICKED, CarveMenuItemCallback );

	if ( !bVolumeCarat )
	{
		CEditorUIPushButton *pCarveButton = new CEditorUIPushButton();
		pCarveButton->SetTexture( m_uiCarveTexture );
		pCarveButton->SetCallback( UI_MOUSE_CLICKED, CarveMenuItemCallback );
		pCarveButton->SetColor( UI_BORDER_COLOR, QColor( 0, 0, 0, 128 ) );
		pCarveButton->SetColor( UI_NORMAL_COLOR, QColor( 210, 210, 210, 255 ) );
		pCarveButton->SetColor( UI_MOUSE_HOVER_COLOR, QColor( 230, 230, 230, 255 ) );
		pCarveButton->SetColor( UI_MOUSE_DOWN_COLOR, QColor( 255, 255, 255, 255 ) );
		pCarveMenuItem->SetButton( pCarveButton );
	}

	pSubMenu->AddItem( pCarveMenuItem );

	return pSubMenu;
}

//-----------------------------------------------------------------------------
// Purpose: Create the tri-state portalable surface checkbox menu item
//-----------------------------------------------------------------------------
CEditorUISubMenuItem *CEditorUIManager::CreatePortalableMenuItem( CEditorUISubMenu *pParentMenu )
{
	CEditorUISubMenuItem *pPortalableMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_ContextMenu_portalable", pParentMenu );
	pPortalableMenuItem->SetShortcut( KEYACTION_PORTALABLE_TOGGLE );
	pPortalableMenuItem->SetCallback( UI_MOUSE_CLICKED, PortalableMenuItemCallback );

	CEditorUICheckBox *pPortalableCheckBox = new CEditorUICheckBox( m_uiCheckedTexture, m_uiPartialTexture, m_uiUncheckedTexture );
	pPortalableMenuItem->SetCheckBox( pPortalableCheckBox );

	float flPortalability = g_TestChamber.SelectionPortalabilityFactor( false );
	if ( flPortalability == 0.0f )
	{
		pPortalableCheckBox->SetCheckBoxState( CHECKBOX_UNCHECKED );
	}
	else if ( flPortalability == 1.0f )
	{
		pPortalableCheckBox->SetCheckBoxState( CHECKBOX_CHECKED );
	}
	else
	{
		pPortalableCheckBox->SetCheckBoxState( CHECKBOX_PARTIAL );
	}

	return pPortalableMenuItem;
}

//-----------------------------------------------------------------------------
// Purpose: Create the context submenu for one or more selected items
//-----------------------------------------------------------------------------
CEditorUISubMenu *CEditorUIManager::CreateItemSubMenu( int nItemCount, CEditorItemBase *pSelectedItem )
{
	CEditorUISubMenu *pItemSubMenu = NULL;
	if ( nItemCount == 1 )
	{
		pItemSubMenu = new CEditorUISubMenu( "#PORTAL2_PuzzleEditor_ContextMenu_item" );
	}
	else
	{
		pItemSubMenu = new CEditorUISubMenu( QString::number( nItemCount ) + " " );
		CEditorUILabel *pTitleLabel = pItemSubMenu->GetTitleLabel();
		pTitleLabel->AddText( "#PORTAL2_PuzzleEditor_ContextMenu_items", true );
	}

	QString strDeleteString( "#PORTAL2_PuzzleEditor_ContextMenu_delete_items" );
	if ( nItemCount == 1 )
	{
		strDeleteString = "#PORTAL2_PuzzleEditor_ContextMenu_delete_item";

		if ( pSelectedItem != NULL )
		{
			pItemSubMenu->SetItem( pSelectedItem );

			bool bHasInputIO = !pSelectedItem->m_pItemData->m_inputStrings.isEmpty() &&
							   ( pSelectedItem->m_pItemData->m_inputStrings[0].m_strActivate.length() != 0 );
			bool bHasOutputIO = !pSelectedItem->m_pItemData->m_outputStrings.isEmpty() &&
								( pSelectedItem->m_pItemData->m_outputStrings[0].m_strActivate.length() != 0 );

			if ( bHasInputIO || bHasOutputIO )
			{
				CEditorUISubMenuItem *pConnectToSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_ContextMenu_connect_to", pItemSubMenu );
				pConnectToSubMenuItem->SetCallback( UI_MOUSE_CLICKED, ConnectToMenuItemCallback );
				if ( !pSelectedItem->CanConnect() )
				{
					pConnectToSubMenuItem->SetGreyedOut( true );
				}
				pItemSubMenu->AddItem( pConnectToSubMenuItem );

				CEditorUISubMenuItem *pConnectionVisibilityItem = CreateConnectionVisibilityFlyOut( pSelectedItem, pItemSubMenu );
				pItemSubMenu->AddItem( pConnectionVisibilityItem );

				CEditorUISubMenuItem *pConnectionsFlyOutItem = CreateConnectionsFlyOut( pSelectedItem, pItemSubMenu );
				if ( pConnectionsFlyOutItem != NULL )
				{
					pItemSubMenu->AddItem( pConnectionsFlyOutItem );
				}

				pItemSubMenu->AddSeparator();
			}

			bool bAddSeparator = false;
			const QMap< ItemPropertyType_t, QString > &itemProperties = pSelectedItem->GetProperties();
			for ( int i = 0; i < ITEM_PROPERTY_COUNT; ++i )
			{
				if ( itemProperties.contains( (ItemPropertyType_t)i ) )
				{
					CEditorUISubMenuItem *pSubMenuItem = CreateMenuItemForItemProperty( pSelectedItem, pItemSubMenu, (ItemPropertyType_t)i );
					if ( pSubMenuItem != NULL )
					{
						pItemSubMenu->AddItem( pSubMenuItem );
						bAddSeparator = true;
					}
				}
			}

			if ( bAddSeparator )
			{
				pItemSubMenu->AddSeparator();
			}
		}
	}

	CEditorUISubMenuItem *pDeleteSubMenuItem = new CEditorUISubMenuItem( strDeleteString, pItemSubMenu );
	pDeleteSubMenuItem->SetShortcut( KEYACTION_DELETE_SELECTED_ITEMS );
	pDeleteSubMenuItem->SetCallback( UI_MOUSE_CLICKED, DeleteMenuItemCallback );
	pItemSubMenu->AddItem( pDeleteSubMenuItem );

	bool bGreyOutDelete = true;
	if ( pSelectedItem != NULL )
	{
		if ( pSelectedItem->IsDeletable() )
		{
			bGreyOutDelete = false;
		}
	}
	else
	{
		QVector< CEditorItemBase * > itemVector;
		g_ItemManager.GetAnchoredItemsInBound( g_TestChamber.m_carat.GetMins(), g_TestChamber.m_carat.GetMaxs(), &itemVector );
		for ( int i = 0; i < itemVector.size(); ++i )
		{
			if ( itemVector[i]->IsDeletable() )
			{
				bGreyOutDelete = false;
				break;
			}
		}
	}

	if ( bGreyOutDelete )
	{
		pDeleteSubMenuItem->SetGreyedOut( true );
	}

	return pItemSubMenu;
}

//-----------------------------------------------------------------------------
// Purpose: Create the connection visibility flyout submenu item
//-----------------------------------------------------------------------------
CEditorUISubMenuItem *CEditorUIManager::CreateConnectionVisibilityFlyOut( CEditorItemBase *pItem, CEditorUISubMenu *pParentMenu )
{
	CEditorUISubMenuItem *pConnectionVisibilityItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_ContextMenu_connection_visibility", pParentMenu );
	CEditorUISubMenu *pFlyOutMenu = new CEditorUISubMenu( "#PORTAL2_PuzzleEditor_ContextMenu_connection_visibility" );

	ConnectionVisibility_t eCurrentVisibility = pItem->GetConnectionVisibility();
	for ( int i = 0; i < CONNECTION_VISIBILITY_TYPE_COUNT; ++i )
	{
		CEditorUISubMenuItem *pConnectionVisibilityFlyoutItem = new CEditorUISubMenuItem( m_strConnectionVisibilityStrings[i], pFlyOutMenu );
		pConnectionVisibilityFlyoutItem->SetCallback( UI_MOUSE_ENTER, ConnectionVisibilityFlyOutItemMouseEnter );
		pConnectionVisibilityFlyoutItem->SetCallback( UI_MOUSE_CLICKED, ConnectionVisibilityFlyOutItemClicked );
		pConnectionVisibilityFlyoutItem->SetIsFlyOutMenuItem( true );
		if ( eCurrentVisibility == i )
		{
			pConnectionVisibilityFlyoutItem->SetChecked( true );
		}
		pFlyOutMenu->AddItem( pConnectionVisibilityFlyoutItem );
	}

	pFlyOutMenu->SetCallback( UI_MOUSE_LEAVE, FlyoutMenuRevertToDefaultIndex );
	pFlyOutMenu->SetDefaultCheckedItemIndex( eCurrentVisibility );
	pConnectionVisibilityItem->SetFlyoutMenu( pFlyOutMenu );

	return pConnectionVisibilityItem;
}

//-----------------------------------------------------------------------------
// Purpose: Create the remove connections flyout submenu item
//-----------------------------------------------------------------------------
CEditorUISubMenuItem *CEditorUIManager::CreateConnectionsFlyOut( CEditorItemBase *pItem, CEditorUISubMenu *pParentMenu )
{
	CEditorUISubMenuItem *pConnectionsSubMenuItem = NULL;

	bool bHasInputs = ( pItem->GetInputCountForType( CONNECTION_STANDARD ) != 0 ) ||
					  ( pItem->GetInputCountForType( CONNECTION_TBEAM_POLARITY ) != 0 );
	bool bHasOutputs = ( pItem->GetOutputCountForType( CONNECTION_STANDARD ) != 0 ) ||
					   ( pItem->GetOutputCountForType( CONNECTION_TBEAM_POLARITY ) != 0 );

	if ( bHasInputs || bHasOutputs )
	{
		pConnectionsSubMenuItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_ContextMenu_remove_connections", pParentMenu );

		CEditorUISubMenu *pFlyOutMenu = new CEditorUISubMenu( "#PORTAL2_PuzzleEditor_ContextMenu_connections" );
		pFlyOutMenu->SetIsConnectionsFlyout();
		pFlyOutMenu->SetCallback( UI_SUB_MENU_SHOW, ConnectionsMenuVisibleCallback );
		pFlyOutMenu->SetCallback( UI_SUB_MENU_HIDE, ConnectionsMenuNotVisibleCallback );

		const QVector< CEditorItemConnection * > &connections = bHasInputs ? pItem->GetInputs() : pItem->GetOutputs();
		for ( int i = 0; i < connections.size(); ++i )
		{
			CEditorItemBase *pOtherItem = bHasInputs ? connections[i]->GetSender() : connections[i]->GetReceiver();
			int nSubType = pOtherItem->GetSubType();
			CEditorUISubMenuItem *pFlyOutItem = NULL;

			if ( connections[i]->GetType() == CONNECTION_STANDARD )
			{
				pFlyOutItem = new CEditorUISubMenuItem( pOtherItem->m_pItemData->m_SubTypes[nSubType].m_strItemName, pFlyOutMenu );
			}
			else if ( connections[i]->GetType() == CONNECTION_TBEAM_POLARITY )
			{
				pFlyOutItem = new CEditorUISubMenuItem( pOtherItem->m_pItemData->m_SubTypes[nSubType].m_strItemName, pFlyOutMenu );
				CEditorUILabel *pLabel = pFlyOutItem->GetLabel();
				pLabel->AddText( ", ", false );
				pLabel->AddText( "#PORTAL2_PuzzleEditor_ContextMenu_polarity", true );
				pFlyOutItem->ResizeSubMenuItem();
			}

			if ( pFlyOutItem != NULL )
			{
				pFlyOutItem->SetCallback( UI_MOUSE_ENTER, ConnectionsMenuItemEnterCallback );
				pFlyOutItem->SetCallback( UI_MOUSE_CLICKED, ConnectionsMenuItemClickedCallback );
				pFlyOutItem->SetCallback( UI_MOUSE_LEAVE, ConnectionsMenuItemLeaveCallback );
				pFlyOutMenu->AddItem( pFlyOutItem );
			}
		}

		pConnectionsSubMenuItem->SetFlyoutMenu( pFlyOutMenu );
	}

	return pConnectionsSubMenuItem;
}

//-----------------------------------------------------------------------------
// Purpose: Show the tractor beam connection type picker context menu
//-----------------------------------------------------------------------------
void CEditorUIManager::ShowTBeamConnectionMenu( CEditorItemBase *pSender, CEditorItemBase *pReceiver )
{
	m_pContextMenu->Clear();
	m_pTBeamConnectionSender = pSender;
	m_pTBeamConnectionReceiver = pReceiver;
	m_bTBeamConnectionDialogOpen = true;

	CEditorUISubMenu *pTBeamSubMenu = new CEditorUISubMenu( "#PORTAL2_PuzzleEditor_ContextMenu_Tbeam_connection" );

	CEditorUISubMenuItem *pTBeamActivateItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_ContextMenu_tbeam_activate", pTBeamSubMenu );
	pTBeamActivateItem->SetCallback( UI_MOUSE_ENTER, TBeamActivateMenuItemCallback );
	pTBeamActivateItem->SetCallback( UI_MOUSE_CLICKED, TBeamConnectionMenuItemClickedCallback );
	pTBeamActivateItem->SetChecked( true );
	pTBeamSubMenu->AddItem( pTBeamActivateItem );

	CEditorUISubMenuItem *pTBeamPolarityItem = new CEditorUISubMenuItem( "#PORTAL2_PuzzleEditor_ContextMenu_tbeam_polarity", pTBeamSubMenu );
	pTBeamPolarityItem->SetCallback( UI_MOUSE_ENTER, TBeamPolarityMenuItemCallback );
	pTBeamPolarityItem->SetCallback( UI_MOUSE_CLICKED, TBeamConnectionMenuItemClickedCallback );
	pTBeamSubMenu->AddItem( pTBeamPolarityItem );

	m_pContextMenu->AddSubMenu( pTBeamSubMenu );
	m_pContextMenu->Enable( m_nMouseX, m_nMouseY, m_nViewportWidth, m_nViewportHeight );
}

void CEditorUIManager::SetTBeamConnectionType( ConnectionType_t type )
{
	m_TBeamConnectionType = type;
}

void CEditorUIManager::CommitTBeamConnection( void )
{
	CEditorItemConnection *pConnection = g_ItemManager.CreateConnection(
		m_pTBeamConnectionSender,
		m_pTBeamConnectionReceiver,
		m_TBeamConnectionType,
		false,
		true );

	CPlaceConnection *pAddConnection = new CPlaceConnection( pConnection, true );
	CActionFactory::Get()->AddAction( pAddConnection );

	m_bTBeamConnectionDialogOpen = false;
	m_pTBeamConnectionSender = NULL;
	m_pTBeamConnectionReceiver = NULL;
	m_TBeamConnectionType = CONNECTION_STANDARD;
}

//-----------------------------------------------------------------------------
// Purpose: Populate localization keys and callbacks for all item context properties
//-----------------------------------------------------------------------------
void CEditorUIManager::SetUpItemPropertyContextMenuStrings( void )
{
	for ( int i = 0; i < ITEM_PROPERTY_COUNT; ++i )
	{
		m_pItemPropertyContextCallbacks[i] = NULL;
		m_pvItemPropertyFlyOutStrings[i] = NULL;
	}

	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_PAINT_TYPE] = new QVector< QString >();
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_PAINT_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_paint_type_bounce" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_PAINT_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_paint_type_speed" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_PAINT_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_paint_type_conversion" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_PAINT_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_paint_type_water" );

	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_PAINT_FLOW_TYPE] = new QVector< QString >();
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_PAINT_FLOW_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_paint_flow_type_light" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_PAINT_FLOW_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_paint_flow_type_medium" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_PAINT_FLOW_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_paint_flow_type_heavy" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_PAINT_FLOW_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_paint_flow_type_drip" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_PAINT_FLOW_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_paint_flow_type_bomb" );

	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_BUTTON_TYPE] = new QVector< QString >();
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_BUTTON_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_button_type_weighted" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_BUTTON_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_button_type_cube" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_BUTTON_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_button_type_sphere" );

	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_ANGLED_PANEL_TYPE] = new QVector< QString >();
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_ANGLED_PANEL_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_angled_panel_type_90" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_ANGLED_PANEL_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_angled_panel_type_60" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_ANGLED_PANEL_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_angled_panel_type_45" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_ANGLED_PANEL_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_angled_panel_type_30" );

	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_CUBE_TYPE] = new QVector< QString >();
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_CUBE_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_cube_type_standard" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_CUBE_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_cube_type_companion" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_CUBE_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_cube_type_reflective" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_CUBE_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_cube_type_sphere" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_CUBE_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_cube_type_frankenturret" );

	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_BARRIER_HAZARD_TYPE] = new QVector< QString >();
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_BARRIER_HAZARD_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_hazard_type_fizzler" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_BARRIER_HAZARD_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_hazard_type_laserfield" );

	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_BARRIER_TYPE] = new QVector< QString >();
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_BARRIER_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_barrier_type_glass" );
	m_pvItemPropertyFlyOutStrings[ITEM_PROPERTY_BARRIER_TYPE]->push_back( "#PORTAL2_PuzzleEditor_ContextMenu_barrier_type_grating" );

	m_strItemPropertyContextStrings[ITEM_PROPERTY_START_ENABLED] = "#PORTAL2_PuzzleEditor_ContextMenu_start_enabled";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_START_DEPLOYED] = "#PORTAL2_PuzzleEditor_ContextMenu_start_deployed";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_START_OPEN] = "#PORTAL2_PuzzleEditor_ContextMenu_start_open";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_START_REVERSED] = "#PORTAL2_PuzzleEditor_ContextMenu_start_reversed";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_RAIL_OSCILLATE] = "#PORTAL2_PuzzleEditor_ContextMenu_rail_oscillate";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_RAIL_START_ACTIVE] = "#PORTAL2_PuzzleEditor_ContextMenu_rail_start_active";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_DROPPER_ENABLED] = "#PORTAL2_PuzzleEditor_ContextMenu_dropper_enabled";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_ALLOW_STREAK_PAINT] = "#PORTAL2_PuzzleEditor_ContextMenu_allow_streak_paint";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_AUTO_DROP_CUBE] = "#PORTAL2_PuzzleEditor_ContextMenu_auto_drop_cube";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_AUTO_RESPAWN_CUBE] = "#PORTAL2_PuzzleEditor_ContextMenu_auto_respawn_cube";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_TIMER_DELAY] = "#PORTAL2_PuzzleEditor_ContextMenu_timer_delay";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_PAINT_TYPE] = "#PORTAL2_PuzzleEditor_ContextMenu_paint_type";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_PAINT_FLOW_TYPE] = "#PORTAL2_PuzzleEditor_ContextMenu_paint_flow_type";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_BUTTON_TYPE] = "#PORTAL2_PuzzleEditor_ContextMenu_button_type";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_ANGLED_PANEL_TYPE] = "#PORTAL2_PuzzleEditor_ContextMenu_angled_panel_type";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_CUBE_TYPE] = "#PORTAL2_PuzzleEditor_ContextMenu_cube_type";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_BARRIER_HAZARD_TYPE] = "#PORTAL2_PuzzleEditor_ContextMenu_barrier_hazard_type";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_BARRIER_TYPE] = "#PORTAL2_PuzzleEditor_ContextMenu_barrier_type";
	m_strItemPropertyContextStrings[ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED] = "#PORTAL2_PuzzleEditor_ContextMenu_coop_exit_starts_locked";

	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_RAIL_OSCILLATE] = DisableOthersMenuItemCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_DROPPER_ENABLED] = DisableOthersMenuItemCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_PAINT_TYPE] = FlyoutMenuItemCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_PAINT_FLOW_TYPE] = FlyoutMenuItemCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_BUTTON_TYPE] = FlyoutMenuItemCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_ANGLED_PANEL_TYPE] = FlyoutMenuItemCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_CUBE_TYPE] = FlyoutMenuItemCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_BARRIER_HAZARD_TYPE] = FlyoutMenuItemCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_BARRIER_TYPE] = FlyoutMenuItemCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_START_ENABLED] = ItemPropertyToggleCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_START_DEPLOYED] = ItemPropertyToggleCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_START_OPEN] = ItemPropertyToggleCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_START_REVERSED] = ItemPropertyToggleCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_RAIL_START_ACTIVE] = ItemPropertyToggleCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_ALLOW_STREAK_PAINT] = ItemPropertyToggleCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_AUTO_DROP_CUBE] = ItemPropertyToggleCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_AUTO_RESPAWN_CUBE] = ItemPropertyToggleCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_TIMER_DELAY] = TimerMenuItemCallback;
	m_pItemPropertyContextCallbacks[ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED] = ItemPropertyToggleCallback;

	m_strItemErrorStrings[INVALID_POSITION] = "#PORTAL2_PuzzleEditor_ContextMenu_error_invalid_position";
	m_strItemErrorStrings[INVALID_SUBMERGED_IN_GOO] = "#PORTAL2_PuzzleEditor_ContextMenu_error_submerged_in_goo";
	m_strItemErrorStrings[INVALID_POSITION_NOT_ALLIGNED] = "#PORTAL2_PuzzleEditor_ContextMenu_error_item_not_aligned";
	m_strItemErrorStrings[INVALID_NO_CONNECTIONS] = "#PORTAL2_PuzzleEditor_ContextMenu_error_no_connections";

	m_strConnectionVisibilityStrings[CONNECTION_VISIBILITY_ANTLINE] = "#PORTAL2_PuzzleEditor_ContextMenu_connection_visibilty_antline";
	m_strConnectionVisibilityStrings[CONNECTION_VISIBILITY_SIGNAGE] = "#PORTAL2_PuzzleEditor_ContextMenu_connection_visibilty_signage";
	m_strConnectionVisibilityStrings[CONNECTION_VISIBILITY_NONE] = "#PORTAL2_PuzzleEditor_ContextMenu_connection_visibilty_none";
}

//-----------------------------------------------------------------------------
// Purpose: Return localized error token for an invalid item state
//-----------------------------------------------------------------------------
QString CEditorUIManager::GetItemErrorString( InvalidItemState_t invalidState ) const
{
	return m_strItemErrorStrings[invalidState];
}

//-----------------------------------------------------------------------------
// Purpose: Create a checkbox submenu item bound to an item property
//-----------------------------------------------------------------------------
CEditorUISubMenuItem *CEditorUIManager::CreateCheckBoxMenuItem( CEditorItemBase *pItem, CEditorUISubMenu *pParentMenu, ItemPropertyType_t propertyType, bool bFlip )
{
	CEditorUISubMenuItem *pMenuItem = new CEditorUISubMenuItem( m_strItemPropertyContextStrings[propertyType], pParentMenu );
	pMenuItem->SetCallback( UI_MOUSE_CLICKED, m_pItemPropertyContextCallbacks[propertyType] );
	pMenuItem->SetItemProperty( propertyType );

	CEditorUICheckBox *pCheckBox = new CEditorUICheckBox( m_uiCheckedTexture, m_uiPartialTexture, m_uiUncheckedTexture );
	pMenuItem->SetCheckBox( pCheckBox );

	QString strPropertyValue = pItem->GetPropertyValue( propertyType );
	bool bChecked = bFlip ? ( strPropertyValue == "0" ) : ( strPropertyValue == "1" );
	pCheckBox->SetCheckBoxState( bChecked ? CHECKBOX_CHECKED : CHECKBOX_UNCHECKED );

	return pMenuItem;
}

//-----------------------------------------------------------------------------
// Purpose: Create a submenu item with an attached radio flyout menu
//-----------------------------------------------------------------------------
CEditorUISubMenuItem *CEditorUIManager::CreateMenuItemWithFlyOut( CEditorItemBase *pItem, CEditorUISubMenu *pParentMenu, ItemPropertyType_t &propertyType )
{
	if ( m_pvItemPropertyFlyOutStrings[propertyType] == NULL )
	{
		return NULL;
	}

	CEditorUISubMenuItem *pMenuItem = new CEditorUISubMenuItem( m_strItemPropertyContextStrings[propertyType], pParentMenu );
	CEditorUISubMenu *pFlyOutMenu = new CEditorUISubMenu( m_strItemPropertyContextStrings[propertyType] );

	int nPropertyIndex = pItem->GetPropertyValue( propertyType ).toInt();

	for ( int i = 0; i < m_pvItemPropertyFlyOutStrings[propertyType]->size(); ++i )
	{
		CEditorUISubMenuItem *pFlyOutItem = new CEditorUISubMenuItem( ( *m_pvItemPropertyFlyOutStrings[propertyType] )[i], pFlyOutMenu );
		pFlyOutItem->SetCallback( UI_MOUSE_ENTER, m_pItemPropertyContextCallbacks[propertyType] );
		pFlyOutItem->SetItemProperty( propertyType );
		pFlyOutItem->SetIsFlyOutMenuItem( true );
		pFlyOutMenu->AddItem( pFlyOutItem );
	}

	pFlyOutMenu->SetCallback( UI_MOUSE_LEAVE, FlyoutMenuRevertToDefaultIndex );
	pFlyOutMenu->SetDefaultCheckedItemIndex( nPropertyIndex );
	pMenuItem->SetFlyoutMenu( pFlyOutMenu );

	return pMenuItem;
}

//-----------------------------------------------------------------------------
// Purpose: Create the timer delay spinner submenu item
//-----------------------------------------------------------------------------
CEditorUISubMenuItem *CEditorUIManager::CreateTimerDelayMenuItem( CEditorItemBase *pItem, CEditorUISubMenu *pParentMenu )
{
	CEditorUITimerItem *pTimerItem = new CEditorUITimerItem( m_strItemPropertyContextStrings[ITEM_PROPERTY_TIMER_DELAY], pParentMenu );
	pTimerItem->SetTime( pItem->GetPropertyValue( ITEM_PROPERTY_TIMER_DELAY ).toInt() );
	pTimerItem->SetCallback( UI_MOUSE_CLICKED, m_pItemPropertyContextCallbacks[ITEM_PROPERTY_TIMER_DELAY] );
	return pTimerItem;
}

//-----------------------------------------------------------------------------
// Purpose: Dispatch submenu item creation by item property type
//-----------------------------------------------------------------------------
CEditorUISubMenuItem *CEditorUIManager::CreateMenuItemForItemProperty( CEditorItemBase *pItem, CEditorUISubMenu *pParentMenu, ItemPropertyType_t propertyType )
{
	switch ( propertyType )
	{
	case ITEM_PROPERTY_BUTTON_TYPE:
	case ITEM_PROPERTY_ANGLED_PANEL_TYPE:
	case ITEM_PROPERTY_PAINT_TYPE:
	case ITEM_PROPERTY_BARRIER_HAZARD_TYPE:
	case ITEM_PROPERTY_CUBE_TYPE:
	case ITEM_PROPERTY_PAINT_FLOW_TYPE:
	case ITEM_PROPERTY_BARRIER_TYPE:
		{
			CEditorUISubMenuItem *pMenuItem = CreateMenuItemWithFlyOut( pItem, pParentMenu, propertyType );
			if ( pItem->GetPropertyValue( ITEM_PROPERTY_DROPPER_ENABLED ) == "0" && propertyType > ITEM_PROPERTY_DROPPER_ENABLED )
			{
				pMenuItem->SetGreyedOut( true );
			}
			return pMenuItem;
		}

	case ITEM_PROPERTY_DROPPER_ENABLED:
	case ITEM_PROPERTY_START_DEPLOYED:
	case ITEM_PROPERTY_START_OPEN:
	case ITEM_PROPERTY_START_REVERSED:
	case ITEM_PROPERTY_RAIL_OSCILLATE:
	case ITEM_PROPERTY_COOP_EXIT_STARTS_LOCKED:
		return CreateCheckBoxMenuItem( pItem, pParentMenu, propertyType, false );

	case ITEM_PROPERTY_ALLOW_STREAK_PAINT:
	case ITEM_PROPERTY_START_ENABLED:
	case ITEM_PROPERTY_AUTO_DROP_CUBE:
	case ITEM_PROPERTY_AUTO_RESPAWN_CUBE:
		{
			CEditorUISubMenuItem *pMenuItem = CreateCheckBoxMenuItem( pItem, pParentMenu, propertyType, false );
			if ( pItem->GetPropertyValue( ITEM_PROPERTY_DROPPER_ENABLED ) == "0" )
			{
				pMenuItem->SetGreyedOut( true );
			}
			return pMenuItem;
		}

	case ITEM_PROPERTY_TIMER_DELAY:
		return CreateTimerDelayMenuItem( pItem, pParentMenu );

	case ITEM_PROPERTY_RAIL_START_ACTIVE:
		{
			CEditorUISubMenuItem *pMenuItem = CreateCheckBoxMenuItem( pItem, pParentMenu, propertyType, false );
			if ( pItem->GetPropertyValue( ITEM_PROPERTY_RAIL_OSCILLATE ) == "0" )
			{
				pMenuItem->SetGreyedOut( true );
			}
			return pMenuItem;
		}

	default:
		return NULL;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Mouse and viewport dimension accessors
//-----------------------------------------------------------------------------
void CEditorUIManager::GetMousePos( int &nMouseX, int &nMouseY )
{
	nMouseX = m_nMouseX;
	nMouseY = m_nMouseY;
}

void CEditorUIManager::GetViewportSize( int &nViewportWidth, int &nViewportHeight )
{
	nViewportWidth = m_nViewportWidth;
	nViewportHeight = m_nViewportHeight;
}

//-----------------------------------------------------------------------------
// Purpose: 2D connection line preview view controls
//-----------------------------------------------------------------------------
void CEditorUIManager::BeginConnectionView( void )
{
	m_pConnectionView->SetEnabled( true );
	m_pConnectionView->SetVisible( true );
	m_pConnectionView->SetStartItem( g_ItemManager.GetSelectedItem() );
	m_pConnectionView->SetEndItem( NULL );
}

void CEditorUIManager::UpdateConnectionView( CEditorItemBase *pItem )
{
	m_pConnectionView->SetEndItem( pItem );
}

void CEditorUIManager::EndConnectionView( void )
{
	m_pConnectionView->SetEnabled( false );
	m_pConnectionView->SetVisible( false );
	m_pConnectionView->SetStartItem( NULL );
	m_pConnectionView->SetEndItem( NULL );
}

//-----------------------------------------------------------------------------
// Purpose: Top-level UI control accessors
//-----------------------------------------------------------------------------
CEditorUIBorderControls *CEditorUIManager::GetBorderControls( void ) const
{
	return m_pBorderControls;
}

CEditorUIToolbar *CEditorUIManager::GetToolbar( void ) const
{
	return m_pToolbar;
}

CEditorUIMainMenu *CEditorUIManager::GetMainMenu( void ) const
{
	return m_pMainMenu;
}

CEditorUIPalette *CEditorUIManager::GetPallete( void ) const
{
	return m_pPalette;
}

//-----------------------------------------------------------------------------
// Purpose: Determine which viewport border or chrome control is under the cursor
//-----------------------------------------------------------------------------
ViewportBorderControls_t CEditorUIManager::GetActiveBorderControl( int nMouseX, int nMouseY )
{
	ViewportBorderControls_t borderControl = m_pBorderControls->GetActiveBorderControl( nMouseX, nMouseY );
	if ( borderControl != BORD_NONE )
	{
		return borderControl;
	}

	if ( m_pToolbar->IsMouseInPanel( nMouseX, nMouseY ) )
	{
		return BORD_TOOLBAR;
	}

	if ( m_pMainMenu->IsMouseInMenu( nMouseX, nMouseY ) )
	{
		return BORD_MENU;
	}

	if ( m_pPalette->IsMouseInActivePalette( nMouseX, nMouseY ) )
	{
		return BORD_ITEM_PALETTE;
	}

	return BORD_NONE;
}

//-----------------------------------------------------------------------------
// Purpose: Viewport border alpha fade management
//-----------------------------------------------------------------------------
void CEditorUIManager::SetBorderAlphaScale( float flScale )
{
	m_flBorderAlphaScale = flScale;
}

float CEditorUIManager::GetBorderAlphaScale( void )
{
	if ( IsAnyTopMenuVisible() )
	{
		return 1.0f;
	}
	return m_flBorderAlphaScale;
}

void CEditorUIManager::UpdateBorderAlphaScale( void )
{
	if ( !g_pPuzzleMaker->IsVisible() )
	{
		m_flBorderAlphaScale = 0.0f;
		return;
	}

	ViewportViewState_t viewState = GetViewport()->GetViewState();

	if ( viewState != VIEW_READY )
	{
		if ( m_OldViewState == VIEW_READY )
		{
			m_bBorderFadingIn = true;
			m_flBorderFadeEndTime = (float)( g_flCurTime + BORDER_FADE_TIME );
		}
	}
	else
	{
		if ( m_OldViewState != VIEW_READY )
		{
			m_bBorderFadingIn = false;
			m_flBorderFadeEndTime = (float)( g_flCurTime + BORDER_FADE_TIME );
		}
	}

	if ( m_flBorderFadeEndTime > g_flCurTime )
	{
		m_flBorderAlphaScale = (float)( ( m_flBorderFadeEndTime - g_flCurTime ) / BORDER_FADE_TIME );
		if ( m_bBorderFadingIn )
		{
			m_flBorderAlphaScale = 1.0f - m_flBorderAlphaScale;
		}
	}
	else
	{
		if ( viewState != VIEW_READY && m_bBorderFadingIn )
		{
			m_flBorderAlphaScale = 1.0f;
		}
		else if ( viewState == VIEW_READY && !m_bBorderFadingIn )
		{
			m_flBorderAlphaScale = 0.0f;
		}
	}

	m_OldViewState = viewState;
}

//-----------------------------------------------------------------------------
// Purpose: Check whether chamber resource usage exceeds export limits
//-----------------------------------------------------------------------------
bool CEditorUIManager::IsOverLimits( void ) const
{
	return m_pBudgetBar->IsOverLimits();
}
