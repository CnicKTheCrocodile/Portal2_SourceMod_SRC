//========= Copyright © Valve Corporation, All rights reserved. ============//
//
// Purpose: UI button and menu item callback functions for the Puzzle Maker
//
//==========================================================================//

#ifndef EDITORUICALLBACKS_H
#define EDITORUICALLBACKS_H

#ifdef _WIN32
#pragma once
#endif

class CEditorUIPanel;

void GameViewButtonCallback( CEditorUIPanel *pCaller );
void PreviewButtonCallback( CEditorUIPanel *pCaller );
void UndoButtonCallback( CEditorUIPanel *pCaller );
void RedoButtonCallback( CEditorUIPanel *pCaller );
void ExitButtonCallback( CEditorUIPanel *pCaller );
void SelectAllMenuItemCallback( CEditorUIPanel *pCaller );
void PortalableMenuItemCallback( CEditorUIPanel *pCaller );
void CarveMenuItemCallback( CEditorUIPanel *pCaller );
void ExtrudeMenuItemCallback( CEditorUIPanel *pCaller );
void ConnectToMenuItemCallback( CEditorUIPanel *pCaller );
void DeleteMenuItemCallback( CEditorUIPanel *pCaller );
void MainMenuButtonClickedCallback( CEditorUIPanel *pCaller );
void EditMenuButtonClickedCallback( CEditorUIPanel *pCaller );
void HelpMenuButtonClickedCallback( CEditorUIPanel *pCaller );
void NewChamberMenuItemCallback( CEditorUIPanel *pCaller );
void OpenChamberMenuItemCallback( CEditorUIPanel *pCaller );
void SaveMenuItemCallback( CEditorUIPanel *pCaller );
void SaveAsMenuItemCallback( CEditorUIPanel *pCaller );
void PreviewMenuItemCallback( CEditorUIPanel *pCaller );
void PublishMenuItemCallback( CEditorUIPanel *pCaller );
void ExportMenuItemCallback( CEditorUIPanel *pCaller );
void HintMenuItemCallback( CEditorUIPanel *pCaller );
void KeysMenuItemCallback( CEditorUIPanel *pCaller );
void WikiMenuItemCallback( CEditorUIPanel *pCaller );
void PuzzlemakerHomeItemCallback( CEditorUIPanel *pCaller );
void SelectedItemPropertyToggle( CEditorUIPanel *pCaller, bool bFlip = false );
void ItemPropertyToggleCallback( CEditorUIPanel *pCaller );
void ItemPropertyToggleFlippedCallback( CEditorUIPanel *pCaller );
void DisableOthersMenuItemCallback( CEditorUIPanel *pCaller );
void FlyoutMenuItemCallback( CEditorUIPanel *pCaller );
void TimerMenuItemCallback( CEditorUIPanel *pCaller );
void ConnectionsMenuVisibleCallback( CEditorUIPanel *pCaller );
void ConnectionsMenuItemEnterCallback( CEditorUIPanel *pCaller );
void ConnectionsMenuItemClickedCallback( CEditorUIPanel *pCaller );
void ConnectionsMenuItemLeaveCallback( CEditorUIPanel *pCaller );
void ConnectionsMenuNotVisibleCallback( CEditorUIPanel *pCaller );
void TBeamActivateMenuItemCallback( CEditorUIPanel *pCaller );
void TBeamPolarityMenuItemCallback( CEditorUIPanel *pCaller );
void TBeamConnectionMenuItemClickedCallback( CEditorUIPanel *pCaller );
void ItemSubMenuDisabled( CEditorUIPanel *pCaller );
void FlyoutMenuRevertToDefaultIndex( CEditorUIPanel *pCaller );
void ConnectionVisibilityFlyOutItemMouseEnter( CEditorUIPanel *pCaller );
void ConnectionVisibilityFlyOutItemClicked( CEditorUIPanel *pCaller );
void SetItemCoopProperty( const char *pszItemType, bool bNewState );
void CoopMenuItemCallback( CEditorUIPanel *pCaller );

#endif // EDITORUICALLBACKS_H
