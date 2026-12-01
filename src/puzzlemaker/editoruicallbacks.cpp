//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: UI button and menu item callback functions for the Puzzle Maker
//
//==========================================================================//

#include "puzzlemaker_pch.h"
#include "editoruicallbacks.h"
#include "actionfactory.h"
#include "actions.h"
#include "datamodel.h"
#include "editoritembase.h"
#include "editoritemconnection.h"
#include "editoritemconnectionantline.h"
#include "editoritemfactory.h"
#include "editoruicheckbox.h"
#include "editoruimanager.h"
#include "editoruipanel.h"
#include "editoruipushbutton.h"
#include "editoruisubmenu.h"
#include "editoruisubmenuitem.h"
#include "editoruitimeritem.h"
#include "itemexitdoor.h"
#include "mainwindow.h"
#include "viewport.h"

//-----------------------------------------------------------------------------
// Purpose: Toolbar and basic menu action callbacks
//-----------------------------------------------------------------------------
void GameViewButtonCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_GAME_VIEW );
}

void PreviewButtonCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_PREVIEW );
}

void UndoButtonCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_UNDO );
}

void RedoButtonCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_REDO );
}

void ExitButtonCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_QUIT );
}

void SelectAllMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_SELECT_ALL );
}

void PortalableMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_PORTALABLE_TOGGLE );
}

void CarveMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_MAKE_VOID );
}

void ExtrudeMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_MAKE_SOLID );
}

void ConnectToMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_CONNECT_SELECTED_TO );
}

void DeleteMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_DELETE_SELECTED_ITEMS );
}

//-----------------------------------------------------------------------------
// Purpose: Top menu bar callbacks
//-----------------------------------------------------------------------------
void MainMenuButtonClickedCallback( CEditorUIPanel *pCaller )
{
	g_pUIManager->ShowTopMenu( UI_FILE_MENU );
}

void EditMenuButtonClickedCallback( CEditorUIPanel *pCaller )
{
	g_pUIManager->ShowTopMenu( UI_EDIT_MENU );
}

void HelpMenuButtonClickedCallback( CEditorUIPanel *pCaller )
{
	g_pUIManager->ShowTopMenu( UI_HELP_MENU );
}

//-----------------------------------------------------------------------------
// Purpose: File menu item callbacks
//-----------------------------------------------------------------------------
void NewChamberMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_FILE_NEW );
}

void OpenChamberMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_FILE_OPEN );
}

void SaveMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_FILE_SAVE );
}

void SaveAsMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_FILE_SAVE_AS );
}

void PreviewMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_PREVIEW );
}

void PublishMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->FilePublish();
}

void ExportMenuItemCallback( CEditorUIPanel *pCaller )
{
	GetViewport()->ExecuteKeyAction( KEYACTION_EXPORT_AGAIN );
}

//-----------------------------------------------------------------------------
// Purpose: Help menu item callbacks
//-----------------------------------------------------------------------------
void HintMenuItemCallback( CEditorUIPanel *pCaller )
{
	g_PuzzleMaker.ClientCmd( "puzzlemaker_show_overlay_web_page hints" );
}

void KeysMenuItemCallback( CEditorUIPanel *pCaller )
{
	g_PuzzleMaker.ClientCmd( "puzzlemaker_show_overlay_web_page keys" );
}

void WikiMenuItemCallback( CEditorUIPanel *pCaller )
{
	g_PuzzleMaker.ClientCmd( "puzzlemaker_show_overlay_web_page wiki" );
}

void PuzzlemakerHomeItemCallback( CEditorUIPanel *pCaller )
{
	g_PuzzleMaker.ClientCmd( "puzzlemaker_show_overlay_web_page home" );
}

//-----------------------------------------------------------------------------
// Purpose: Item property toggle and selection callbacks
//-----------------------------------------------------------------------------
void SelectedItemPropertyToggle( CEditorUIPanel *pCaller, bool bFlip )
{
	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	if ( pItem == NULL )
	{
		return;
	}

	ItemPropertyType_t propertyType = static_cast< CEditorUISubMenuItem * >( pCaller )->GetItemProperty();
	QString strValue = pItem->GetPropertyValue( propertyType );
	QString strNewValue;

	if ( bFlip )
	{
		strNewValue = ( strValue == "0" ) ? "1" : "0";
	}
	else
	{
		strNewValue = ( strValue == "1" ) ? "0" : "1";
	}

	g_ItemManager.SetItemProperty( pItem, propertyType, strNewValue );
}

void ItemPropertyToggleCallback( CEditorUIPanel *pCaller )
{
	SelectedItemPropertyToggle( pCaller, false );
}

void ItemPropertyToggleFlippedCallback( CEditorUIPanel *pCaller )
{
	SelectedItemPropertyToggle( pCaller, true );
}

void DisableOthersMenuItemCallback( CEditorUIPanel *pCaller )
{
	SelectedItemPropertyToggle( pCaller, false );

	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	if ( pItem == NULL )
	{
		return;
	}

	CEditorUISubMenuItem *pMenuItem = static_cast< CEditorUISubMenuItem * >( pCaller );
	QString strValue = pItem->GetPropertyValue( pMenuItem->GetItemProperty() );

	const QVector< CEditorUISubMenuItem * > &vMenuItems = pMenuItem->GetParentSubMenu()->GetItems();
	bool bStartGreying = false;
	bool bGreyOut = ( strValue == "0" );

	for ( int i = 0; i < vMenuItems.size() - 1; ++i )
	{
		if ( bStartGreying )
		{
			vMenuItems[i]->SetGreyedOut( bGreyOut );
		}

		if ( vMenuItems[i] == pMenuItem )
		{
			bStartGreying = true;
		}
	}
}

void FlyoutMenuItemCallback( CEditorUIPanel *pCaller )
{
	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	if ( pItem == NULL )
	{
		return;
	}

	CEditorUISubMenuItem *pMenuItem = static_cast< CEditorUISubMenuItem * >( pCaller );
	ItemPropertyType_t propertyType = pMenuItem->GetItemProperty();
	QString strNewValue = QString::number( pMenuItem->GetMenuItemIndex() );

	if ( propertyType == ITEM_PROPERTY_ANGLED_PANEL_TYPE )
	{
		int nOldValue = pItem->GetPropertyValue( ITEM_PROPERTY_ANGLED_PANEL_TYPE ).toInt();
		int nNewValue = pMenuItem->GetMenuItemIndex();
		if ( nOldValue < nNewValue )
		{
			g_ItemManager.EmitSound( SOUND_MENU_PANEL_LOWER );
		}
		else if ( nOldValue != nNewValue )
		{
			g_ItemManager.EmitSound( SOUND_MENU_PANEL_RAISE );
		}
	}
	else
	{
		g_ItemManager.EmitSound( SOUND_MENU_FOCUS );
	}

	g_ItemManager.SetSelectedItemProperty( propertyType, strNewValue );
	pMenuItem->GetParentSubMenu()->SetCheckedItemIndex( pMenuItem->GetMenuItemIndex() );
}

void TimerMenuItemCallback( CEditorUIPanel *pCaller )
{
	if ( g_ItemManager.GetSelectedItem() == NULL )
	{
		return;
	}

	CEditorUITimerItem *pTimerItem = static_cast< CEditorUITimerItem * >( pCaller );
	QString strNewValue = QString::number( pTimerItem->GetTime() );
	g_ItemManager.SetSelectedItemProperty( ITEM_PROPERTY_TIMER_DELAY, strNewValue );
}

//-----------------------------------------------------------------------------
// Purpose: Connections flyout menu callbacks
//-----------------------------------------------------------------------------
void ConnectionsMenuVisibleCallback( CEditorUIPanel *pCaller )
{
	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	if ( pItem == NULL )
	{
		return;
	}

	const QVector< CEditorItemConnection * > &connections =
		( pItem->GetInputCountForType( CONNECTION_STANDARD ) != 0 || pItem->GetInputCountForType( CONNECTION_TBEAM_POLARITY ) != 0 )
		? pItem->GetInputs()
		: pItem->GetOutputs();

	for ( int i = 0; i < connections.size(); ++i )
	{
		CEditorItemConnection *pConnection = connections[i];
		if ( pConnection->GetType() == CONNECTION_STANDARD || pConnection->GetType() == CONNECTION_TBEAM_POLARITY )
		{
			CEditorItemBase *pOther = ( pConnection->GetSender() == pItem ) ? pConnection->GetReceiver() : pConnection->GetSender();
			pOther->SetHeartAnimation( ANIM_ICON_SHOW, false );
			pOther->QueueHeartAnimation( ANIM_ICON_IDLE, false );
		}
	}
}

void ConnectionsMenuItemEnterCallback( CEditorUIPanel *pCaller )
{
	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	if ( pItem == NULL )
	{
		return;
	}

	int nConnectionIndex = static_cast< CEditorUISubMenuItem * >( pCaller )->GetMenuItemIndex();

	const QVector< CEditorItemConnection * > &connections =
		( pItem->GetInputCountForType( CONNECTION_STANDARD ) != 0 || pItem->GetInputCountForType( CONNECTION_TBEAM_POLARITY ) != 0 )
		? pItem->GetInputs()
		: pItem->GetOutputs();

	int nIOCount = 0;
	for ( int i = 0; i < connections.size(); ++i )
	{
		CEditorItemConnection *pConnection = connections[i];
		if ( pConnection->GetType() == CONNECTION_STANDARD || pConnection->GetType() == CONNECTION_TBEAM_POLARITY )
		{
			if ( nIOCount == nConnectionIndex )
			{
				static_cast< CEditorItemConnectionAntLine * >( pConnection )->Highlight( true );
				CEditorItemBase *pOther = ( pConnection->GetSender() == pItem ) ? pConnection->GetReceiver() : pConnection->GetSender();
				pOther->QueueHeartAnimation( ANIM_ICON_HEART_HAPPY_IDLE, false );
			}
			++nIOCount;
		}
	}
}

void ConnectionsMenuItemClickedCallback( CEditorUIPanel *pCaller )
{
	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	if ( pItem == NULL )
	{
		return;
	}

	CEditorUISubMenuItem *pMenuItem = static_cast< CEditorUISubMenuItem * >( pCaller );
	int nConnectionIndex = pMenuItem->GetMenuItemIndex();

	const QVector< CEditorItemConnection * > &connections =
		( pItem->GetInputCountForType( CONNECTION_STANDARD ) != 0 || pItem->GetInputCountForType( CONNECTION_TBEAM_POLARITY ) != 0 )
		? pItem->GetInputs()
		: pItem->GetOutputs();

	CEditorItemConnection *pSelectedConnection = NULL;
	int nIOCount = 0;
	for ( int i = 0; i < connections.size(); ++i )
	{
		if ( connections[i]->GetType() == CONNECTION_STANDARD || connections[i]->GetType() == CONNECTION_TBEAM_POLARITY )
		{
			if ( nIOCount == nConnectionIndex )
			{
				pSelectedConnection = connections[i];
				break;
			}
			++nIOCount;
		}
	}

	if ( pSelectedConnection != NULL )
	{
		CEditorItemBase *pOther = ( pSelectedConnection->GetSender() == pItem ) ? pSelectedConnection->GetReceiver() : pSelectedConnection->GetSender();
		pOther->QueueHeartAnimation( ANIM_ICON_HEART_BREAK, false );
		static_cast< CEditorItemConnectionAntLine * >( pSelectedConnection )->Highlight( false );

		CPlaceConnection *pPlaceConnection = new CPlaceConnection( pSelectedConnection, false );
		CActionFactory::Get()->AddAction( pPlaceConnection );
		g_ItemManager.EmitSound( SOUND_DELETE_CONNECTION );
	}

	pMenuItem->GetParentSubMenu()->ItemClicked();
}

void ConnectionsMenuItemLeaveCallback( CEditorUIPanel *pCaller )
{
	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	if ( pItem == NULL )
	{
		return;
	}

	int nConnectionIndex = static_cast< CEditorUISubMenuItem * >( pCaller )->GetMenuItemIndex();

	const QVector< CEditorItemConnection * > &connections =
		( pItem->GetInputCountForType( CONNECTION_STANDARD ) != 0 || pItem->GetInputCountForType( CONNECTION_TBEAM_POLARITY ) != 0 )
		? pItem->GetInputs()
		: pItem->GetOutputs();

	int nIOcount = 0;
	for ( int i = 0; i < connections.size(); ++i )
	{
		CEditorItemConnection *pConnection = connections[i];
		if ( pConnection->GetType() == CONNECTION_STANDARD || pConnection->GetType() == CONNECTION_TBEAM_POLARITY )
		{
			if ( nIOcount == nConnectionIndex )
			{
				static_cast< CEditorItemConnectionAntLine * >( pConnection )->Highlight( false );
				CEditorItemBase *pOther = ( pConnection->GetSender() == pItem ) ? pConnection->GetReceiver() : pConnection->GetSender();
				pOther->QueueHeartAnimation( ANIM_ICON_IDLE, false );
			}
			++nIOcount;
		}
	}
}

void ConnectionsMenuNotVisibleCallback( CEditorUIPanel *pCaller )
{
	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	if ( pItem == NULL )
	{
		return;
	}

	const QVector< CEditorItemConnection * > &connections =
		( pItem->GetInputCountForType( CONNECTION_STANDARD ) != 0 || pItem->GetInputCountForType( CONNECTION_TBEAM_POLARITY ) != 0 )
		? pItem->GetInputs()
		: pItem->GetOutputs();

	for ( int i = 0; i < connections.size(); ++i )
	{
		CEditorItemConnection *pConnection = connections[i];
		if ( pConnection->GetType() == CONNECTION_STANDARD || pConnection->GetType() == CONNECTION_TBEAM_POLARITY )
		{
			static_cast< CEditorItemConnectionAntLine * >( pConnection )->Highlight( false );
			CEditorItemBase *pOther = ( pConnection->GetSender() == pItem ) ? pConnection->GetReceiver() : pConnection->GetSender();
			pOther->QueueHeartAnimation( ANIM_ICON_HIDE, true );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Tractor beam connection menu callbacks
//-----------------------------------------------------------------------------
void TBeamActivateMenuItemCallback( CEditorUIPanel *pCaller )
{
	CEditorUISubMenuItem *pMenuItem = static_cast< CEditorUISubMenuItem * >( pCaller );
	g_pUIManager->SetTBeamConnectionType( CONNECTION_STANDARD );
	pMenuItem->GetParentSubMenu()->SetCheckedItemIndex( pMenuItem->GetMenuItemIndex() );
}

void TBeamPolarityMenuItemCallback( CEditorUIPanel *pCaller )
{
	CEditorUISubMenuItem *pMenuItem = static_cast< CEditorUISubMenuItem * >( pCaller );
	g_pUIManager->SetTBeamConnectionType( CONNECTION_TBEAM_POLARITY );
	pMenuItem->GetParentSubMenu()->SetCheckedItemIndex( pMenuItem->GetMenuItemIndex() );
}

void TBeamConnectionMenuItemClickedCallback( CEditorUIPanel *pCaller )
{
	g_pUIManager->CommitTBeamConnection();
}

//-----------------------------------------------------------------------------
// Purpose: Context submenu hide / flyout / connection visibility callbacks
//-----------------------------------------------------------------------------
void ItemSubMenuDisabled( CEditorUIPanel *pCaller )
{
	CEditorItemBase *pItem = static_cast< CEditorUISubMenu * >( pCaller )->GetItem();
	if ( pItem != NULL )
	{
		pItem->QueueAnimation( ANIM_EDITING_DEACTIVATE );
		pItem->EmitSound( SOUND_EDITING_DEACTIVATE );
	}
}

void FlyoutMenuRevertToDefaultIndex( CEditorUIPanel *pCaller )
{
	static_cast< CEditorUISubMenu * >( pCaller )->RevertToDefaultItemIndex();
}

void ConnectionVisibilityFlyOutItemMouseEnter( CEditorUIPanel *pCaller )
{
	CEditorUISubMenuItem *pMenuItem = static_cast< CEditorUISubMenuItem * >( pCaller );
	pMenuItem->GetParentSubMenu()->SetCheckedItemIndex( pMenuItem->GetMenuItemIndex() );
}

void ConnectionVisibilityFlyOutItemClicked( CEditorUIPanel *pCaller )
{
	CEditorItemBase *pItem = g_ItemManager.GetSelectedItem();
	if ( pItem == NULL )
	{
		return;
	}

	CEditorUISubMenuItem *pMenuItem = static_cast< CEditorUISubMenuItem * >( pCaller );
	CSetConnectionVisibility *pSetVisibility = new CSetConnectionVisibility( pItem, (ConnectionVisibility_t)pMenuItem->GetMenuItemIndex() );
	CActionFactory::Get()->AddAction( pSetVisibility );

	g_ItemManager.EmitSound( SOUND_MENU_FOCUS );
	pMenuItem->GetParentSubMenu()->SetCheckedItemIndex( pMenuItem->GetMenuItemIndex() );
}

//-----------------------------------------------------------------------------
// Purpose: Toggle co-op mode on the chamber doors and puzzle info
//-----------------------------------------------------------------------------
void SetItemCoopProperty( const char *pszItemType, bool bNewState )
{
	QVector< CEditorItemBase * > vItems;
	g_ItemManager.GetItemsOfDataType( pszItemType, vItems );

	CEditorItemBase *pDoor = vItems.last();
	QString strNewValue( bNewState ? "1" : "0" );
	pDoor->SetPropertyValue( ITEM_PROPERTY_DOOR_IS_COOP, strNewValue, true );
}

void CoopMenuItemCallback( CEditorUIPanel *pCaller )
{
	if ( pCaller != NULL )
	{
		CToggleUIItem *pUIToggle = new CToggleUIItem( CoopMenuItemCallback );
		CActionFactory::Get()->AddAction( pUIToggle );
	}
	else
	{
		bool bCurrentCoopState = GetMainWindow()->IsCoop();
		const char *pszEntryDoorName = bCurrentCoopState ? "ITEM_COOP_ENTRY_DOOR" : "ITEM_ENTRY_DOOR";
		SetItemCoopProperty( pszEntryDoorName, !bCurrentCoopState );

		const char *pszExitDoorName = bCurrentCoopState ? "ITEM_COOP_EXIT_DOOR" : "ITEM_EXIT_DOOR";
		SetItemCoopProperty( pszExitDoorName, !bCurrentCoopState );

		GetMainWindow()->SetPuzzleCoopState( !bCurrentCoopState );
	}
}
