//===== Copyright (c) 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: Implements all the functions exported by the GameUI dll
//
// $NoKeywords: $
//===========================================================================//

#if defined( _WIN32 ) && !defined( _X360 )
#include <windows.h>
#endif
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#if defined( WIN32 )
#include <io.h>
#include <direct.h>
#endif
#include <tier0/dbg.h>

#ifdef SendMessage
#undef SendMessage
#endif
																
#include "filesystem.h"
#include "gameui_interface.h"
#include "sys_utils.h"
#include "string.h"
#include "tier0/icommandline.h"

// interface to engine
#include "engineinterface.h"

#include "vguisystemmoduleloader.h"
#include "bitmap/tgaloader.h"

#include "gameconsole.h"
#include "loadingdialog.h"
#include "cdkeyentrydialog.h"
#include "modinfo.h"
#include "game/client/igameclientexports.h"
#include "materialsystem/imaterialsystem.h"
#include "matchmaking/imatchframework.h"
#include "ixboxsystem.h"
#include "igameuifuncs.h"
#include "ienginevgui.h"

// vgui2 interface
// note that GameUI project uses ..\vgui2\include, not ..\utils\vgui\include
#include "vgui/cursor.h"
#include "tier1/keyvalues.h"
#include "vgui/ilocalize.h"
#include "vgui/ipanel.h"
#include "iloadingdisc.h"
#include "vgui/ischeme.h"
#include "vgui/ivgui.h"
#include "vgui/isystem.h"
#include "vgui/isurface.h"
#include "vgui_controls/menu.h"
#include "vgui_controls/phandle.h"
#include "tier3/tier3.h"
#include "matsys_controls/matsyscontrols.h"
#ifndef NO_STEAM
#include "steam/steam_api.h"
#endif
#include "protocol.h"

#if !defined( NO_STEAM ) && !defined( NO_STEAM_GAMECOORDINATOR )
	#include "econ_ui.h"
#endif

#if defined( SWARM_DLL )

#include "swarm/basemodpanel.h"
#include "swarm/basemodui.h"
typedef BaseModUI::CBaseModPanel UI_BASEMOD_PANEL_CLASS;
inline UI_BASEMOD_PANEL_CLASS & GetUiBaseModPanelClass() { return UI_BASEMOD_PANEL_CLASS::GetSingleton(); }
inline UI_BASEMOD_PANEL_CLASS & ConstructUiBaseModPanelClass() { return * new UI_BASEMOD_PANEL_CLASS(); }
class IMatchExtSwarm *g_pMatchExt = NULL;

#elif defined( PORTAL2 )

#include "portal2/basemodpanel.h"
#include "portal2/basemodui.h"
typedef BaseModUI::CBaseModPanel UI_BASEMOD_PANEL_CLASS;
inline UI_BASEMOD_PANEL_CLASS & GetUiBaseModPanelClass() { return UI_BASEMOD_PANEL_CLASS::GetSingleton(); }
inline UI_BASEMOD_PANEL_CLASS & ConstructUiBaseModPanelClass() { return * new UI_BASEMOD_PANEL_CLASS(); }
class IMatchExtPortal2 *g_pMatchExt = NULL;

#elif defined( PORTAL2_UITEST_DLL )

#include "portal2uitest/basemodpanel.h"
#include "portal2uitest/basemodui.h"
typedef BaseModUI::CBaseModPanel UI_BASEMOD_PANEL_CLASS;
inline UI_BASEMOD_PANEL_CLASS & GetUiBaseModPanelClass() { return UI_BASEMOD_PANEL_CLASS::GetSingleton(); }
inline UI_BASEMOD_PANEL_CLASS & ConstructUiBaseModPanelClass() { return * new UI_BASEMOD_PANEL_CLASS(); }
IMatchExtPortal2 g_MatchExtPortal2;
class IMatchExtPortal2 *g_pMatchExtPortal2 = &g_MatchExtPortal2;

#else

#include "Basepanel.h"
typedef CBasePanel UI_BASEMOD_PANEL_CLASS;
inline UI_BASEMOD_PANEL_CLASS & GetUiBaseModPanelClass() { return *BasePanel(); }
inline UI_BASEMOD_PANEL_CLASS & ConstructUiBaseModPanelClass() { return *BasePanelSingleton(); }

#endif

#ifdef _X360
#include "xbox/xbox_win32stubs.h"
#endif // _GAMECONSOLE

#ifdef _PS3
#include "ps3/ps3_core.h"
#include "ps3/ps3_win32stubs.h"
#include "ps3/saverestore_ps3_api_ui.h"
#endif // _GAMECONSOLE

#include "tier0/dbg.h"
#include "engine/ienginesound.h"
#include "gameui_util.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IEngineVGui *enginevguifuncs = NULL;
#ifdef _X360
IXOnline  *xonline = NULL;			// 360 only
#elif defined( _PS3 )
IPS3SaveRestoreToUI *ps3saveuiapi = NULL;
#endif
vgui::ISurface *enginesurfacefuncs = NULL;

class CGameUI;
CGameUI *g_pGameUI = NULL;

class CLoadingDialog;
vgui::DHANDLE<CLoadingDialog> g_hLoadingDialog;
vgui::VPANEL g_hLoadingBackgroundDialog = NULL;

static CGameUI g_GameUI;

extern void VGui_ClearTransitionVideoPanels();
extern bool VGui_IsPlayingFullScreenVideo();

static IGameClientExports *g_pGameClientExports = NULL;
IGameClientExports *GameClientExports()
{
	return g_pGameClientExports;
}

//-----------------------------------------------------------------------------
// Purpose: singleton accessor
//-----------------------------------------------------------------------------
CGameUI &GameUI()
{
	return g_GameUI;
}

//-----------------------------------------------------------------------------
// Purpose: hack function to give the module loader access to the main panel handle
//			only used in VguiSystemModuleLoader
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
// portal2_src: gameinfo.txt "gameui" "base" -> classic Source menu (CLegacyBasePanel)
// instead of the Portal 2 menu. The Portal 2 menu is still created (other client
// code uses it) but stays hidden and inactive.
//-----------------------------------------------------------------------------
#include "basepanel.h"

static vgui::Panel *g_pCursorKeeper = NULL;
static bool s_bTransitionLoadingDrawn = false; // changelevel "LOADING" already drawn once
static bool s_bWasPlayingLevel = false;
extern bool g_bShowLevelTransitionLoading;
//-----------------------------------------------------------------------------
// Classic GameUI: like Portal 1 / HL2, the main menu runs the background map that matches the
// background picked by the engine from scripts/chapterbackgrounds.txt (portal2_product_1 ->
// maps/portal2_product_1.bsp). Done once, at startup (not after a disconnect).
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
// Classic GameUI menu background, like HL2 / Portal 1: scripts/chapterbackgrounds.txt lists
// "<chapter>" "<background>", one entry is picked at random among the chapters unlocked
// (sv_unlockedchapters), once per session. Image console/<background>, map
// maps/<background>.bsp.
//-----------------------------------------------------------------------------
void GetLegacyMenuBackgroundName( char *pszOut, int nOutSize )
{
	// picked once per session so the image and the background map always match
	static bool s_bPicked = false;
	static char s_szPicked[MAX_PATH] = "";
	if ( s_bPicked )
	{
		V_strncpy( pszOut, s_szPicked, nOutSize );
		return;
	}

	ConVarRef sv_unlockedchapters( "sv_unlockedchapters", true );
	int nUnlocked = sv_unlockedchapters.IsValid() ? sv_unlockedchapters.GetInt() : 1;
	if ( nUnlocked < 1 )
		nUnlocked = 1;

	// random entry among the chapters unlocked (chapter number <= sv_unlockedchapters)
	CUtlVector< CUtlString > candidates;
	KeyValues *pKV = new KeyValues( "chapters" );
	if ( pKV->LoadFromFile( g_pFullFileSystem, "scripts/chapterbackgrounds.txt", "GAME" ) )
	{
		const char *pszFirst = NULL;
		for ( KeyValues *pSub = pKV->GetFirstSubKey(); pSub; pSub = pSub->GetNextKey() )
		{
			const char *pszName = pSub->GetString();
			if ( !pszName[0] )
				continue;
			if ( !pszFirst )
				pszFirst = pszName;
			if ( atoi( pSub->GetName() ) <= nUnlocked )
				candidates.AddToTail( CUtlString( pszName ) );
		}
		if ( !candidates.Count() && pszFirst )
			candidates.AddToTail( CUtlString( pszFirst ) );
	}
	pKV->deleteThis();

	if ( candidates.Count() )
		V_strncpy( s_szPicked, candidates[ RandomInt( 0, candidates.Count() - 1 ) ].Get(), sizeof( s_szPicked ) );
	else
		engine->GetMainMenuBackgroundName( s_szPicked, sizeof( s_szPicked ) ); // no chapterbackgrounds.txt

	s_bPicked = true;
	V_strncpy( pszOut, s_szPicked, nOutSize );
}

static bool s_bLoadingBackgroundMap = false; // classic GameUI: the menu background map is loading

// true if levelName is the main menu background map (portal2_product_1, ...)
static bool IsMenuBackgroundLevel( const char *levelName )
{
	char szBackground[MAX_PATH], szLevel[MAX_PATH];
	szBackground[0] = 0;
	GetLegacyMenuBackgroundName( szBackground, sizeof( szBackground ) );
	V_FileBase( levelName ? levelName : "", szLevel, sizeof( szLevel ) );
	return szBackground[0] && !V_stricmp( szBackground, szLevel );
}

char g_szLegacyLoadingLevel[MAX_PATH] = ""; // map passed to OnLevelLoadingStarted (loadingdialog.cpp)
static float s_flBackgroundMapLaunchTime = -1.0f; // when map_background was sent

// -console / -nostartupmenu: no menu background map at startup (Source 2013 behaviour)
bool NoStartupBackgroundMap()
{
	return CommandLine()->FindParm( "-console" ) || CommandLine()->FindParm( "-nostartupmenu" );
}

// true if a maps/<background>.bsp exists for the menu background
static bool MenuBackgroundMapExists()
{
	char szBackground[MAX_PATH], szMapFile[MAX_PATH];
	szBackground[0] = 0;
	GetLegacyMenuBackgroundName( szBackground, sizeof( szBackground ) );
	if ( !szBackground[0] )
		return false;
	V_snprintf( szMapFile, sizeof( szMapFile ), "maps/%s.bsp", szBackground );
	return g_pFullFileSystem->FileExists( szMapFile, "GAME" );
}

//-----------------------------------------------------------------------------
// Classic GameUI: true while the main menu must stay hidden because its background map exists
// but is not running yet (startup, loading). Without a background .bsp the menu shows at once.
//-----------------------------------------------------------------------------
static bool s_bStartupBackgroundDone = false; // the startup background map is running (or never will)

bool LegacyMenuWaitingForBackgroundMap()
{
	extern bool UseLegacyGameUI();
	if ( !UseLegacyGameUI() || s_bStartupBackgroundDone )
		return false;
	if ( engine->IsLevelMainMenuBackground() || ( engine->IsInGame() && !engine->IsLevelMainMenuBackground() ) )
	{
		// only the startup background is waited for: after a disconnect the menu shows at once
		s_bStartupBackgroundDone = true;
		return false;
	}
	if ( engine->IsInGame() && !engine->IsLevelMainMenuBackground() )
		return false; // playing a real map: pause menu
	if ( !MenuBackgroundMapExists() || NoStartupBackgroundMap() )
	{
		s_bStartupBackgroundDone = true; // no background map will be started: show the menu now
		return false;
	}
	// the background map failed to start: do not keep the menu hidden forever
	if ( s_flBackgroundMapLaunchTime >= 0.0f && !engine->IsConnected() && !engine->IsDrawingLoadingImage() &&
		 Plat_FloatTime() - s_flBackgroundMapLaunchTime > 5.0f )
	{
		s_bStartupBackgroundDone = true;
		return false;
	}
	return true;
}

static void LegacyUpdateBackgroundMap()
{
	static int s_nFrames = 0;
	static bool s_bStartupDone = false;

	bool bConnected = engine->IsConnected() || engine->IsDrawingLoadingImage() || engine->IsInGame();
	bool bLaunch = false;
	if ( !s_bStartupDone )
	{
		if ( bConnected || CommandLine()->FindParm( "+map" ) || CommandLine()->FindParm( "+map_background" ) ||
			 CommandLine()->FindParm( "+load" ) || CommandLine()->FindParm( "+connect" ) ||
			 NoStartupBackgroundMap() ) // -console: no background map, like Source 2013
		{
			s_bStartupDone = true; // the command line starts something else
		}
		else if ( ++s_nFrames > 2 )
		{
			s_bStartupDone = true;
			bLaunch = true;
		}
	}

	if ( !bLaunch )
		return;

	char szBackground[MAX_PATH];
	szBackground[0] = 0;
	GetLegacyMenuBackgroundName( szBackground, sizeof( szBackground ) );
	if ( !szBackground[0] )
		return;

	char szMapFile[MAX_PATH];
	V_snprintf( szMapFile, sizeof( szMapFile ), "maps/%s.bsp", szBackground );
	if ( !g_pFullFileSystem->FileExists( szMapFile, "GAME" ) )
		return; // no map with that name: keep the static background image

	char szCmd[MAX_PATH + 32];
	V_snprintf( szCmd, sizeof( szCmd ), "map_background %s\n", szBackground );
	s_flBackgroundMapLaunchTime = Plat_FloatTime();
	engine->ClientCmd_Unrestricted( szCmd );
}

void EndLevelTransitionLoading()
{
	extern ILoadingDisc *loadingdisc;
	extern void VGui_ShowTransitionFreezeFrame( bool bShow );
	g_bShowLevelTransitionLoading = false;
	if ( loadingdisc )
		loadingdisc->SetLoadingVisible( false );
	VGui_ShowTransitionFreezeFrame( false );
} // classic GameUI: in a level with the menu closed (last frame)
extern bool g_bShowLevelTransitionLoading; // portal2_src: see CGameUI::Initialize

bool UseLegacyGameUI()
{
	static int s_nLegacy = -1;
	if ( s_nLegacy < 0 )
	{
		s_nLegacy = 0;
		KeyValues *pGameInfo = new KeyValues( "GameInfo" );
		if ( g_pFullFileSystem && pGameInfo->LoadFromFile( g_pFullFileSystem, "gameinfo.txt", "MOD" ) )
		{
			const char *pszUI = pGameInfo->GetString( "gameui", "portal2" );
			s_nLegacy = ( !V_stricmp( pszUI, "base" ) || !V_stricmp( pszUI, "legacy" ) ) ? 1 : 0;
		}
		pGameInfo->deleteThis();
		if ( s_nLegacy )
		{
			Msg( "GameUI: classic Source menu (\"gameui\" \"base\" in gameinfo.txt)\n" );
		}
	}
	return s_nLegacy != 0;
}

// The panel that is actually shown (legacy menu or Portal 2 menu)
static vgui::Panel &ActiveUIPanel()
{
	if ( UseLegacyGameUI() )
		return *LegacyBasePanelSingleton();
	return GetUiBaseModPanelClass();
}

vgui::VPANEL GetGameUIBasePanel()
{
	return ActiveUIPanel().GetVPanel();
}

EXPOSE_SINGLE_INTERFACE_GLOBALVAR(CGameUI, IGameUI, GAMEUI_INTERFACE_VERSION, g_GameUI);

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CGameUI::CGameUI()
{
	g_pGameUI = this;
	m_bTryingToLoadFriends = false;
	m_iFriendsLoadPauseFrames = 0;
	m_iGameIP = 0;
	m_iGameConnectionPort = 0;
	m_iGameQueryPort = 0;
	m_bActivatedUI = false;
	m_szPreviousStatusText[0] = 0;
	m_bIsConsoleUI = false;
	m_bHasSavedThisMenuSession = false;
	m_bOpenProgressOnStart = false;
	m_iPlayGameStartupSound = 0;
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CGameUI::~CGameUI()
{
	g_pGameUI = NULL;
}


//-----------------------------------------------------------------------------
// Purpose: Initialization
//-----------------------------------------------------------------------------
void CGameUI::Initialize( CreateInterfaceFn factory )
{
	MEM_ALLOC_CREDIT();
	ConnectTier1Libraries( &factory, 1 );
	ConnectTier2Libraries( &factory, 1 );
	ConVar_Register( FCVAR_CLIENTDLL );
	ConnectTier3Libraries( &factory, 1 );

	enginesound = (IEngineSound *)factory(IENGINESOUND_CLIENT_INTERFACE_VERSION, NULL);
	engine = (IVEngineClient *)factory( VENGINE_CLIENT_INTERFACE_VERSION, NULL );
	bik = (IBik*)factory( BIK_INTERFACE_VERSION, NULL );
#ifdef _PS3
	ps3saveuiapi = (IPS3SaveRestoreToUI*)factory( IPS3SAVEUIAPI_VERSION_STRING, NULL );
#endif

#ifndef NO_STEAM

	#ifndef _PS3
	SteamAPI_InitSafe();
	#endif

	steamapicontext->Init();

#endif

	CGameUIConVarRef var( "gameui_xbox" );
	m_bIsConsoleUI = var.IsValid() && var.GetBool();

	vgui::VGui_InitInterfacesList( "GameUI", &factory, 1 );
	vgui::VGui_InitMatSysInterfacesList( "GameUI", &factory, 1 );

	// load localization file
	g_pVGuiLocalize->AddFile( "Resource/gameui_%language%.txt", "GAME", true );

	// load mod info
	ModInfo().LoadCurrentGameInfo();

	// load localization file for kb_act.lst
	g_pVGuiLocalize->AddFile( "Resource/valve_%language%.txt", "GAME", true );

	// mod localization (resource/<moddir>_<language>.txt, e.g. mod_portal2_english.txt):
	// english first so a missing language file still gives the english strings
	{
		char szModDir[MAX_PATH], szFile[MAX_PATH];
		V_FileBase( engine->GetGameDirectory(), szModDir, sizeof( szModDir ) );
		V_snprintf( szFile, sizeof( szFile ), "Resource/%s_english.txt", szModDir );
		g_pVGuiLocalize->AddFile( szFile, "GAME", true );
		V_snprintf( szFile, sizeof( szFile ), "Resource/%s_%%language%%.txt", szModDir );
		g_pVGuiLocalize->AddFile( szFile, "GAME", true );
	}

	bool bFailed = false;
	enginevguifuncs = (IEngineVGui *)factory( VENGINE_VGUI_VERSION, NULL );
	enginesurfacefuncs = (vgui::ISurface *)factory(VGUI_SURFACE_INTERFACE_VERSION, NULL);
	gameuifuncs = (IGameUIFuncs *)factory( VENGINE_GAMEUIFUNCS_VERSION, NULL );
	xboxsystem = (IXboxSystem *)factory( XBOXSYSTEM_INTERFACE_VERSION, NULL );
#ifdef _X360
	xonline = (IXOnline *)factory( XONLINE_INTERFACE_VERSION, NULL );
#endif
#ifdef SWARM_DLL
	g_pMatchExt = ( IMatchExtSwarm * ) factory( IMATCHEXT_SWARM_INTERFACE, NULL );
#endif
	bFailed = !enginesurfacefuncs || !gameuifuncs || !enginevguifuncs ||
		!xboxsystem ||
#ifdef _X360
		!xonline ||
#endif
#ifdef SWARM_DLL
		!g_pMatchExt ||
#endif
		!g_pMatchFramework;
	if ( bFailed )
	{
		Error( "CGameUI::Initialize() failed to get necessary interfaces\n" );
	}

	// setup base panel
	UI_BASEMOD_PANEL_CLASS& factoryBasePanel = ConstructUiBaseModPanelClass(); // explicit singleton instantiation

	factoryBasePanel.SetBounds( 0, 0, 640, 480 );
	factoryBasePanel.SetPaintBorderEnabled( false );
	factoryBasePanel.SetPaintBackgroundEnabled( true );
	factoryBasePanel.SetPaintEnabled( true );
	factoryBasePanel.SetVisible( true );

	factoryBasePanel.SetMouseInputEnabled( IsPC() );

	// portal2_src: classic Source menu
	if ( UseLegacyGameUI() )
	{
		factoryBasePanel.SetVisible( false );
		factoryBasePanel.SetMouseInputEnabled( false );

		CLegacyBasePanel *pLegacy = LegacyBasePanelSingleton();
		pLegacy->SetBounds( 0, 0, 640, 480 );
		pLegacy->SetPaintBorderEnabled( false );
		pLegacy->SetPaintBackgroundEnabled( true );
		pLegacy->SetPaintEnabled( true );
		pLegacy->SetVisible( true );
		pLegacy->SetMouseInputEnabled( IsPC() );
	}
	// factoryBasePanel.SetKeyBoardInputEnabled( IsPC() );
	factoryBasePanel.SetKeyBoardInputEnabled( true );

	vgui::VPANEL rootpanel = enginevguifuncs->GetPanel( PANEL_GAMEUIDLL );
	if ( UseLegacyGameUI() )
	{
		// portal2_src: keep the Portal 2 panel (still needed by client code) under a permanently
		// hidden holder so that it and its windows can never show up or take the mouse
		vgui::Panel *pHiddenHolder = new vgui::Panel( NULL, "HiddenPortal2GameUI" );
		pHiddenHolder->SetParent( rootpanel );
		pHiddenHolder->SetVisible( false );
		pHiddenHolder->SetMouseInputEnabled( false );
		pHiddenHolder->SetKeyBoardInputEnabled( false );
		factoryBasePanel.SetParent( pHiddenHolder );

		LegacyBasePanelSingleton()->SetParent( rootpanel ); // classic Source menu

		// portal2_src: the Portal 2 surface shows the cursor only while a visible *popup* accepts
		// mouse input (the Portal 2 menu windows are popups, the classic menu panel is not).
		// A 1x1 invisible popup child of the classic menu keeps the cursor while the menu is shown.
		// It covers the whole screen behind every other popup, so that the background area has a
		// panel with an arrow cursor under the mouse (the cursor flickered over the background).
		vgui::Panel *pCursorKeeper = new vgui::Panel( NULL, "CursorKeeper" );
		g_pCursorKeeper = pCursorKeeper;
		pCursorKeeper->SetParent( LegacyBasePanelSingleton() );
		pCursorKeeper->SetBounds( 0, 0, 1, 1 );
		pCursorKeeper->SetPaintEnabled( false );
		pCursorKeeper->SetPaintBackgroundEnabled( false );
		pCursorKeeper->SetPaintBorderEnabled( false );
		pCursorKeeper->MakePopup( false, false );
		pCursorKeeper->SetMouseInputEnabled( true );
		pCursorKeeper->SetKeyBoardInputEnabled( false );
		pCursorKeeper->SetCursor( vgui::dc_arrow );
		pCursorKeeper->SetVisible( true );
		vgui::surface()->MovePopupToBack( pCursorKeeper->GetVPanel() );
	}
	else
	{
		factoryBasePanel.SetParent( rootpanel );
	}
}

void CGameUI::PostInit()
{
	if ( IsGameConsole() )
	{
		enginesound->PrecacheSound( "UI/buttonrollover.wav", true, true );
		enginesound->PrecacheSound( "UI/buttonclick.wav", true, true );
		enginesound->PrecacheSound( "UI/buttonclickrelease.wav", true, true );
		enginesound->PrecacheSound( "UI/menu_accept.wav", true, true );
		enginesound->PrecacheSound( "UI/menu_focus.wav", true, true );
		enginesound->PrecacheSound( "UI/menu_invalid.wav", true, true );
		enginesound->PrecacheSound( "UI/menu_back.wav", true, true );
		enginesound->PrecacheSound( "UI/menu_countdown.wav", true, true );
		enginesound->PrecacheSound( "UI/ui_menu_flip_single_01.wav", true, true );
		enginesound->PrecacheSound( "UI/ui_menu_flip_single_02.wav", true, true );
	}

#ifdef GAMEUI_BASEMODPANEL_VGUI
	// to know once client dlls have been loaded
	BaseModUI::CUIGameData::Get()->OnGameUIPostInit();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Sets the specified panel as the background panel for the loading
//		dialog.  If NULL, default background is used.  If you set a panel,
//		it should be full-screen with an opaque background, and must be a VGUI popup.
//-----------------------------------------------------------------------------
void CGameUI::SetLoadingBackgroundDialog( vgui::VPANEL panel )
{
	g_hLoadingBackgroundDialog = panel;
}

//-----------------------------------------------------------------------------
// Purpose: connects to client interfaces
//-----------------------------------------------------------------------------
void CGameUI::Connect( CreateInterfaceFn gameFactory )
{
	g_pGameClientExports = (IGameClientExports *)gameFactory(GAMECLIENTEXPORTS_INTERFACE_VERSION, NULL);

	if (!g_pGameClientExports)
	{
		Error("CGameUI::Initialize() failed to get necessary interfaces\n");
	}

	m_GameFactory = gameFactory;
}

//-----------------------------------------------------------------------------
// Purpose: Callback function; sends platform Shutdown message to specified window
//-----------------------------------------------------------------------------
int __stdcall SendShutdownMsgFunc(WHANDLE hwnd, int lparam)
{
	Sys_PostMessage(hwnd, Sys_RegisterWindowMessage("ShutdownValvePlatform"), 0, 1);
	return 1;
}

//-----------------------------------------------------------------------------
// Purpose: Searches for GameStartup*.mp3 files in the sound/ui folder and plays one
//-----------------------------------------------------------------------------
static int s_nStartupMusicGUID = 0; // classic GameUI startup music (sound/ui/gamestartup*)

//-----------------------------------------------------------------------------
// Startup music: follow snd_musicvolume while it plays, stop it when a real map starts
//-----------------------------------------------------------------------------
static void UpdateStartupMusic()
{
	if ( !s_nStartupMusicGUID )
		return;
	if ( !enginesound->IsSoundStillPlaying( s_nStartupMusicGUID ) )
	{
		s_nStartupMusicGUID = 0;
		return;
	}
	if ( engine->IsInGame() && !engine->IsLevelMainMenuBackground() )
	{
		enginesound->StopSoundByGuid( s_nStartupMusicGUID, true );
		s_nStartupMusicGUID = 0;
		return;
	}
	static ConVarRef snd_musicvolume( "snd_musicvolume" );
	if ( snd_musicvolume.IsValid() )
		enginesound->SetVolumeByGuid( s_nStartupMusicGUID, snd_musicvolume.GetFloat() );
}

void CGameUI::PlayGameStartupSound()
{
#if defined( LEFT4DEAD )
	// L4D not using this path, L4D UI now handling with background menu movies
	return;
#endif

	if ( IsGameConsole() )
		return;

	if ( CommandLine()->FindParm( "-nostartupsound" ) )
		return;

	FileFindHandle_t fh;

	CUtlVector<char *> fileNames;

	char path[ 512 ];
	Q_snprintf( path, sizeof( path ), "sound/ui/gamestartup*.*" ); // .mp3 or .wav
	Q_FixSlashes( path );

	char const *fn = g_pFullFileSystem->FindFirstEx( path, "GAME", &fh );
	if ( fn )
	{
		do
		{
			char ext[ 10 ];
			Q_ExtractFileExtension( fn, ext, sizeof( ext ) );

			if ( !Q_stricmp( ext, "mp3" ) || !Q_stricmp( ext, "wav" ) )
			{
				char temp[ 512 ];
				Q_snprintf( temp, sizeof( temp ), "ui/%s", fn );

				char *found = new char[ strlen( temp ) + 1 ];
				Q_strncpy( found, temp, strlen( temp ) + 1 );

				Q_FixSlashes( found );
				fileNames.AddToTail( found );
			}
	
			fn = g_pFullFileSystem->FindNext( fh );

		} while ( fn );

		g_pFullFileSystem->FindClose( fh );
	}

	// FindFirst does not list the files packed in a .vpk (pak01_dir.vpk): look for the usual
	// names directly, FileExists does see the .vpk content
	if ( !fileNames.Count() )
	{
		static const char *s_pszExts[] = { "mp3", "wav" };
		for ( int i = 0; i <= 20; ++i )
		{
			for ( int e = 0; e < ARRAYSIZE( s_pszExts ); ++e )
			{
				char temp[ 512 ];
				if ( i == 0 )
					Q_snprintf( temp, sizeof( temp ), "ui/gamestartup.%s", s_pszExts[e] );
				else
					Q_snprintf( temp, sizeof( temp ), "ui/gamestartup%d.%s", i, s_pszExts[e] );
				char full[ 512 ];
				Q_snprintf( full, sizeof( full ), "sound/%s", temp );
				if ( g_pFullFileSystem->FileExists( full, "GAME" ) )
				{
					char *found = new char[ strlen( temp ) + 1 ];
					Q_strncpy( found, temp, strlen( temp ) + 1 );
					fileNames.AddToTail( found );
				}
			}
		}
	}

	if ( !fileNames.Count() )
		DevMsg( "Startup music: no sound/ui/gamestartup*.mp3 or .wav found\n" );

	// did we find any?
	if ( fileNames.Count() > 0 )
	{
		int index = Plat_MSTime() % fileNames.Count();

		if ( fileNames.IsValidIndex( index ) && fileNames[index] )
		{
			char found[ 512 ];

			// played as music, like the Portal 2 menu music: streamed ("*#"), volume follows
			// snd_musicvolume (kept up to date in RunFrame)
			Q_snprintf( found, sizeof( found ), "*#%s", fileNames[index] );

			DevMsg( "Startup music: %s\n", fileNames[index] );
			enginesound->PrecacheSound( found, true, true );
			static ConVarRef snd_musicvolume( "snd_musicvolume" );
			float flVolume = snd_musicvolume.IsValid() ? snd_musicvolume.GetFloat() : 1.0f;
			s_nStartupMusicGUID = enginesound->EmitAmbientSound( found, flVolume );
		}

		fileNames.PurgeAndDeleteElements();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Called to setup the game UI
//-----------------------------------------------------------------------------
void CGameUI::Start()
{
	// determine Steam location for configuration
	if ( !FindPlatformDirectory( m_szPlatformDir, sizeof( m_szPlatformDir ) ) )
		return;

	if ( IsPC() )
	{
		// setup config file directory
		char szConfigDir[512];
		Q_strncpy( szConfigDir, m_szPlatformDir, sizeof( szConfigDir ) );
		Q_strncat( szConfigDir, "config", sizeof( szConfigDir ), COPY_ALL_CHARACTERS );

		Msg( "Steam config directory: %s\n", szConfigDir );

		g_pFullFileSystem->AddSearchPath(szConfigDir, "CONFIG");
		g_pFullFileSystem->CreateDirHierarchy("", "CONFIG");

		// user dialog configuration
		vgui::system()->SetUserConfigFile("InGameDialogConfig.vdf", "CONFIG");

		g_pFullFileSystem->AddSearchPath( "platform", "PLATFORM" );
	}

	// localization
	g_pVGuiLocalize->AddFile( "Resource/platform_%language%.txt");
	g_pVGuiLocalize->AddFile( "Resource/vgui_%language%.txt");

	Sys_SetLastError( SYS_NO_ERROR );

	if ( IsPC() )
	{

		// Delay playing the startup music until two frames
		// this allows cbuf commands that occur on the first frame that may start a map
		m_iPlayGameStartupSound = 2;

		// now we are set up to check every frame to see if we can friends/server browser
		m_bTryingToLoadFriends = true;
		m_iFriendsLoadPauseFrames = 1;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Validates the user has a cdkey in the registry
//-----------------------------------------------------------------------------
void CGameUI::ValidateCDKey()
{
}

//-----------------------------------------------------------------------------
// Purpose: Finds which directory the platform resides in
// Output : Returns true on success, false on failure.
//-----------------------------------------------------------------------------
bool CGameUI::FindPlatformDirectory(char *platformDir, int bufferSize)
{
	platformDir[0] = '\0';

	if ( platformDir[0] == '\0' )
	{
		// we're not under steam, so setup using path relative to game
		if ( IsPC() )
		{
#ifdef IS_WINDOWS_PC
			if ( ::GetModuleFileName( ( HINSTANCE )GetModuleHandle( NULL ), platformDir, bufferSize ) )
#else
			if ( getcwd( platformDir, bufferSize ) )
#endif
			{
				V_AppendSlash( platformDir, bufferSize );
				Q_strncat(platformDir, "platform", bufferSize, COPY_ALL_CHARACTERS );
				V_AppendSlash( platformDir, bufferSize );
				return true;
			}
		}
		else
		{
			// xbox fetches the platform path from exisiting platform search path
			// path to executeable is not correct for xbox remote configuration
			if ( g_pFullFileSystem->GetSearchPath( "PLATFORM", false, platformDir, bufferSize ) )
			{
				char *pSeperator = strchr( platformDir, ';' );
				if ( pSeperator )
					*pSeperator = '\0';
				return true;
			}
		}
	
		Error( "Unable to determine platform directory\n" );
		return false;
	}
	
	return (platformDir[0] != 0);
}

//-----------------------------------------------------------------------------
// Purpose: Called to Shutdown the game UI system
//-----------------------------------------------------------------------------
void CGameUI::Shutdown()
{
#ifdef GAMEUI_BASEMODPANEL_VGUI
	BaseModUI::CUIGameData::Shutdown();
#endif

	// notify all the modules of Shutdown
	g_VModuleLoader.ShutdownPlatformModules();

	// unload the modules them from memory
	g_VModuleLoader.UnloadPlatformModules();

	ModInfo().FreeModInfo();
	
#ifndef NO_STEAM
	steamapicontext->Clear();
#endif
	
	ConVar_Unregister();
	DisconnectTier3Libraries();
	DisconnectTier2Libraries();
	DisconnectTier1Libraries();
}

//-----------------------------------------------------------------------------
// Purpose: just wraps an engine call to activate the gameUI
//-----------------------------------------------------------------------------
void CGameUI::ActivateGameUI()
{
	engine->ExecuteClientCmd("gameui_activate");
	// Lock the UI to a particular player
	SetGameUIActiveSplitScreenPlayerSlot( engine->GetActiveSplitScreenPlayerSlot() );
}

//-----------------------------------------------------------------------------
// Purpose: just wraps an engine call to hide the gameUI
//-----------------------------------------------------------------------------
void CGameUI::HideGameUI()
{
	engine->ExecuteClientCmd("gameui_hide");
}

//-----------------------------------------------------------------------------
// Purpose: Toggle allowing the engine to hide the game UI with the escape key
//-----------------------------------------------------------------------------
void CGameUI::PreventEngineHideGameUI()
{
	engine->ExecuteClientCmd("gameui_preventescape");
}

//-----------------------------------------------------------------------------
// Purpose: Toggle allowing the engine to hide the game UI with the escape key
//-----------------------------------------------------------------------------
void CGameUI::AllowEngineHideGameUI()
{
	engine->ExecuteClientCmd("gameui_allowescape");
}

//-----------------------------------------------------------------------------
// Purpose: Activate the game UI
//-----------------------------------------------------------------------------
void CGameUI::OnGameUIActivated()
{
	bool bWasActive = m_bActivatedUI;
	m_bActivatedUI = true;
	materials->OnDebugEvent( "CGameUI::OnGameUIActivated" );

	// Lock the UI to a particular player
	if ( !bWasActive )
	{
		SetGameUIActiveSplitScreenPlayerSlot( engine->GetActiveSplitScreenPlayerSlot() );
	}

	// portal2_src: with the classic GameUI only the scripted voices (VO / choreo) are paused,
	// music and other game sounds keep playing. The engine pauses every sound unless
	// snd_pause_all is 0 (engine ConVar, looked up at runtime).
	if ( UseLegacyGameUI() )
	{
		static bool s_bWarned = false;
		ConVarRef snd_pause_all( "snd_pause_all", true );
		if ( snd_pause_all.IsValid() )
		{
			snd_pause_all.SetValue( 0 );
		}
		else if ( !s_bWarned )
		{
			s_bWarned = true;
			Warning( "GameUI: snd_pause_all not found, all sounds will be paused with the menu\n" );
		}
	}

	// pause the server in case it is pausable
	engine->ClientCmd_Unrestricted( "setpause nomsg" );

	SetSavedThisMenuSession( false );

	vgui::Panel &ui = ActiveUIPanel(); // portal2_src
	bool bNeedActivation = true;
	if ( ui.IsVisible() )
	{
		// Already visible, maybe don't need activation
		if ( ( !IsInLevel() && IsInBackgroundLevel() ) || ( !IsGameConsole() && !IsInLevel() ) )
		{
			bNeedActivation = false;
		}
	}
	if ( bNeedActivation )
	{
		if ( UseLegacyGameUI() )
		{
			if ( !g_bShowLevelTransitionLoading ) // changelevel: keep the frozen frame + "LOADING", no menu
				LegacyBasePanel()->SetVisible( true );
			LegacyBasePanel()->OnGameUIActivated();
		}
		else
			GetUiBaseModPanelClass().OnGameUIActivated();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Hides the game ui, in whatever state it's in
//-----------------------------------------------------------------------------
void CGameUI::OnGameUIHidden()
{
	bool bWasActive = m_bActivatedUI;
	m_bActivatedUI = false;

	// unpause the game when leaving the UI
	engine->ClientCmd_Unrestricted( "unpause nomsg" );

	if ( UseLegacyGameUI() )
	{
		LegacyBasePanel()->OnGameUIHidden();
		// portal2_src: the Portal 2 engine does not hide the GameUI panel itself (BaseModUI did),
		// a visible menu panel keeps the cursor and blocks mouse look in game
		LegacyBasePanel()->SetVisible( false );
	}
	else
		GetUiBaseModPanelClass().OnGameUIHidden();

#if !defined( NO_STEAM ) && !defined( NO_STEAM_GAMECOORDINATOR )
	// Tell the econ UI to close
	EconUI()->CloseEconUI();
#endif

	// Restore to default
	if ( bWasActive )
	{
		SetGameUIActiveSplitScreenPlayerSlot( 0 );
	}
}

//-----------------------------------------------------------------------------
// Purpose: paints all the vgui elements
//-----------------------------------------------------------------------------
void CGameUI::RunFrame()
{
	if ( IsGameConsole() && m_bOpenProgressOnStart )
	{
		StartProgressBar();
		m_bOpenProgressOnStart = false;
	}

	int wide, tall;
#if defined( TOOLFRAMEWORK_VGUI_REFACTOR )
	// resize the background panel to the screen size
	vgui::VPANEL clientDllPanel = enginevguifuncs->GetPanel( PANEL_ROOT );

	int x, y;
	vgui::ipanel()->GetPos( clientDllPanel, x, y );
	vgui::ipanel()->GetSize( clientDllPanel, wide, tall );
	staticPanel->SetBounds( x, y, wide,tall );
#else
	vgui::surface()->GetScreenSize(wide, tall);

	ActiveUIPanel().SetSize(wide, tall);
#endif

	// portal2_src: the classic Source menu must cover the whole screen
	if ( UseLegacyGameUI() )
	{
		int nScreenWide, nScreenTall;
		vgui::surface()->GetScreenSize( nScreenWide, nScreenTall );
		LegacyBasePanel()->SetBounds( 0, 0, nScreenWide, nScreenTall );

		// remember if the player was in a level with the menu closed: a load that starts from
		// that state is a changelevel / level transition (the engine may activate the GameUI
		// right before calling OnLevelLoadingStarted, so m_bActivatedUI alone is not enough)
		s_bWasPlayingLevel = IsInLevel() && !LegacyBasePanel()->IsVisible() && !g_bShowLevelTransitionLoading;

		// portal2_src: full screen cursor keeper, always kept behind the other popups
		// (clicking on it raises it, push it back so it never hides the menu or dialogs)
		LegacyUpdateBackgroundMap();

		// the menu background map must keep running (Portal 1): never leave it paused
		if ( engine->IsLevelMainMenuBackground() && engine->IsPaused() )
			engine->ClientCmd_Unrestricted( "unpause\n" );

		if ( g_pCursorKeeper )
		{
			g_pCursorKeeper->SetBounds( 0, 0, nScreenWide, nScreenTall );
			if ( vgui::surface()->GetPopupCount() > 0 && vgui::surface()->GetPopup( 0 ) != g_pCursorKeeper->GetVPanel() )
				vgui::surface()->MovePopupToBack( g_pCursorKeeper->GetVPanel() );
		}


		// portal2_src: no per-frame SetVisible/MoveToFront here anymore. Toggling the Portal 2
		// panel and re-raising the menu every frame made the cursor flicker and kept the mouse
		// captured in game. The Portal 2 panel now lives under a hidden holder (see Initialize).
	}

	// Run frames
	g_VModuleLoader.RunFrame();

	if ( UseLegacyGameUI() )
		LegacyBasePanel()->RunFrame();
	else
		GetUiBaseModPanelClass().RunFrame();

	UpdateStartupMusic();

	// Play the start-up music the first time we run frame
	// (classic GameUI: wait until the menu background map is running, its load would stop it)
	if ( IsPC() && m_iPlayGameStartupSound > 0 && !UseLegacyGameUI() )
		m_iPlayGameStartupSound = 0; // Portal 2 menu: it plays its own menu music
	if ( IsPC() && m_iPlayGameStartupSound > 0 && UseLegacyGameUI() && MenuBackgroundMapExists() && !NoStartupBackgroundMap() )
		m_iPlayGameStartupSound = 0; // a background map has its own sounds: no gamestartup music
	if ( IsPC() && m_iPlayGameStartupSound > 0 && !LegacyMenuWaitingForBackgroundMap() )
	{
		m_iPlayGameStartupSound--;
		if ( !m_iPlayGameStartupSound )
		{
			PlayGameStartupSound();
		}
	}

	if ( IsPC() && m_bTryingToLoadFriends && m_iFriendsLoadPauseFrames-- < 1  )
	{
		// we got the mutex, so load Friends/Serverbrowser
		// clear the loading flag
		m_bTryingToLoadFriends = false;
		g_VModuleLoader.LoadPlatformModules(&m_GameFactory, 1, false);

		// notify the game of our game name
		const char *fullGamePath = engine->GetGameDirectory();
		const char *pathSep = strrchr( fullGamePath, '/' );
		if ( !pathSep )
		{
			pathSep = strrchr( fullGamePath, '\\' );
		}
		if ( pathSep )
		{
			KeyValues *pKV = new KeyValues("ActiveGameName" );
			pKV->SetString( "name", pathSep + 1 );
			pKV->SetInt( "appid", engine->GetAppID() );
			KeyValues *modinfo = new KeyValues("ModInfo");
			if ( modinfo->LoadFromFile( g_pFullFileSystem, "gameinfo.txt" ) )
			{
				pKV->SetString( "game", modinfo->GetString( "game", "" ) );
			}
			modinfo->deleteThis();
			
			g_VModuleLoader.PostMessageToAllModules( pKV );
		}

		// notify the ui of a game connect if we're already in a game
		if (m_iGameIP)
		{
			SendConnectedToGameMessage();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Called when the game connects to a server
//-----------------------------------------------------------------------------
void CGameUI::OLD_OnConnectToServer(const char *game, int IP, int port)
{
	// Nobody should use this anymore because the query port and the connection port can be different.
	// Use OnConnectToServer2 instead.
	Assert( false );
	OnConnectToServer2( game, IP, port, port );
}

//-----------------------------------------------------------------------------
// Purpose: Called when the game connects to a server
//-----------------------------------------------------------------------------
void CGameUI::OnConnectToServer2(const char *game, int IP, int connectionPort, int queryPort)
{
	m_iGameIP = IP;
	m_iGameConnectionPort = connectionPort;
	m_iGameQueryPort = queryPort;

	SendConnectedToGameMessage();
}


void CGameUI::SendConnectedToGameMessage()
{
	MEM_ALLOC_CREDIT();
	KeyValues *kv = new KeyValues( "ConnectedToGame" );
	kv->SetInt( "ip", m_iGameIP );
	kv->SetInt( "connectionport", m_iGameConnectionPort );
	kv->SetInt( "queryport", m_iGameQueryPort );

	g_VModuleLoader.PostMessageToAllModules( kv );
}



//-----------------------------------------------------------------------------
// Purpose: Called when the game disconnects from a server
//-----------------------------------------------------------------------------
void CGameUI::OnDisconnectFromServer( uint8 eSteamLoginFailure )
{
	m_iGameIP = 0;
	m_iGameConnectionPort = 0;
	m_iGameQueryPort = 0;

	VGui_ClearTransitionVideoPanels();

	if ( g_hLoadingBackgroundDialog )
	{
		vgui::ivgui()->PostMessage( g_hLoadingBackgroundDialog, new KeyValues("DisconnectedFromGame"), NULL );
	}

	g_VModuleLoader.PostMessageToAllModules(new KeyValues("DisconnectedFromGame"));

	if ( eSteamLoginFailure == STEAMLOGINFAILURE_NOSTEAMLOGIN )
	{
		if ( g_hLoadingDialog )
		{
			g_hLoadingDialog->DisplayNoSteamConnectionError();
		}
	}
	else if ( eSteamLoginFailure == STEAMLOGINFAILURE_VACBANNED )
	{
		if ( g_hLoadingDialog )
		{
			g_hLoadingDialog->DisplayVACBannedError();
		}
	}
	else if ( eSteamLoginFailure == STEAMLOGINFAILURE_LOGGED_IN_ELSEWHERE )
	{
		if ( g_hLoadingDialog )
		{
			g_hLoadingDialog->DisplayLoggedInElsewhereError();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: activates the loading dialog on level load start
//-----------------------------------------------------------------------------
void CGameUI::OnLevelLoadingStarted( const char *levelName, bool bShowProgressDialog )
{
	g_VModuleLoader.PostMessageToAllModules( new KeyValues( "LoadingStarted" ) );
	V_strncpy( g_szLegacyLoadingLevel, levelName ? levelName : "", sizeof( g_szLegacyLoadingLevel ) );

	if ( UseLegacyGameUI() )
	{
		// Level change from inside a level (changelevel / transition) with the menu closed:
		// like Portal 1, keep the menu hidden and show "LOADING" in the middle of the screen.
		// (IsInLevel() is already false at this point, the menu state is what tells them apart)
		extern bool g_bShowLevelTransitionLoading;
		extern ILoadingDisc *loadingdisc;
		// solo only: a coop level change keeps its own Portal 2 transition (video / waiting for
		// the partner), not the solo "LOADING" over the frozen frame
		char szNextLevel[MAX_PATH];
		V_FileBase( levelName ? levelName : "", szNextLevel, sizeof( szNextLevel ) );
		bool bMultiplayerLevel = engine->GetMaxClients() > 1 || !V_strnicmp( szNextLevel, "mp_", 3 );
		if ( s_bWasPlayingLevel && bMultiplayerLevel )
		{
			s_bWasPlayingLevel = false;
		}
		if ( s_bWasPlayingLevel )
		{
			s_bWasPlayingLevel = false;
			s_bTransitionLoadingDrawn = false;
			g_bShowLevelTransitionLoading = true;
			extern char g_szLevelTransitionTarget[MAX_PATH];
			V_strncpy( g_szLevelTransitionTarget, levelName ? levelName : "", sizeof( g_szLevelTransitionTarget ) );
			LegacyBasePanel()->SetVisible( false );
			extern void VGui_ShowTransitionFreezeFrame( bool bShow );
			VGui_ShowTransitionFreezeFrame( true ); // keep the last frame behind "LOADING"
			if ( loadingdisc )
				loadingdisc->SetLoadingVisible( true );
		}
		LegacyBasePanel()->OnLevelLoadingStarted( levelName, bShowProgressDialog );
	}
	else
		GetUiBaseModPanelClass().OnLevelLoadingStarted( levelName, bShowProgressDialog );
	// Classic GameUI: the menu background map loads without the progress dialog (Portal 1)
	s_bLoadingBackgroundMap = UseLegacyGameUI() && !g_bShowLevelTransitionLoading && IsMenuBackgroundLevel( levelName );
	if ( !s_bLoadingBackgroundMap )
		ShowLoadingBackgroundDialog();

	// Classic GameUI: a map started from the menu always shows the progress dialog (Portal 1),
	// Portal 2 does not ask for it because its menu draws its own loading screen
	if ( bShowProgressDialog || ( UseLegacyGameUI() && !g_bShowLevelTransitionLoading ) )
	{
		StartProgressBar();
	}

	// Don't play the start game sound if this happens before we get to the first frame
	// (except for the classic GameUI menu background map: the music plays once it runs)
	if ( !s_bLoadingBackgroundMap )
		m_iPlayGameStartupSound = 0;
}

//-----------------------------------------------------------------------------
// Purpose: closes any level load dialog
//-----------------------------------------------------------------------------
void CGameUI::OnLevelLoadingFinished(bool bError, const char *failureReason, const char *extendedReason)
{
	s_bLoadingBackgroundMap = false;
	StopProgressBar( bError, failureReason, extendedReason );

	// notify all the modules
	g_VModuleLoader.PostMessageToAllModules( new KeyValues( "LoadingFinished" ) );

	HideLoadingBackgroundDialog();

	if ( UseLegacyGameUI() )
	{
		LegacyBasePanel()->OnLevelLoadingFinished();

		extern bool g_bShowLevelTransitionLoading;
		extern ILoadingDisc *loadingdisc;
		// a changelevel is several load steps (disconnect, then connect to the new map): the
		// freeze frame + "LOADING" stay until the new map is in game (RunFrame), or on error
		if ( g_bShowLevelTransitionLoading && bError )
			EndLevelTransitionLoading();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Updates progress bar
// Output : Returns true if screen should be redrawn
//-----------------------------------------------------------------------------
bool CGameUI::UpdateProgressBar(float progress, const char *statusText)
{
	if ( UseLegacyGameUI() )
	{
		extern bool g_bShowLevelTransitionLoading;
		bool bRedraw = LegacyBasePanel()->UpdateProgressBar( progress, statusText );
		if ( ContinueProgressBar( progress ) )		// Portal 1 progress dialog
			bRedraw = true;
		if ( SetProgressBarStatusText( statusText ) )
			bRedraw = true;
		if ( g_bShowLevelTransitionLoading && LegacyBasePanel()->IsVisible() )
			LegacyBasePanel()->SetVisible( false ); // the engine may activate the GameUI during the load
		if ( g_bShowLevelTransitionLoading )
		{
			// changelevel: repaint only once so "LOADING" is drawn over the frozen frame. Every
			// later repaint during the load clears the screen to black (Portal 1 keeps the frame).
			// the last frame is drawn by the freeze frame panel, repainting is safe now
			s_bTransitionLoadingDrawn = true;
			return true;
		}
		return bRedraw;
	}
	return GetUiBaseModPanelClass().UpdateProgressBar(progress, statusText);
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGameUI::SetProgressLevelName( const char *levelName )
{
	MEM_ALLOC_CREDIT();
	if ( g_hLoadingBackgroundDialog )
	{
		KeyValues *pKV = new KeyValues( "ProgressLevelName" );
		pKV->SetString( "levelName", levelName );
		vgui::ivgui()->PostMessage( g_hLoadingBackgroundDialog, pKV, NULL );
	}

	if ( g_hLoadingDialog.Get() )
	{
		// TODO: g_hLoadingDialog->SetLevelName( levelName );
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGameUI::StartProgressBar()
{
	// changelevel / transition: Portal 1 shows only "LOADING" over the frozen frame, no dialog
	if ( g_bShowLevelTransitionLoading || s_bLoadingBackgroundMap )
		return;

	// Classic GameUI: Portal 1 style "LOADING..." dialog with a progress bar
	// (the Portal 2 menu draws its own loading screen, so this stays empty for it)
	if ( !UseLegacyGameUI() )
		return;

	if ( !g_hLoadingDialog.Get() )
	{
		g_hLoadingDialog = new CLoadingDialog( LegacyBasePanel() );
	}

	m_szPreviousStatusText[0] = 0;
	g_hLoadingDialog->SetProgressPoint( 0.0f );
	g_hLoadingDialog->Open();
}

//-----------------------------------------------------------------------------
// Purpose: returns true if the screen should be updated
//-----------------------------------------------------------------------------
bool CGameUI::ContinueProgressBar( float progressFraction )
{
	if (!g_hLoadingDialog.Get())
		return false;

	g_hLoadingDialog->Activate();
	return g_hLoadingDialog->SetProgressPoint(progressFraction);
}

//-----------------------------------------------------------------------------
// Purpose: stops progress bar, displays error if necessary
//-----------------------------------------------------------------------------
void CGameUI::StopProgressBar(bool bError, const char *failureReason, const char *extendedReason)
{
	if (!g_hLoadingDialog.Get())
		return;

	if ( !IsGameConsole() && bError )
	{
		// turn the dialog to error display mode
		g_hLoadingDialog->DisplayGenericError(failureReason, extendedReason);
	}
	else
	{
		// close loading dialog
		g_hLoadingDialog->Close();
		g_hLoadingDialog = NULL;
	}
	// should update the background to be in a transition here
}

//-----------------------------------------------------------------------------
// Purpose: sets loading info text
//-----------------------------------------------------------------------------
bool CGameUI::SetProgressBarStatusText(const char *statusText)
{
	if (!g_hLoadingDialog.Get())
		return false;

	if (!statusText)
		return false;

	if (!stricmp(statusText, m_szPreviousStatusText))
		return false;

	g_hLoadingDialog->SetStatusText(statusText);
	Q_strncpy(m_szPreviousStatusText, statusText, sizeof(m_szPreviousStatusText));
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGameUI::SetSecondaryProgressBar(float progress /* range [0..1] */)
{
	if (!g_hLoadingDialog.Get())
		return;

	g_hLoadingDialog->SetSecondaryProgress(progress);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CGameUI::SetSecondaryProgressBarText(const char *statusText)
{
	if (!g_hLoadingDialog.Get())
		return;

	g_hLoadingDialog->SetSecondaryProgressText(statusText);
}

//-----------------------------------------------------------------------------
// Purpose: Returns prev settings
//-----------------------------------------------------------------------------
bool CGameUI::SetShowProgressText( bool show )
{
	if (!g_hLoadingDialog.Get())
		return false;

	return g_hLoadingDialog->SetShowProgressText( show );
}


//-----------------------------------------------------------------------------
// Purpose: returns true if we're currently playing the game
//-----------------------------------------------------------------------------
bool CGameUI::IsInLevel()
{
	const char *levelName = engine->GetLevelName();
	if (levelName && levelName[0] && !engine->IsLevelMainMenuBackground())
	{
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: returns true if we're at the main menu and a background level is loaded
//-----------------------------------------------------------------------------
bool CGameUI::IsInBackgroundLevel()
{
	const char *levelName = engine->GetLevelName();
	if (levelName && levelName[0] && engine->IsLevelMainMenuBackground())
	{
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: returns true if we're in a multiplayer game
//-----------------------------------------------------------------------------
bool CGameUI::IsInMultiplayer()
{
	return (IsInLevel() && engine->GetMaxClients() > 1);
}

//-----------------------------------------------------------------------------
// Purpose: returns true if we're console ui
//-----------------------------------------------------------------------------
bool CGameUI::IsConsoleUI()
{
	return m_bIsConsoleUI;
}

//-----------------------------------------------------------------------------
// Purpose: returns true if we've saved without closing the menu
//-----------------------------------------------------------------------------
bool CGameUI::HasSavedThisMenuSession()
{
	return m_bHasSavedThisMenuSession;
}

void CGameUI::SetSavedThisMenuSession( bool bState )
{
	m_bHasSavedThisMenuSession = bState;
}

//-----------------------------------------------------------------------------
// Purpose: Makes the loading background dialog visible, if one has been set
//-----------------------------------------------------------------------------
void CGameUI::ShowLoadingBackgroundDialog()
{
	if ( g_hLoadingBackgroundDialog )
	{
		vgui::VPANEL panel = ActiveUIPanel().GetVPanel(); // portal2_src

		vgui::ipanel()->SetParent( g_hLoadingBackgroundDialog, panel );
		vgui::ipanel()->MoveToFront( g_hLoadingBackgroundDialog );
	}
}


//-----------------------------------------------------------------------------
// Purpose: Hides the loading background dialog, if one has been set
//-----------------------------------------------------------------------------
void CGameUI::HideLoadingBackgroundDialog()
{
	if ( g_hLoadingBackgroundDialog )
	{
		if ( engine->IsInGame() )
		{
			vgui::ivgui()->PostMessage( g_hLoadingBackgroundDialog, new KeyValues( "LoadedIntoGame" ), NULL );
		}
		else
		{
			vgui::ipanel()->SetVisible( g_hLoadingBackgroundDialog, false );
			vgui::ipanel()->MoveToBack( g_hLoadingBackgroundDialog );
		}

		vgui::ivgui()->PostMessage( g_hLoadingBackgroundDialog, new KeyValues("HideAsLoadingPanel"), NULL );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Returns whether a loading background dialog has been set
//-----------------------------------------------------------------------------
bool CGameUI::HasLoadingBackgroundDialog()
{
	return ( NULL != g_hLoadingBackgroundDialog );
}

//-----------------------------------------------------------------------------

void CGameUI::NeedConnectionProblemWaitScreen()
{
#ifdef GAMEUI_BASEMODPANEL_VGUI
	BaseModUI::CUIGameData::Get()->NeedConnectionProblemWaitScreen();
#endif
}

void CGameUI::ShowPasswordUI( char const *pchCurrentPW )
{
#ifdef GAMEUI_BASEMODPANEL_VGUI
	BaseModUI::CUIGameData::Get()->ShowPasswordUI( pchCurrentPW );
#endif
}

//-----------------------------------------------------------------------------
void CGameUI::SetProgressOnStart()
{
	m_bOpenProgressOnStart = true;
}

#if defined( _GAMECONSOLE ) && defined( _DEMO )
void CGameUI::OnDemoTimeout()
{
	GetUiBaseModPanelClass().OnDemoTimeout();
}
#endif

bool CGameUI::LoadingProgressWantsIsolatedRender( bool bContextValid )
{
	if ( UseLegacyGameUI() )
		return false;
	return GetUiBaseModPanelClass().LoadingProgressWantsIsolatedRender( bContextValid );
}

bool CGameUI::IsPlayingFullScreenVideo()
{
	return VGui_IsPlayingFullScreenVideo();
}

bool CGameUI::IsTransitionEffectEnabled()
{
	if ( UseLegacyGameUI() )
		return false;
	return GetUiBaseModPanelClass().IsTransitionEffectEnabled();
}