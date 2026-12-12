//========= Portal 2 VR ============//
//
// Purpose: OpenVR integration of the client (head and controller tracking,
//          stereo rendering, VR input, menu overlay).
//
//=============================================================================//

#include "cbase.h"
#include "vr/vr_system.h"
#include "vr/vr_win32.h"
#include "vr/vr_d3d.h"
#include "vr/vr_shared.h"
#include "viewrender.h"
#include "view_shared.h"
#include "usercmd.h"
#include "in_buttons.h"
#include "tier0/icommandline.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/itexture.h"
#include "vgui/isurface.h"
#include "vgui/iinput.h"
#include "vgui_controls/controls.h"
#include "vgui_controls/Panel.h"
#include "c_portal_player.h"
#include "c_portal_base2d.h"
#include "c_weapon_portalgun.h"
#include "portal_util_shared.h"
#include "particles_new.h"
#include "view_scene.h"
#include "vgui_int.h"
#include "view.h"
#include "iclientmode.h"
#include "ienginevgui.h"
#include "cdll_client_int.h"
#include "hud.h"
#include "hudelement.h"

extern void PositionHudPanels( CUtlVector< vgui::VPANEL > &list, const CViewSetup &view );

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Settings (saved in config.cfg)
//-----------------------------------------------------------------------------
ConVar vr_snapturn( "vr_snapturn", "0", FCVAR_ARCHIVE, "Turn by fixed steps instead of smooth turning." );
ConVar vr_snapturn_angle( "vr_snapturn_angle", "45", FCVAR_ARCHIVE, "Angle of a snap turn, in degrees." );
ConVar vr_turnspeed( "vr_turnspeed", "0.15", FCVAR_ARCHIVE, "Smooth turning speed." );
ConVar vr_lefthanded( "vr_lefthanded", "0", FCVAR_ARCHIVE, "Swap the left and right controllers." );
ConVar vr_scale( "vr_scale", "43.2", FCVAR_ARCHIVE, "Real world meters to game units scale." );
ConVar vr_ipd_scale( "vr_ipd_scale", "1.0", FCVAR_ARCHIVE, "Scale of the interpupillary distance." );
ConVar vr_6dof( "vr_6dof", "1", FCVAR_ARCHIVE, "Use the headset position (6DOF) and not only its rotation." );
ConVar vr_aimmode( "vr_aimmode", "2", FCVAR_ARCHIVE, "0 = none, 1 = crosshair, 2 = laser sight." );
ConVar vr_camera_height( "vr_camera_height", "0", FCVAR_ARCHIVE, "Raises (or lowers, negative) the VR camera and hands, in game units." );
ConVar vr_hud_distance( "vr_hud_distance", "1.5", FCVAR_ARCHIVE, "Distance of the HUD in front of the eyes, in meters." );
ConVar vr_hud_size( "vr_hud_size", "1.4", FCVAR_ARCHIVE, "Width of the HUD, in meters." );
ConVar vr_mirror( "vr_mirror", "1", FCVAR_ARCHIVE, "Shows the left eye in the game window (cheap, unlike vr_renderwindow)." );
ConVar vr_renderwindow( "vr_renderwindow", "0", FCVAR_ARCHIVE, "Also render the game in the window (renders the scene a third time)." );
ConVar vr_viewmodel_pos_offset_x( "vr_viewmodel_pos_offset_x", "0", FCVAR_ARCHIVE );
ConVar vr_viewmodel_pos_offset_y( "vr_viewmodel_pos_offset_y", "0", FCVAR_ARCHIVE );
ConVar vr_viewmodel_pos_offset_z( "vr_viewmodel_pos_offset_z", "0", FCVAR_ARCHIVE );
ConVar vr_viewmodel_ang_offset_x( "vr_viewmodel_ang_offset_x", "0", FCVAR_ARCHIVE );
ConVar vr_viewmodel_ang_offset_y( "vr_viewmodel_ang_offset_y", "0", FCVAR_ARCHIVE );
ConVar vr_viewmodel_ang_offset_z( "vr_viewmodel_ang_offset_z", "0", FCVAR_ARCHIVE );

#define VR_MAX_LINEAR_SPEED 175.0f

static CVRSystem s_VRSystem;
static bool s_bVRSystemCreated = false;

bool VRSystem_Init( IMaterialSystem *pMaterialSystem )
{
	return s_VRSystem.Init( pMaterialSystem );
}

CVRSystem *VRSystem()
{
	return s_bVRSystemCreated ? &s_VRSystem : NULL;
}

//-----------------------------------------------------------------------------
// Math helpers
//-----------------------------------------------------------------------------

// Rodrigues rotation of v around the unit axis k
static Vector VR_VectorRotate( const Vector &v, const Vector &k, float flDegrees )
{
	float flRadians = DEG2RAD( flDegrees );

	Vector crossProduct;
	CrossProduct( k, v, crossProduct );

	return v * cosf( flRadians ) + crossProduct * sinf( flRadians ) + k * DotProduct( k, v ) * ( 1.0f - cosf( flRadians ) );
}

// Rotates a point around a pivot on the XY plane
static void VR_VectorPivotXY( Vector &point, const Vector &pivot, float flDegrees )
{
	float s = sinf( DEG2RAD( flDegrees ) );
	float c = cosf( DEG2RAD( flDegrees ) );
	point.x -= pivot.x;
	point.y -= pivot.y;
	float xnew = point.x * c - point.y * s;
	float ynew = point.x * s + point.y * c;
	point.x = xnew + pivot.x;
	point.y = ynew + pivot.y;
}

static void VR_NormalizeAngles( QAngle &angles )
{
	angles.x = AngleNormalize( angles.x );
	angles.y = AngleNormalize( angles.y );
	angles.z = AngleNormalize( angles.z );
}

// Trace filter ignoring the local player, NPCs and players
class CVRTraceFilterSkipNPCsAndPlayers : public CTraceFilterSimple
{
public:
	CVRTraceFilterSkipNPCsAndPlayers( const IHandleEntity *passentity, int collisionGroup )
		: CTraceFilterSimple( passentity, collisionGroup )
	{
	}

	virtual bool ShouldHitEntity( IHandleEntity *pHandleEntity, int contentsMask )
	{
		C_BaseEntity *pEntity = EntityFromEntityHandle( pHandleEntity );
		if ( pEntity && ( pEntity->IsNPC() || pEntity->IsPlayer() ) )
			return false;

		return CTraceFilterSimple::ShouldHitEntity( pHandleEntity, contentsMask );
	}
};

// Takes the current headset position as the center (standing / seated position)
CON_COMMAND( vr_recenter, "Takes the current headset position as the player's eye position." )
{
	if ( VR_IsActive() )
		VRSystem()->Recenter();
}

// Prints what the VR system is doing (useful when nothing shows up in the headset)
CON_COMMAND( vr_status, "Prints the state of the VR system." )
{
	CVRSystem *pVR = VRSystem();
	if ( !pVR )
	{
		Msg( "VR: not created\n" );
		return;
	}

	Msg( "VR: %s (-vr %s)\n", pVR->IsActive() ? "active" : "inactive", CVRSystem::IsRequested() ? "present" : "missing" );
	Msg( "VR: render size %ux%u, fov %.1f\n", pVR->GetRenderWidth(), pVR->GetRenderHeight(), pVR->GetFOV() );
	Msg( "%s\n", VRD3D_GetStatus() );
	Msg( "%s\n", VRD3D_GetRendererInfo() );
}

//-----------------------------------------------------------------------------
// Construction / init
//-----------------------------------------------------------------------------
CVRSystem::CVRSystem()
{
	m_bActive = false;
	m_bRenderedNewFrame = false;
	m_bTriedLateRenderTargets = false;
	m_pSystem = NULL;
	m_pInput = NULL;
	m_pOverlay = NULL;
	m_hMainMenuOverlay = vr::k_ulOverlayHandleInvalid;
	m_hHudOverlay = vr::k_ulOverlayHandleInvalid;
	m_bRenderingHud = false;
	m_bRenderingWindowHud = false;
	m_bRenderingEyeCrosshair = false;
	m_bEyeFrameSubmitted = false;
	m_vecHudOrigin.Init();
	m_bRenderTargetsCreated = false;
	m_nWindowWidth = 0;
	m_nWindowHeight = 0;

	m_nRenderWidth = 0;
	m_nRenderHeight = 0;
	m_flAspect = 1.0f;
	m_flFov = 90.0f;
	memset( m_TextureBounds, 0, sizeof( m_TextureBounds ) );
	memset( m_Poses, 0, sizeof( m_Poses ) );

	m_flIpd = 0.0f;
	m_flEyeZ = 0.0f;
	m_vecEyeToHeadLeft.Init();
	m_vecEyeToHeadRight.Init();
	m_vecHmdForward.Init( 1, 0, 0 );
	m_vecHmdRight.Init( 0, -1, 0 );
	m_vecHmdUp.Init( 0, 0, 1 );
	m_angHmdAbs.Init();
	m_vecHmdPosRelativeRaw.Init();
	m_vecHmdPosRelativeRawPrev.Init();
	m_vecHmdPosRelative.Init();
	m_vecCenter.Init();
	m_vecSetupOrigin.Init();
	m_vecRightControllerPosRel.Init();
	m_angLeftControllerAbs.Init();
	m_angRightControllerAbs.Init();
	m_vecLeftControllerForward.Init( 1, 0, 0 );
	m_vecLeftControllerRight.Init( 0, -1, 0 );
	m_vecLeftControllerUp.Init( 0, 0, 1 );
	m_vecRightControllerForward.Init( 1, 0, 0 );
	m_vecRightControllerRight.Init( 0, -1, 0 );
	m_vecRightControllerUp.Init( 0, 0, 1 );
	m_vecViewmodelForward.Init( 1, 0, 0 );
	m_vecViewmodelRight.Init( 0, -1, 0 );
	m_vecViewmodelUp.Init( 0, 0, 1 );
	m_vecViewmodelPosOffset.Init();
	m_vecAimPos.Init();
	m_bDrawCrosshair = false;
	m_bRoomscaleActive = false;
	m_bPressedTurn = false;
	m_bCentered = false;
	m_bRenderingEye = false;
	m_vecCurrentEyeOrigin.Init();
	m_angCurrentEyeAngles.Init();
	m_bApplyPortalRotationOffset = false;
	m_angPortalRotationOffset.Init();
	m_angRotationOffset.Init();
	m_flPrevFrameTime = 0.0;
	m_flLastGameFrameTime = 0.0;
	m_bKeepAliveActive = false;
	m_bLoadingImageReady = false;

	memset( &m_ActiveActionSet, 0, sizeof( m_ActiveActionSet ) );
	m_ActionSet = vr::k_ulInvalidActionSetHandle;
	m_ActionJump = m_ActionPrimaryAttack = m_ActionSecondaryAttack = m_ActionReload = vr::k_ulInvalidActionHandle;
	m_ActionWalk = m_ActionTurn = m_ActionUse = m_ActionNextItem = m_ActionPrevItem = vr::k_ulInvalidActionHandle;
	m_ActionResetPosition = m_ActionCrouch = m_ActionFlashlight = m_ActionActivateVR = vr::k_ulInvalidActionHandle;
	m_MenuSelect = m_MenuBack = m_MenuUp = m_MenuDown = m_MenuLeft = m_MenuRight = vr::k_ulInvalidActionHandle;
	m_Spray = m_Scoreboard = m_ShowHUD = m_Pause = vr::k_ulInvalidActionHandle;
}

bool CVRSystem::IsRequested()
{
	return CommandLine()->FindParm( "-vr" ) != 0;
}

bool CVRSystem::Init( IMaterialSystem *pMaterialSystem )
{
	// Can be called from InitClientRenderTargets and CHLClient::Init: only start once
	if ( s_bVRSystemCreated )
		return m_bActive;

	s_bVRSystemCreated = true;

	if ( !IsRequested() )
		return false;

	// -vr implies -insecure (read when the listen server starts)
	if ( !CommandLine()->FindParm( "-insecure" ) )
		CommandLine()->AppendParm( "-insecure", NULL );

	// openvr_api.dll is delay loaded (client.dll runs without it): check it is there
	// before the first OpenVR call
	if ( !VR_LoadOpenVR() )
	{
		Warning( "VR: openvr_api.dll not found, VR disabled.\n" );

		// Windows message box, shown outside the game
		VR_ShowErrorMessage( L"VR",
			L"openvr_api.dll is missing.\n\n"
			L"Install openvr_api.dll (32-bit) in the mod bin folder to play in VR with -vr.\n"
			L"The game will start without VR." );
		return false;
	}

	vr::EVRInitError error = vr::VRInitError_None;
	m_pSystem = vr::VR_Init( &error, vr::VRApplication_Scene );
	if ( error != vr::VRInitError_None || !m_pSystem )
	{
		Warning( "VR: VR_Init failed: %s\n", vr::VR_GetVRInitErrorAsEnglishDescription( error ) );
		m_pSystem = NULL;
		return false;
	}

	if ( !vr::VRCompositor() )
	{
		Warning( "VR: compositor initialization failed.\n" );
		vr::VR_Shutdown();
		m_pSystem = NULL;
		return false;
	}

	m_pInput = vr::VRInput();
	m_pSystem->GetRecommendedRenderTargetSize( &m_nRenderWidth, &m_nRenderHeight );

	// The engine's screen space passes (post processing, refraction, portals) use render targets
	// of the back buffer size: an eye bigger than the back buffer gets them stretched. The game
	// resolution is left as it is, so scale the eyes down (same aspect) to fit in the back buffer.
	if ( pMaterialSystem )
	{
		int nBackBufferWidth = 0, nBackBufferHeight = 0;
		pMaterialSystem->GetBackBufferDimensions( nBackBufferWidth, nBackBufferHeight );

		const float flMaxWidth = (float)nBackBufferWidth;
		const float flMaxHeight = (float)nBackBufferHeight;
		float flScale = 1.0f;
		if ( flMaxWidth > 0 && m_nRenderWidth > flMaxWidth )
			flScale = MIN( flScale, flMaxWidth / m_nRenderWidth );
		if ( flMaxHeight > 0 && m_nRenderHeight > flMaxHeight )
			flScale = MIN( flScale, flMaxHeight / m_nRenderHeight );

		m_nRenderWidth = (unsigned int)( m_nRenderWidth * flScale ) & ~1u;
		m_nRenderHeight = (unsigned int)( m_nRenderHeight * flScale ) & ~1u;
	}

	float l_left = 0.0f, l_right = 0.0f, l_top = 0.0f, l_bottom = 0.0f;
	m_pSystem->GetProjectionRaw( vr::Eye_Left, &l_left, &l_right, &l_top, &l_bottom );

	float r_left = 0.0f, r_right = 0.0f, r_top = 0.0f, r_bottom = 0.0f;
	m_pSystem->GetProjectionRaw( vr::Eye_Right, &r_left, &r_right, &r_top, &r_bottom );

	float tanHalfFov[2];
	tanHalfFov[0] = MAX( MAX( -l_left, l_right ), MAX( -r_left, r_right ) );
	tanHalfFov[1] = MAX( MAX( -l_top, l_bottom ), MAX( -r_top, r_bottom ) );

	m_TextureBounds[0].uMin = 0.5f + 0.5f * l_left / tanHalfFov[0];
	m_TextureBounds[0].uMax = 0.5f + 0.5f * l_right / tanHalfFov[0];
	m_TextureBounds[0].vMin = 0.5f - 0.5f * l_bottom / tanHalfFov[1];
	m_TextureBounds[0].vMax = 0.5f - 0.5f * l_top / tanHalfFov[1];

	m_TextureBounds[1].uMin = 0.5f + 0.5f * r_left / tanHalfFov[0];
	m_TextureBounds[1].uMax = 0.5f + 0.5f * r_right / tanHalfFov[0];
	m_TextureBounds[1].vMin = 0.5f - 0.5f * r_bottom / tanHalfFov[1];
	m_TextureBounds[1].vMax = 0.5f - 0.5f * r_top / tanHalfFov[1];

	m_flAspect = tanHalfFov[0] / tanHalfFov[1];
	m_flFov = RAD2DEG( 2.0f * atanf( tanHalfFov[0] ) );

	// The manifests (mod folder\scripts\vr) are loaded in PostInit, once the engine interface is available

	m_pOverlay = vr::VROverlay();
	m_pOverlay->CreateOverlay( "MenuOverlayKey", "MenuOverlay", &m_hMainMenuOverlay );
	m_pOverlay->CreateOverlay( "HudOverlayKey", "HUD", &m_hHudOverlay );
	m_pOverlay->SetOverlayInputMethod( m_hMainMenuOverlay, vr::VROverlayInputMethod_Mouse );
	m_pOverlay->SetOverlayFlag( m_hMainMenuOverlay, vr::VROverlayFlags_SendVRDiscreteScrollEvents, true );

	m_pOverlay->SetOverlayCurvature( m_hMainMenuOverlay, 0.15f );

	// D3D11 device and shared textures used to submit the D3D9 frames
	if ( !VRD3D_Init( m_nRenderWidth, m_nRenderHeight, &CVRSystem::OnPresentCallback ) )
	{
		Warning( "VR: could not start the D3D9 to SteamVR transfer, VR disabled.\n" );
		vr::VR_Shutdown();
		m_pSystem = NULL;
		return false;
	}

	m_flPrevFrameTime = Plat_FloatTime();
	UpdatePosesAndActions();

	m_bActive = true;

	// Keeps the headset responsive while the game thread is blocked (map loading)
	m_flLastGameFrameTime = Plat_FloatTime();
	VR_StartThread( &CVRSystem::KeepAliveTick, 11 );
	Msg( "VR: initialized, render target %ux%u, fov %.1f\n", m_nRenderWidth, m_nRenderHeight, m_flFov );
	return true;
}

// Applies the -vr launch settings once the engine is up
void CVRSystem::PostInit()
{
	if ( !m_bActive )
		return;

	InstallApplicationManifest( "manifest.vrmanifest" );
	SetActionManifest( "action_manifest.json" );

	// Settings that portal2vr needs: no render thread (VR submission happens at Present on the main thread),
	// no vsync (SteamVR paces the frames) and no screen space effects that look wrong in a headset
	engine->ClientCmd_Unrestricted( "mat_motion_blur_percent_of_screen_max 0\n" );
	engine->ClientCmd_Unrestricted( "mat_queue_mode 0\n" );
	engine->ClientCmd_Unrestricted( "mat_vsync 0\n" );
	engine->ClientCmd_Unrestricted( "mat_antialias 0\n" );
	engine->ClientCmd_Unrestricted( "mat_grain_scale_override 0\n" );

	// The game resolution and window mode are left as they are (the eye size is fitted to the back
	// buffer in Init)
}

void CVRSystem::Shutdown()
{
	if ( m_bActive )
	{
		VR_StopThread();
		VRD3D_Shutdown();
		vr::VR_Shutdown();
	}

	m_bActive = false;
	m_pSystem = NULL;
	m_pInput = NULL;
	m_pOverlay = NULL;
}

void CVRSystem::InstallApplicationManifest( const char *pFileName )
{
	char szPath[1024];
	V_snprintf( szPath, sizeof( szPath ), "%s\\scripts\\vr\\%s", engine->GetGameDirectory(), pFileName );

	vr::VRApplications()->AddApplicationManifest( szPath );
}

void CVRSystem::SetActionManifest( const char *pFileName )
{
	char szPath[1024];
	V_snprintf( szPath, sizeof( szPath ), "%s\\scripts\\vr\\SteamVRActionManifest\\%s", engine->GetGameDirectory(), pFileName );

	if ( m_pInput->SetActionManifestPath( szPath ) != vr::VRInputError_None )
	{
		Warning( "VR: SetActionManifestPath failed (%s)\n", szPath );
	}

	m_pInput->GetActionHandle( "/actions/main/in/ActivateVR", &m_ActionActivateVR );
	m_pInput->GetActionHandle( "/actions/main/in/Jump", &m_ActionJump );
	m_pInput->GetActionHandle( "/actions/main/in/PrimaryAttack", &m_ActionPrimaryAttack );
	m_pInput->GetActionHandle( "/actions/main/in/Reload", &m_ActionReload );
	m_pInput->GetActionHandle( "/actions/main/in/Use", &m_ActionUse );
	m_pInput->GetActionHandle( "/actions/main/in/Walk", &m_ActionWalk );
	m_pInput->GetActionHandle( "/actions/main/in/Turn", &m_ActionTurn );
	m_pInput->GetActionHandle( "/actions/main/in/SecondaryAttack", &m_ActionSecondaryAttack );
	m_pInput->GetActionHandle( "/actions/main/in/NextItem", &m_ActionNextItem );
	m_pInput->GetActionHandle( "/actions/main/in/PrevItem", &m_ActionPrevItem );
	m_pInput->GetActionHandle( "/actions/main/in/ResetPosition", &m_ActionResetPosition );
	m_pInput->GetActionHandle( "/actions/main/in/Crouch", &m_ActionCrouch );
	m_pInput->GetActionHandle( "/actions/main/in/Flashlight", &m_ActionFlashlight );
	m_pInput->GetActionHandle( "/actions/main/in/MenuSelect", &m_MenuSelect );
	m_pInput->GetActionHandle( "/actions/main/in/MenuBack", &m_MenuBack );
	m_pInput->GetActionHandle( "/actions/main/in/MenuUp", &m_MenuUp );
	m_pInput->GetActionHandle( "/actions/main/in/MenuDown", &m_MenuDown );
	m_pInput->GetActionHandle( "/actions/main/in/MenuLeft", &m_MenuLeft );
	m_pInput->GetActionHandle( "/actions/main/in/MenuRight", &m_MenuRight );
	m_pInput->GetActionHandle( "/actions/main/in/Spray", &m_Spray );
	m_pInput->GetActionHandle( "/actions/main/in/Scoreboard", &m_Scoreboard );
	m_pInput->GetActionHandle( "/actions/main/in/ShowHUD", &m_ShowHUD );
	m_pInput->GetActionHandle( "/actions/main/in/Pause", &m_Pause );

	m_pInput->GetActionSetHandle( "/actions/main", &m_ActionSet );
	memset( &m_ActiveActionSet, 0, sizeof( m_ActiveActionSet ) );
	m_ActiveActionSet.ulActionSet = m_ActionSet;
}

//-----------------------------------------------------------------------------
// Render targets
//-----------------------------------------------------------------------------
void CVRSystem::CreateRenderTargets( IMaterialSystem *pMaterialSystem )
{
	if ( !m_bActive )
		return;

	ImageFormat format = pMaterialSystem->GetBackBufferFormat();

	m_LeftEyeTexture.Init( pMaterialSystem->CreateNamedRenderTargetTextureEx( "_rt_vr_lefteye", m_nRenderWidth, m_nRenderHeight, RT_SIZE_NO_CHANGE, format, MATERIAL_RT_DEPTH_SEPARATE, TEXTUREFLAGS_NOMIP ) );
	m_RightEyeTexture.Init( pMaterialSystem->CreateNamedRenderTargetTextureEx( "_rt_vr_righteye", m_nRenderWidth, m_nRenderHeight, RT_SIZE_NO_CHANGE, format, MATERIAL_RT_DEPTH_SEPARATE, TEXTUREFLAGS_NOMIP ) );

	// The HUD keeps the window size so its layout is the same as on the monitor
	int nScreenWidth, nScreenHeight;
	pMaterialSystem->GetBackBufferDimensions( nScreenWidth, nScreenHeight );
	m_HudTexture.Init( pMaterialSystem->CreateNamedRenderTargetTextureEx( "_rt_vr_hud", nScreenWidth, nScreenHeight, RT_SIZE_NO_CHANGE, format, MATERIAL_RT_DEPTH_NONE, TEXTUREFLAGS_NOMIP ) );

	m_bRenderTargetsCreated = m_LeftEyeTexture.IsValid() && m_RightEyeTexture.IsValid() && m_HudTexture.IsValid();
	if ( !m_bRenderTargetsCreated )
	{
		Warning( "VR: failed to create the eye render targets.\n" );
	}
}

void CVRSystem::ReleaseRenderTargets()
{
	m_bRenderTargetsCreated = false;

	m_LeftEyeTexture.Shutdown();
	m_RightEyeTexture.Shutdown();
	m_HudTexture.Shutdown();
}

//-----------------------------------------------------------------------------
// Stereo rendering
//-----------------------------------------------------------------------------
void CVRSystem::RenderStereo( CViewRender *pViewRender, const CViewSetup &view, const CViewSetup &hudViewSetupIn, int nClearFlags, int whatToDraw )
{
	if ( m_bActive && !m_bRenderTargetsCreated && !m_bTriedLateRenderTargets )
	{
		// The render targets are normally created in InitClientRenderTargets; create them here if that ran before VR started
		m_bTriedLateRenderTargets = true;
		materials->BeginRenderTargetAllocation();
		CreateRenderTargets( materials );
		materials->EndRenderTargetAllocation();
	}

	if ( !m_bActive || !m_bRenderTargetsCreated || vgui::surface()->IsCursorVisible() )
	{
		pViewRender->RenderView( view, hudViewSetupIn, nClearFlags, whatToDraw );
		return;
	}

	CViewSetup hudViewSetup = hudViewSetupIn;
	hudViewSetup.width = m_nRenderWidth;
	hudViewSetup.height = m_nRenderHeight;
	hudViewSetup.m_nUnscaledWidth = m_nRenderWidth;
	hudViewSetup.m_nUnscaledHeight = m_nRenderHeight;
	hudViewSetup.fov = m_flFov;
	hudViewSetup.m_flAspectRatio = m_flAspect;

	Vector position = view.origin;

	// Rudimentary portal teleport detection: apply the yaw change of the teleport to the VR rotation
	if ( m_bApplyPortalRotationOffset )
	{
		if ( ( position - m_vecSetupOrigin ).Length() > 35.0f )
		{
			m_angRotationOffset.y += m_angPortalRotationOffset.y;
			UpdateHMDAngles();
			m_bApplyPortalRotationOffset = false;
		}
	}

	m_vecSetupOrigin = position;

	QAngle inGameAngle = m_angHmdAbs;
	engine->SetViewAngles( inGameAngle );

	CViewSetup setup = view;
	setup.x = 0;
	setup.y = 0;
	setup.width = m_nRenderWidth;
	setup.height = m_nRenderHeight;
	setup.m_nUnscaledWidth = m_nRenderWidth;
	setup.m_nUnscaledHeight = m_nRenderHeight;
	setup.fov = m_flFov;
	setup.fovViewmodel = m_flFov;
	setup.m_flAspectRatio = m_flAspect;
	setup.zNear = 6.0f;
	setup.zNearViewmodel = 2.0f;
	setup.angles = m_angHmdAbs;

	C_BasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();

	CMatRenderContextPtr pRenderContext( materials );

	// The HUD is drawn on its own overlay in front of the player, not in the eyes
	const int nEyeWhatToDraw = whatToDraw & ~RENDERVIEW_DRAWHUD;

	// Left eye
	CViewSetup leftEyeView = setup;
	QAngle eyeAngle = setup.angles;
	leftEyeView.origin = TraceEye( pLocalPlayer, position, GetViewOriginLeft( position ), eyeAngle );
	leftEyeView.angles.y = eyeAngle.y;

	pRenderContext->SetRenderTarget( m_LeftEyeTexture );
	m_bRenderingEye = true;
	m_vecCurrentEyeOrigin = leftEyeView.origin;
	m_angCurrentEyeAngles = leftEyeView.angles;
	pViewRender->RenderView( leftEyeView, hudViewSetup, nClearFlags, nEyeWhatToDraw );
	if ( whatToDraw & RENDERVIEW_DRAWHUD )
		RenderEyeCrosshair( m_LeftEyeTexture );

	// Send the buffered draw calls to D3D9 before copying the render target
	pRenderContext->Flush( false );

	// Copy into the texture shared with D3D11 (submitted at the end of the frame)
	VRD3D_CopyCurrentRenderTarget( VRD3D_TEXTURE_LEFT_EYE );

	// Right eye
	CViewSetup rightEyeView = setup;
	eyeAngle = setup.angles;
	rightEyeView.origin = TraceEye( pLocalPlayer, position, GetViewOriginRight( position ), eyeAngle );
	rightEyeView.angles.y = eyeAngle.y;

	pRenderContext->SetRenderTarget( m_RightEyeTexture );
	m_vecCurrentEyeOrigin = rightEyeView.origin;
	m_angCurrentEyeAngles = rightEyeView.angles;
	pViewRender->RenderView( rightEyeView, hudViewSetup, nClearFlags, nEyeWhatToDraw );
	if ( whatToDraw & RENDERVIEW_DRAWHUD )
		RenderEyeCrosshair( m_RightEyeTexture );
	m_bRenderingEye = false;
	pRenderContext->Flush( false );
	VRD3D_CopyCurrentRenderTarget( VRD3D_TEXTURE_RIGHT_EYE );

	m_vecHudOrigin = ( leftEyeView.origin + rightEyeView.origin ) * 0.5f;
	m_vecLeftEyeOrigin = leftEyeView.origin;
	m_angLeftEyeAngles = leftEyeView.angles;

	pRenderContext->SetRenderTarget( NULL );

	if ( whatToDraw & RENDERVIEW_DRAWHUD )
	{
		RenderHud( hudViewSetupIn, m_HudTexture );
	}

	// The game window would keep its last image (frozen) since nothing is rendered to it:
	// show the left eye in it, the HUD and menus are painted over it afterwards
	if ( !vr_renderwindow.GetBool() && vr_mirror.GetBool() )
	{
		VRD3D_MirrorToBackBuffer( VRD3D_TEXTURE_LEFT_EYE );

		// Then the HUD over it, like without VR
		if ( whatToDraw & RENDERVIEW_DRAWHUD )
		{
			RenderHud( hudViewSetupIn, NULL );
		}
	}

	if ( vr_renderwindow.GetBool() )
	{
		CViewSetup windowView = setup;
		windowView.m_flAspectRatio = view.m_flAspectRatio;
		pViewRender->RenderView( windowView, hudViewSetupIn, nClearFlags, whatToDraw );
	}

	m_bRenderedNewFrame = true;
}

//-----------------------------------------------------------------------------
// Frame update (called at the end of each client frame, see VRD3D_OnClientFrameEnd)
//-----------------------------------------------------------------------------
void CVRSystem::OnPresentCallback()
{
	if ( s_VRSystem.IsActive() )
		s_VRSystem.OnFrameEnd();
}

void CVRSystem::OnClientFrameEnd()
{
	if ( m_bActive )
		VRD3D_OnClientFrameEnd();
}

void CVRSystem::OnFrameEnd()
{
	if ( !m_bActive || !VRD3D_IsReady() )
		return;

	static bool s_bReported = false;
	if ( !s_bReported )
	{
		s_bReported = true;
		Msg( "%s\n", VRD3D_GetStatus() );
	}

	// The keep alive thread uses the compositor too
	VR_LockCompositor();
	m_bKeepAliveActive = false;
	m_bLoadingImageReady = false;

	SubmitVRTextures();
	UpdatePosesAndActions();

	m_flLastGameFrameTime = Plat_FloatTime();
	VR_UnlockCompositor();

	UpdateTracking();

	if ( vgui::surface()->IsCursorVisible() )
		ProcessMenuInput();
	else
		ProcessInput();
}

static vr::Texture_t VR_MakeD3D11Texture( VRD3DTexture_t texture );

void CVRSystem::KeepAliveTick()
{
	s_VRSystem.KeepAlive();
}

// Game thread, while a map loads: the engine only repaints the loading screen. Copy the window
// (now holding the loading screen) into the texture the keep alive thread shows on the overlay.
void CVRSystem::OnLoadingScreenPainted()
{
	if ( !m_bActive || !VRD3D_IsReady() )
		return;

	// Draw what vgui has batched so far into the back buffer
	{
		CMatRenderContextPtr pRenderContext( materials );
		pRenderContext->Flush( false );
	}

	VR_LockCompositor();

	unsigned int nWidth = 0, nHeight = 0;
	if ( VRD3D_CopyBackBuffer( nWidth, nHeight ) )
	{
		// Read back / GPU sync here, on the game thread (D3D9 isn't thread safe)
		VRD3D_WaitForCopies();
		m_nWindowWidth = nWidth;
		m_nWindowHeight = nHeight;
		m_bLoadingImageReady = true;
	}

	VR_UnlockCompositor();
}

// Runs on the keep alive thread. While a map loads the game thread doesn't run frames:
// without new frames SteamVR freezes the last image (and may show the app as not responding).
// Keep submitting frames with fresh poses, and show the loading screen on the overlay in
// front of the player. Only SteamVR calls here: the D3D9 device and the engine aren't thread safe.
void CVRSystem::KeepAlive()
{
	if ( !m_bActive || !VRD3D_IsReady() )
		return;

	// The game is running normally
	if ( Plat_FloatTime() - m_flLastGameFrameTime < 0.2 )
		return;

	VR_LockCompositor();

	// Check again under the lock (the game thread may have resumed)
	if ( Plat_FloatTime() - m_flLastGameFrameTime >= 0.2 )
	{
		if ( !m_bKeepAliveActive )
		{
			m_bKeepAliveActive = true;

			// Place the overlay in front of the player
			RepositionOverlays();
		}

		if ( m_bLoadingImageReady )
		{
			const vr::HmdVector2_t mouseScale = { (float)m_nWindowWidth, (float)m_nWindowHeight };
			m_pOverlay->SetOverlayMouseScale( m_hMainMenuOverlay, &mouseScale );

			vr::Texture_t windowTexture = VR_MakeD3D11Texture( VRD3D_TEXTURE_WINDOW );
			m_pOverlay->SetOverlayTexture( m_hMainMenuOverlay, &windowTexture );
			m_pOverlay->ShowOverlay( m_hMainMenuOverlay );
		}
		else
		{
			m_pOverlay->HideOverlay( m_hMainMenuOverlay );
		}

		vr::TrackedDevicePose_t poses[vr::k_unMaxTrackedDeviceCount];
		vr::VRCompositor()->WaitGetPoses( poses, vr::k_unMaxTrackedDeviceCount, NULL, 0 );

		if ( m_bEyeFrameSubmitted && !m_bLoadingImageReady )
		{
			// The game hitches: keep showing its last frame instead of a black screen
			vr::Texture_t leftEye = VR_MakeD3D11Texture( VRD3D_TEXTURE_LEFT_EYE );
			vr::Texture_t rightEye = VR_MakeD3D11Texture( VRD3D_TEXTURE_RIGHT_EYE );
			vr::VRCompositor()->Submit( vr::Eye_Left, &leftEye, &m_TextureBounds[0], vr::Submit_Default );
			vr::VRCompositor()->Submit( vr::Eye_Right, &rightEye, &m_TextureBounds[1], vr::Submit_Default );
		}
		else
		{
			if ( m_hHudOverlay != vr::k_ulOverlayHandleInvalid )
				m_pOverlay->HideOverlay( m_hHudOverlay );

			vr::Texture_t blankTexture = VR_MakeD3D11Texture( VRD3D_TEXTURE_BLANK );
			if ( blankTexture.handle )
			{
				vr::VRCompositor()->Submit( vr::Eye_Left, &blankTexture, NULL, vr::Submit_Default );
				vr::VRCompositor()->Submit( vr::Eye_Right, &blankTexture, NULL, vr::Submit_Default );
			}
		}
	}

	VR_UnlockCompositor();
}

static vr::Texture_t VR_MakeD3D11Texture( VRD3DTexture_t texture )
{
	vr::Texture_t vrTexture;
	vrTexture.handle = VRD3D_GetSubmitTexture( texture );
	vrTexture.eType = vr::TextureType_DirectX;
	vrTexture.eColorSpace = vr::ColorSpace_Auto;
	return vrTexture;
}

void CVRSystem::SubmitVRTextures()
{
	if ( !m_bRenderedNewFrame )
	{
		// Menu / loading: show the game window on an overlay
		if ( !VRD3D_CopyBackBuffer( m_nWindowWidth, m_nWindowHeight ) )
			return;

		VRD3D_WaitForCopies();

		if ( !m_pOverlay->IsOverlayVisible( m_hMainMenuOverlay ) )
			RepositionOverlays();

		const vr::HmdVector2_t mouseScale = { (float)m_nWindowWidth, (float)m_nWindowHeight };
		m_pOverlay->SetOverlayMouseScale( m_hMainMenuOverlay, &mouseScale );

		vr::Texture_t windowTexture = VR_MakeD3D11Texture( VRD3D_TEXTURE_WINDOW );
		m_pOverlay->SetOverlayTexture( m_hMainMenuOverlay, &windowTexture );
		m_pOverlay->ShowOverlay( m_hMainMenuOverlay );

		if ( m_hHudOverlay != vr::k_ulOverlayHandleInvalid )
			m_pOverlay->HideOverlay( m_hHudOverlay );
		m_bEyeFrameSubmitted = false;

		// Keep submitting scene frames, otherwise SteamVR shows its "waiting" screen
		vr::Texture_t blankTexture = VR_MakeD3D11Texture( VRD3D_TEXTURE_BLANK );
		if ( blankTexture.handle )
		{
			vr::VRCompositor()->Submit( vr::Eye_Left, &blankTexture, NULL, vr::Submit_Default );
			vr::VRCompositor()->Submit( vr::Eye_Right, &blankTexture, NULL, vr::Submit_Default );
		}
		return;
	}

	m_pOverlay->HideOverlay( m_hMainMenuOverlay );

	// The eyes were copied right after being rendered
	VRD3D_WaitForCopies();

	vr::Texture_t leftEye = VR_MakeD3D11Texture( VRD3D_TEXTURE_LEFT_EYE );
	vr::Texture_t rightEye = VR_MakeD3D11Texture( VRD3D_TEXTURE_RIGHT_EYE );
	vr::VRCompositor()->Submit( vr::Eye_Left, &leftEye, &m_TextureBounds[0], vr::Submit_Default );
	vr::VRCompositor()->Submit( vr::Eye_Right, &rightEye, &m_TextureBounds[1], vr::Submit_Default );
	m_bEyeFrameSubmitted = true;
	m_bLoadingImageReady = false;

	// HUD overlay fixed in front of the headset
	vr::Texture_t hudTexture = VR_MakeD3D11Texture( VRD3D_TEXTURE_HUD );
	if ( hudTexture.handle && m_hHudOverlay != vr::k_ulOverlayHandleInvalid )
	{
		vr::HmdMatrix34_t hudTransform =
		{
			1.0f, 0.0f, 0.0f, 0.0f,
			0.0f, 1.0f, 0.0f, 0.0f,
			0.0f, 0.0f, 1.0f, -vr_hud_distance.GetFloat()
		};
		m_pOverlay->SetOverlayTransformTrackedDeviceRelative( m_hHudOverlay, vr::k_unTrackedDeviceIndex_Hmd, &hudTransform );
		m_pOverlay->SetOverlayWidthInMeters( m_hHudOverlay, vr_hud_size.GetFloat() );
		m_pOverlay->SetOverlayTexture( m_hHudOverlay, &hudTexture );
		m_pOverlay->ShowOverlay( m_hHudOverlay );
	}

	m_bRenderedNewFrame = false;
}

void CVRSystem::RepositionOverlays()
{
	vr::TrackedDevicePose_t hmdPose = m_Poses[vr::k_unTrackedDeviceIndex_Hmd];
	vr::HmdMatrix34_t hmdMat = hmdPose.mDeviceToAbsoluteTracking;
	Vector hmdPosition( hmdMat.m[0][3], hmdMat.m[1][3], hmdMat.m[2][3] );
	Vector hmdForward( -hmdMat.m[0][2], 0, -hmdMat.m[2][2] );

	vr::HmdMatrix34_t menuTransform =
	{
		1.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f, 1.0f,
		0.0f, 0.0f, 1.0f, 1.0f
	};

	vr::ETrackingUniverseOrigin trackingOrigin = vr::VRCompositor()->GetTrackingSpace();

	hmdForward.y = 0;
	VectorNormalize( hmdForward );

	// 3 meters in front of the headset
	Vector menuNewPos = hmdForward * 3 + hmdPosition;
	menuTransform.m[0][3] = menuNewPos.x;
	menuTransform.m[1][3] = menuNewPos.y - 0.25f;
	menuTransform.m[2][3] = menuNewPos.z;

	// Face the headset
	float hmdRotation = atan2f( hmdMat.m[0][2], hmdMat.m[2][2] );
	menuTransform.m[0][0] = cosf( hmdRotation );
	menuTransform.m[0][2] = sinf( hmdRotation );
	menuTransform.m[2][0] = -sinf( hmdRotation );
	menuTransform.m[2][2] = cosf( hmdRotation );

	m_pOverlay->SetOverlayTransformAbsolute( m_hMainMenuOverlay, trackingOrigin, &menuTransform );
	m_pOverlay->SetOverlayWidthInMeters( m_hMainMenuOverlay, 3.0f );
}

//-----------------------------------------------------------------------------
// Tracking
//-----------------------------------------------------------------------------
void CVRSystem::UpdatePosesAndActions()
{
	vr::VRCompositor()->WaitGetPoses( m_Poses, vr::k_unMaxTrackedDeviceCount, NULL, 0 );
	m_pInput->UpdateActionState( &m_ActiveActionSet, sizeof( vr::VRActiveActionSet_t ), 1 );
}

void CVRSystem::GetPoseData( const vr::TrackedDevicePose_t &poseRaw, VRTrackedDevicePose_t &poseOut )
{
	if ( !poseRaw.bPoseIsValid )
		return;

	const vr::HmdMatrix34_t &mat = poseRaw.mDeviceToAbsoluteTracking;

	poseOut.m_vecPos.x = -mat.m[2][3];
	poseOut.m_vecPos.y = -mat.m[0][3];
	poseOut.m_vecPos.z = mat.m[1][3];
	poseOut.m_angAng.x = RAD2DEG( asinf( mat.m[1][2] ) );
	poseOut.m_angAng.y = RAD2DEG( atan2f( mat.m[0][2], mat.m[2][2] ) );
	poseOut.m_angAng.z = RAD2DEG( atan2f( -mat.m[1][0], mat.m[1][1] ) );
	poseOut.m_vecVel.x = -poseRaw.vVelocity.v[2];
	poseOut.m_vecVel.y = -poseRaw.vVelocity.v[0];
	poseOut.m_vecVel.z = poseRaw.vVelocity.v[1];
	poseOut.m_angAngVel.x = RAD2DEG( -poseRaw.vAngularVelocity.v[2] );
	poseOut.m_angAngVel.y = RAD2DEG( -poseRaw.vAngularVelocity.v[0] );
	poseOut.m_angAngVel.z = RAD2DEG( poseRaw.vAngularVelocity.v[1] );
}

void CVRSystem::GetPoses()
{
	vr::TrackedDeviceIndex_t leftControllerIndex = m_pSystem->GetTrackedDeviceIndexForControllerRole( vr::TrackedControllerRole_LeftHand );
	vr::TrackedDeviceIndex_t rightControllerIndex = m_pSystem->GetTrackedDeviceIndexForControllerRole( vr::TrackedControllerRole_RightHand );

	if ( vr_lefthanded.GetBool() )
	{
		vr::TrackedDeviceIndex_t temp = leftControllerIndex;
		leftControllerIndex = rightControllerIndex;
		rightControllerIndex = temp;
	}

	GetPoseData( m_Poses[vr::k_unTrackedDeviceIndex_Hmd], m_HmdPose );

	if ( leftControllerIndex < vr::k_unMaxTrackedDeviceCount )
		GetPoseData( m_Poses[leftControllerIndex], m_LeftControllerPose );

	if ( rightControllerIndex < vr::k_unMaxTrackedDeviceCount )
		GetPoseData( m_Poses[rightControllerIndex], m_RightControllerPose );
}

void CVRSystem::GetViewParameters()
{
	vr::HmdMatrix34_t eyeToHeadLeft = m_pSystem->GetEyeToHeadTransform( vr::Eye_Left );
	vr::HmdMatrix34_t eyeToHeadRight = m_pSystem->GetEyeToHeadTransform( vr::Eye_Right );

	m_vecEyeToHeadLeft.Init( eyeToHeadLeft.m[0][3], eyeToHeadLeft.m[1][3], eyeToHeadLeft.m[2][3] );
	m_vecEyeToHeadRight.Init( eyeToHeadRight.m[0][3], eyeToHeadRight.m[1][3], eyeToHeadRight.m[2][3] );
}

void CVRSystem::UpdateHMDAngles()
{
	QAngle hmdAngLocal = m_HmdPose.m_angAng;
	hmdAngLocal += m_angRotationOffset;

	AngleVectors( hmdAngLocal, &m_vecHmdForward, &m_vecHmdRight, &m_vecHmdUp );

	VR_NormalizeAngles( hmdAngLocal );
	m_angHmdAbs = hmdAngLocal;
}

void CVRSystem::ResetPosition()
{
	m_vecCenter = m_HmdPose.m_vecPos;
}

void CVRSystem::Recenter()
{
	ResetPosition();
	m_bCentered = true;
}

void CVRSystem::UpdateTracking()
{
	GetPoses();

	C_BasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pLocalPlayer )
		return;

	const float flScale = vr_scale.GetFloat();

	// The headset position is relative to the center: without it the camera would be raised by
	// the full height of the headset above the floor. Center on the first valid pose.
	if ( !m_bCentered && m_Poses[vr::k_unTrackedDeviceIndex_Hmd].bPoseIsValid )
		Recenter();

	// HMD tracking
	Vector hmdPosLocal = m_HmdPose.m_vecPos;
	Vector hmdPosCentered = hmdPosLocal - m_vecCenter;
	m_vecHmdPosRelativeRaw = hmdPosCentered;

	Vector hmdPosCorrected = hmdPosCentered;
	VR_VectorPivotXY( hmdPosCorrected, vec3_origin, m_angRotationOffset.y );

	UpdateHMDAngles();

	m_vecHmdPosRelative = hmdPosCorrected * flScale;

	m_vecAimPos = TraceAim( pLocalPlayer );
	UpdateLaserPointer( pLocalPlayer );

	GetViewParameters();
	m_flIpd = m_vecEyeToHeadRight.x * 2.0f;
	m_flEyeZ = m_vecEyeToHeadRight.z;

	// Hand tracking
	QAngle leftControllerAngLocal = m_LeftControllerPose.m_angAng;
	Vector rightControllerPosLocal = m_RightControllerPose.m_vecPos;
	QAngle rightControllerAngLocal = m_RightControllerPose.m_angAng;

	// When using stick turning, pivot the controllers around the HMD
	Vector hmdToController = rightControllerPosLocal - hmdPosLocal;
	VR_VectorPivotXY( hmdToController, vec3_origin, m_angRotationOffset.y );
	m_vecRightControllerPosRel = hmdToController * flScale;

	rightControllerAngLocal += m_angRotationOffset;

	AngleVectors( leftControllerAngLocal, &m_vecLeftControllerForward, &m_vecLeftControllerRight, &m_vecLeftControllerUp );
	AngleVectors( rightControllerAngLocal, &m_vecRightControllerForward, &m_vecRightControllerRight, &m_vecRightControllerUp );

	// Adjust the controller angles downward
	const float flOffset = -30.0f;
	m_vecLeftControllerForward = VR_VectorRotate( m_vecLeftControllerForward, m_vecLeftControllerRight, flOffset );
	m_vecLeftControllerUp = VR_VectorRotate( m_vecLeftControllerUp, m_vecLeftControllerRight, flOffset );
	m_vecRightControllerForward = VR_VectorRotate( m_vecRightControllerForward, m_vecRightControllerRight, flOffset );
	m_vecRightControllerUp = VR_VectorRotate( m_vecRightControllerUp, m_vecRightControllerRight, flOffset );

	VectorAngles( m_vecLeftControllerForward, m_vecLeftControllerUp, m_angLeftControllerAbs );
	VectorAngles( m_vecRightControllerForward, m_vecRightControllerUp, m_angRightControllerAbs );
	VR_NormalizeAngles( m_angRightControllerAbs );

	// Hardcoded and custom viewmodel offsets
	m_vecViewmodelPosOffset.Init( 4.5f + vr_viewmodel_pos_offset_x.GetFloat(), -1.0f + vr_viewmodel_pos_offset_y.GetFloat(), 1.5f + vr_viewmodel_pos_offset_z.GetFloat() );
	QAngle viewmodelAngOffset( vr_viewmodel_ang_offset_x.GetFloat(), vr_viewmodel_ang_offset_y.GetFloat(), vr_viewmodel_ang_offset_z.GetFloat() );

	m_vecViewmodelForward = m_vecRightControllerForward;
	m_vecViewmodelUp = m_vecRightControllerUp;
	m_vecViewmodelRight = m_vecRightControllerRight;

	// Yaw
	m_vecViewmodelForward = VR_VectorRotate( m_vecViewmodelForward, m_vecViewmodelUp, viewmodelAngOffset.y );
	m_vecViewmodelRight = VR_VectorRotate( m_vecViewmodelRight, m_vecViewmodelUp, viewmodelAngOffset.y );

	// Pitch
	m_vecViewmodelForward = VR_VectorRotate( m_vecViewmodelForward, m_vecViewmodelRight, viewmodelAngOffset.x );
	m_vecViewmodelUp = VR_VectorRotate( m_vecViewmodelUp, m_vecViewmodelRight, viewmodelAngOffset.x );

	// Roll
	m_vecViewmodelRight = VR_VectorRotate( m_vecViewmodelRight, m_vecViewmodelForward, viewmodelAngOffset.z );
	m_vecViewmodelUp = VR_VectorRotate( m_vecViewmodelUp, m_vecViewmodelForward, viewmodelAngOffset.z );
}

void CVRSystem::UpdateLaserPointer( C_BasePlayer *pLocalPlayer )
{
	if ( vr_aimmode.GetInt() != 2 )
		return;

	C_Portal_Player *pPortalPlayer = ToPortalPlayer( pLocalPlayer );
	if ( !pPortalPlayer )
		return;

	C_WeaponPortalgun *pPortalgun = dynamic_cast< C_WeaponPortalgun * >( pPortalPlayer->GetActiveWeapon() );

	if ( pPortalPlayer->GetActiveWeapon() && m_bDrawCrosshair )
	{
		CNewParticleEffect *pLaser = pPortalPlayer->m_PointLaser.GetObject();
		if ( pLaser )
		{
			static const Vector s_PortalColors[3] = { Vector( 255.0f, 255.0f, 255.0f ), Vector( 64.0f, 160.0f, 255.0f ), Vector( 255.0f, 160.0f, 32.0f ) };

			int nLastFiredPortal = pPortalgun ? clamp( pPortalgun->GetLastFiredPortal(), 0, 2 ) : 0;
			pLaser->SetControlPoint( 1, m_vecAimPos );
			pLaser->SetControlPoint( 2, s_PortalColors[nLastFiredPortal] * 0.5f );
		}
		else
		{
			pPortalPlayer->CreatePingPointer( m_vecAimPos );
		}
	}
	else if ( pPortalPlayer->m_PointLaser.IsValid() )
	{
		pPortalPlayer->DestroyPingPointer();
	}
}

//-----------------------------------------------------------------------------
// Input
//-----------------------------------------------------------------------------
bool CVRSystem::PressedDigitalAction( vr::VRActionHandle_t actionHandle, bool bCheckIfActionChanged )
{
	vr::InputDigitalActionData_t digitalActionData;
	vr::EVRInputError result = m_pInput->GetDigitalActionData( actionHandle, &digitalActionData, sizeof( digitalActionData ), vr::k_ulInvalidInputValueHandle );

	if ( result != vr::VRInputError_None )
		return false;

	if ( bCheckIfActionChanged )
		return digitalActionData.bState && digitalActionData.bChanged;

	return digitalActionData.bState;
}

bool CVRSystem::GetAnalogActionData( vr::VRActionHandle_t actionHandle, vr::InputAnalogActionData_t &analogDataOut )
{
	return m_pInput->GetAnalogActionData( actionHandle, &analogDataOut, sizeof( analogDataOut ), vr::k_ulInvalidInputValueHandle ) == vr::VRInputError_None;
}

void CVRSystem::ProcessMenuInput()
{
	vr::VROverlayHandle_t currentOverlay = m_hMainMenuOverlay;

	// Is the left or right controller pointing at the overlay?
	const bool bHoveringOverlay = CheckOverlayIntersectionForController( currentOverlay, vr::TrackedControllerRole_LeftHand ) ||
								  CheckOverlayIntersectionForController( currentOverlay, vr::TrackedControllerRole_RightHand );

	// Overlays can't process action inputs while the laser is active, so
	// only activate the laser when a controller points at the overlay
	if ( bHoveringOverlay )
	{
		m_pOverlay->SetOverlayFlag( currentOverlay, vr::VROverlayFlags_MakeOverlaysInteractiveIfVisible, true );

		vr::VREvent_t vrEvent;
		while ( m_pOverlay->PollNextOverlayEvent( currentOverlay, &vrEvent, sizeof( vrEvent ) ) )
		{
			switch ( vrEvent.eventType )
			{
			case vr::VREvent_MouseMove:
			{
				// Mouse scale is the window size, origin at the bottom left
				float laserX = vrEvent.data.mouse.x;
				float laserY = (float)m_nWindowHeight - vrEvent.data.mouse.y;

				vgui::input()->SetCursorPos( (int)laserX, (int)laserY );
				break;
			}

			case vr::VREvent_MouseButtonDown:
				VR_SendMouseButton( true );
				break;

			case vr::VREvent_MouseButtonUp:
				VR_SendMouseButton( false );
				break;

			case vr::VREvent_ScrollDiscrete:
				VR_SendMouseWheel( vrEvent.data.scroll.ydelta );
				break;
			}
		}
	}
	else
	{
		m_pOverlay->SetOverlayFlag( currentOverlay, vr::VROverlayFlags_MakeOverlaysInteractiveIfVisible, false );

		if ( PressedDigitalAction( m_MenuSelect, true ) )
			VR_SendKey( VR_KEY_RETURN );
		if ( PressedDigitalAction( m_MenuBack, true ) || PressedDigitalAction( m_Pause, true ) )
			VR_SendKey( VR_KEY_ESCAPE );
		if ( PressedDigitalAction( m_MenuUp, true ) )
			VR_SendKey( VR_KEY_UP );
		if ( PressedDigitalAction( m_MenuDown, true ) )
			VR_SendKey( VR_KEY_DOWN );
		if ( PressedDigitalAction( m_MenuLeft, true ) )
			VR_SendKey( VR_KEY_LEFT );
		if ( PressedDigitalAction( m_MenuRight, true ) )
			VR_SendKey( VR_KEY_RIGHT );
	}
}

void CVRSystem::ProcessInput()
{
	double flCurrentTime = Plat_FloatTime();
	float flDeltaTimeMs = (float)( ( flCurrentTime - m_flPrevFrameTime ) * 1000.0 );
	m_flPrevFrameTime = flCurrentTime;

	vr::InputAnalogActionData_t analogActionData;
	if ( GetAnalogActionData( m_ActionTurn, analogActionData ) )
	{
		if ( vr_snapturn.GetBool() )
		{
			if ( !m_bPressedTurn && analogActionData.x > 0.5f )
			{
				m_angRotationOffset.y -= vr_snapturn_angle.GetFloat();
				m_bPressedTurn = true;
			}
			else if ( !m_bPressedTurn && analogActionData.x < -0.5f )
			{
				m_angRotationOffset.y += vr_snapturn_angle.GetFloat();
				m_bPressedTurn = true;
			}
			else if ( analogActionData.x < 0.3f && analogActionData.x > -0.3f )
			{
				m_bPressedTurn = false;
			}
		}
		else
		{
			// Smooth turning
			const float flDeadzone = 0.2f;
			float xNormalized = ( fabsf( analogActionData.x ) - flDeadzone ) / ( 1.0f - flDeadzone );
			if ( analogActionData.x > flDeadzone )
				m_angRotationOffset.y -= vr_turnspeed.GetFloat() * flDeltaTimeMs * xNormalized;
			if ( analogActionData.x < -flDeadzone )
				m_angRotationOffset.y += vr_turnspeed.GetFloat() * flDeltaTimeMs * xNormalized;
		}

		// Wrap from 0 to 360
		m_angRotationOffset.y -= 360.0f * floorf( m_angRotationOffset.y / 360.0f );
	}

	engine->ClientCmd_Unrestricted( PressedDigitalAction( m_ActionPrimaryAttack ) ? "+attack" : "-attack" );
	engine->ClientCmd_Unrestricted( PressedDigitalAction( m_ActionSecondaryAttack ) ? "+attack2" : "-attack2" );
	engine->ClientCmd_Unrestricted( PressedDigitalAction( m_ActionJump ) ? "+jump" : "-jump" );
	engine->ClientCmd_Unrestricted( PressedDigitalAction( m_ActionCrouch ) ? "+duck" : "-duck" );
	engine->ClientCmd_Unrestricted( PressedDigitalAction( m_ActionUse ) ? "+use" : "-use" );
	engine->ClientCmd_Unrestricted( PressedDigitalAction( m_ActionReload ) ? "+reload" : "-reload" );

	if ( PressedDigitalAction( m_ActionPrevItem, true ) )
		engine->ClientCmd_Unrestricted( "invprev" );
	else if ( PressedDigitalAction( m_ActionNextItem, true ) )
		engine->ClientCmd_Unrestricted( "invnext" );

	if ( PressedDigitalAction( m_ActionResetPosition, true ) )
		ResetPosition();

	if ( PressedDigitalAction( m_ActionFlashlight, true ) )
		engine->ClientCmd_Unrestricted( "impulse 100" );

	if ( PressedDigitalAction( m_Spray, true ) )
		engine->ClientCmd_Unrestricted( "impulse 201" );

	if ( PressedDigitalAction( m_Pause, true ) )
	{
		engine->ClientCmd_Unrestricted( "gameui_activate" );
		RepositionOverlays();
	}
}

void CVRSystem::CreateMove( CUserCmd *pCmd )
{
	if ( !m_bActive || !pCmd )
		return;

	pCmd->viewangles = m_angHmdAbs;

	vr::InputAnalogActionData_t analogActionData;
	if ( GetAnalogActionData( m_ActionWalk, analogActionData ) )
	{
		pCmd->buttons &= ~( IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT );

		pCmd->forwardmove += analogActionData.y * VR_MAX_LINEAR_SPEED;
		pCmd->sidemove += analogActionData.x * VR_MAX_LINEAR_SPEED;

		// Only moving forward or sideways
		pCmd->upmove = 0.0f;

		if ( pCmd->forwardmove > 0.0f )
			pCmd->buttons |= IN_FORWARD;
		else if ( pCmd->forwardmove < 0.0f )
			pCmd->buttons |= IN_BACK;

		if ( pCmd->sidemove > 0.0f )
			pCmd->buttons |= IN_MOVERIGHT;
		else if ( pCmd->sidemove < 0.0f )
			pCmd->buttons |= IN_MOVELEFT;
	}

	if ( m_bRoomscaleActive )
	{
		// How much the headset moved since the last CreateMove
		Vector setupOriginToHMD = ( m_vecHmdPosRelativeRaw - m_vecHmdPosRelativeRawPrev ) * vr_scale.GetFloat();
		m_vecHmdPosRelativeRawPrev = m_vecHmdPosRelativeRaw;

		setupOriginToHMD.z = 0;
		float flDistance = VectorLength( setupOriginToHMD );
		if ( flDistance > 0 )
		{
			pCmd->forwardmove += flDistance * DotProduct2D( setupOriginToHMD.AsVector2D(), m_vecHmdForward.AsVector2D() );
			pCmd->sidemove += flDistance * DotProduct2D( setupOriginToHMD.AsVector2D(), m_vecHmdRight.AsVector2D() );
		}
	}

	// Controller pose for the server (portal gun, grab controller)
	pCmd->vr_active = true;
	pCmd->vr_controller_pos = GetRightControllerAbsPos();
	pCmd->vr_controller_angles = m_angRightControllerAbs;
}

//-----------------------------------------------------------------------------
// Overlay helpers
//-----------------------------------------------------------------------------
VMatrix CVRSystem::VMatrixFromHmdMatrix( const vr::HmdMatrix34_t &hmdMat )
{
	// VMatrix has a different implicit coordinate system than HmdMatrix34_t, but this function does not convert between them
	VMatrix vMat(
		hmdMat.m[0][0], hmdMat.m[1][0], hmdMat.m[2][0], 0.0f,
		hmdMat.m[0][1], hmdMat.m[1][1], hmdMat.m[2][1], 0.0f,
		hmdMat.m[0][2], hmdMat.m[1][2], hmdMat.m[2][2], 0.0f,
		hmdMat.m[0][3], hmdMat.m[1][3], hmdMat.m[2][3], 1.0f );

	return vMat;
}

vr::HmdMatrix34_t CVRSystem::GetControllerTipMatrix( vr::ETrackedControllerRole controllerRole )
{
	vr::VRInputValueHandle_t inputValue = vr::k_ulInvalidInputValueHandle;

	if ( controllerRole == vr::TrackedControllerRole_RightHand )
		m_pInput->GetInputSourceHandle( "/user/hand/right", &inputValue );
	else if ( controllerRole == vr::TrackedControllerRole_LeftHand )
		m_pInput->GetInputSourceHandle( "/user/hand/left", &inputValue );

	if ( inputValue != vr::k_ulInvalidInputValueHandle )
	{
		char szBuffer[vr::k_unMaxPropertyStringSize];
		m_pSystem->GetStringTrackedDeviceProperty( m_pSystem->GetTrackedDeviceIndexForControllerRole( controllerRole ), vr::Prop_RenderModelName_String,
												   szBuffer, vr::k_unMaxPropertyStringSize );

		vr::RenderModel_ControllerMode_State_t controllerState = {};
		vr::RenderModel_ComponentState_t componentState = {};

		if ( vr::VRRenderModels()->GetComponentStateForDevicePath( szBuffer, vr::k_pch_Controller_Component_Tip, inputValue, &controllerState, &componentState ) )
			return componentState.mTrackingToComponentLocal;
	}

	// Not a hand controller role or the tip lookup failed: identity
	const vr::HmdMatrix34_t identity =
	{
		1.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f
	};

	return identity;
}

bool CVRSystem::CheckOverlayIntersectionForController( vr::VROverlayHandle_t overlayHandle, vr::ETrackedControllerRole controllerRole )
{
	vr::TrackedDeviceIndex_t deviceIndex = m_pSystem->GetTrackedDeviceIndexForControllerRole( controllerRole );
	if ( deviceIndex == vr::k_unTrackedDeviceIndexInvalid || deviceIndex >= vr::k_unMaxTrackedDeviceCount )
		return false;

	const vr::TrackedDevicePose_t &controllerPose = m_Poses[deviceIndex];
	if ( !controllerPose.bPoseIsValid )
		return false;

	VMatrix controllerVMatrix = VMatrixFromHmdMatrix( controllerPose.mDeviceToAbsoluteTracking );
	VMatrix tipVMatrix = VMatrixFromHmdMatrix( GetControllerTipMatrix( controllerRole ) );
	tipVMatrix.MatrixMul( controllerVMatrix, controllerVMatrix );

	vr::VROverlayIntersectionParams_t params = {};
	vr::VROverlayIntersectionResults_t results = {};

	params.eOrigin = vr::VRCompositor()->GetTrackingSpace();
	params.vSource.v[0] = controllerVMatrix.m[3][0];
	params.vSource.v[1] = controllerVMatrix.m[3][1];
	params.vSource.v[2] = controllerVMatrix.m[3][2];
	params.vDirection.v[0] = -controllerVMatrix.m[2][0];
	params.vDirection.v[1] = -controllerVMatrix.m[2][1];
	params.vDirection.v[2] = -controllerVMatrix.m[2][2];

	return m_pOverlay->ComputeOverlayIntersection( overlayHandle, &params, &results );
}

//-----------------------------------------------------------------------------
// View / aim helpers
//-----------------------------------------------------------------------------
Vector CVRSystem::GetRightControllerAbsPos() const
{
	Vector position = m_vecSetupOrigin + m_vecRightControllerPosRel + Vector( 0, 0, vr_camera_height.GetFloat() );

	if ( vr_6dof.GetBool() )
		position += m_vecHmdPosRelative;

	return position;
}

Vector CVRSystem::GetViewOrigin( const Vector &setupOrigin ) const
{
	Vector center = setupOrigin + Vector( 0, 0, vr_camera_height.GetFloat() );

	if ( vr_6dof.GetBool() )
		center += m_vecHmdPosRelative;

	return center + ( m_vecHmdForward * -( m_flEyeZ * vr_scale.GetFloat() ) );
}

Vector CVRSystem::GetViewOriginLeft( const Vector &setupOrigin ) const
{
	return GetViewOrigin( setupOrigin ) - m_vecHmdRight * ( ( m_flIpd * vr_ipd_scale.GetFloat() * vr_scale.GetFloat() ) / 2.0f );
}

Vector CVRSystem::GetViewOriginRight( const Vector &setupOrigin ) const
{
	return GetViewOrigin( setupOrigin ) + m_vecHmdRight * ( ( m_flIpd * vr_ipd_scale.GetFloat() * vr_scale.GetFloat() ) / 2.0f );
}

Vector CVRSystem::GetRecommendedViewmodelAbsPos( const Vector &eyePosition ) const
{
	Vector viewmodelPos = eyePosition + m_vecRightControllerPosRel + Vector( 0, 0, vr_camera_height.GetFloat() );
	if ( vr_6dof.GetBool() )
		viewmodelPos += m_vecHmdPosRelative;

	viewmodelPos -= m_vecViewmodelForward * m_vecViewmodelPosOffset.x;
	viewmodelPos -= m_vecViewmodelRight * m_vecViewmodelPosOffset.y;
	viewmodelPos -= m_vecViewmodelUp * m_vecViewmodelPosOffset.z;

	return viewmodelPos;
}

QAngle CVRSystem::GetRecommendedViewmodelAbsAngle() const
{
	QAngle result;
	VectorAngles( m_vecViewmodelForward, m_vecViewmodelUp, result );
	return result;
}

void CVRSystem::OverrideViewModelView( Vector &eyeOrigin, QAngle &eyeAngles )
{
	if ( !m_bActive )
		return;

	eyeOrigin = GetRecommendedViewmodelAbsPos( eyeOrigin );
	eyeAngles = GetRecommendedViewmodelAbsAngle();
}

void CVRSystem::OnPlayerPortalled( const QAngle &angBefore, const QAngle &angAfter )
{
	if ( !m_bActive || angBefore == angAfter )
		return;

	m_angPortalRotationOffset = angAfter - angBefore;
	m_bApplyPortalRotationOffset = true;
}

Vector CVRSystem::TraceAim( C_BasePlayer *pLocalPlayer ) const
{
	Vector vecStart = GetRightControllerAbsPos();
	Vector vecEnd = vecStart + m_vecRightControllerForward * MAX_TRACE_LENGTH;

	trace_t tr;
	CVRTraceFilterSkipNPCsAndPlayers traceFilter( pLocalPlayer, COLLISION_GROUP_NONE );
	UTIL_TraceLine( vecStart, vecEnd, MASK_SHOT | MASK_SHOT_HULL, &traceFilter, &tr );

	return tr.endpos;
}

// Moves an eye through a portal when the head goes through one, so the view isn't clipped by the portal wall
Vector CVRSystem::TraceEye( C_BasePlayer *pLocalPlayer, const Vector &cameraPos, const Vector &eyePos, QAngle &eyeAngle ) const
{
	Ray_t ray;
	ray.Init( cameraPos, eyePos );

	trace_t tr;
	CVRTraceFilterSkipNPCsAndPlayers traceFilter( pLocalPlayer, COLLISION_GROUP_NONE );
	enginetrace->TraceRay( ray, MASK_SHOT | MASK_SHOT_HULL, &traceFilter, &tr );

	float flWallHitFraction = tr.fraction + 0.01f;
	CPortal_Base2D *pPortal = UTIL_Portal_FirstAlongRay( ray, flWallHitFraction );

	if ( tr.DidHit() && pPortal )
	{
		float flRayHitFraction = UTIL_IntersectRayWithPortal( ray, pPortal );
		Vector vHitPoint = ray.m_Start + ray.m_Delta * flRayHitFraction;

		const VMatrix &matrix = pPortal->MatrixThisToLinked();
		eyeAngle = TransformAnglesToWorldSpace( eyeAngle, matrix.As3x4() );

		return matrix * vHitPoint;
	}

	return eyePos;
}

//-----------------------------------------------------------------------------
// Crosshair
//-----------------------------------------------------------------------------
bool CVRSystem::WantsCrosshair() const
{
	return !m_bActive || vr_aimmode.GetInt() == 1;
}

// Moves a HUD texture drawn around the screen center to the point the controller aims at
bool CVRSystem::AdjustHudTexturePosition( int &x, int &y )
{
	if ( !m_bActive )
		return false;

	if ( !m_bRenderingHud && !m_bRenderingWindowHud && !m_bRenderingEyeCrosshair )
		return false;

	if ( m_bRenderingHud )
	{
		// The crosshairs are drawn in the eyes, not on the HUD overlay
		x = y = -100000;
		return true;
	}

	int screenWidth, screenHeight;
	vgui::surface()->GetScreenSize( screenWidth, screenHeight );

	if ( m_bRenderingEyeCrosshair )
	{
		// Eye render target: project the aim point with the current eye
		Vector forward, right, up;
		AngleVectors( m_angCurrentEyeAngles, &forward, &right, &up );
		Vector toAim = m_vecAimPos - m_vecCurrentEyeOrigin;
		float flDepth = DotProduct( toAim, forward );
		if ( flDepth < 1.0f )
		{
			x = y = -100000;
			return true;
		}

		float flTanHalfFovX = tanf( DEG2RAD( m_flFov * 0.5f ) );
		float flTanHalfFovY = flTanHalfFovX / m_flAspect;
		float flAimX = 0.5f * ( DotProduct( toAim, right ) / ( flDepth * flTanHalfFovX ) + 1.0f ) * m_nRenderWidth;
		float flAimY = 0.5f * ( -DotProduct( toAim, up ) / ( flDepth * flTanHalfFovY ) + 1.0f ) * m_nRenderHeight;

		x = (int)( flAimX + ( x - screenWidth * 0.5f ) );
		y = (int)( flAimY + ( y - screenHeight * 0.5f ) );
		return true;
	}

	if ( m_bRenderingWindowHud )
	{
		// Game window: it shows the centered part of the left eye (see VRD3D_MirrorToBackBuffer)
		Vector forward, right, up;
		AngleVectors( m_angLeftEyeAngles, &forward, &right, &up );
		Vector toAim = m_vecAimPos - m_vecLeftEyeOrigin;
		float flDepth = DotProduct( toAim, forward );
		if ( flDepth < 1.0f )
		{
			x = y = -100000;
			return true;
		}

		float flTanHalfFovX = tanf( DEG2RAD( m_flFov * 0.5f ) );
		float flTanHalfFovY = flTanHalfFovX / m_flAspect;
		float flEyeX = 0.5f * ( DotProduct( toAim, right ) / ( flDepth * flTanHalfFovX ) + 1.0f ) * m_nRenderWidth;
		float flEyeY = 0.5f * ( -DotProduct( toAim, up ) / ( flDepth * flTanHalfFovY ) + 1.0f ) * m_nRenderHeight;

		// Same crop as the mirror
		float flSrcWidth = (float)m_nRenderWidth;
		float flSrcHeight = flSrcWidth * screenHeight / screenWidth;
		if ( flSrcHeight > m_nRenderHeight )
		{
			flSrcHeight = (float)m_nRenderHeight;
			flSrcWidth = flSrcHeight * screenWidth / screenHeight;
		}
		float flScale = screenWidth / flSrcWidth;
		float flAimX = ( flEyeX - ( m_nRenderWidth - flSrcWidth ) * 0.5f ) * flScale;
		float flAimY = ( flEyeY - ( m_nRenderHeight - flSrcHeight ) * 0.5f ) * flScale;

		x = (int)( flAimX + ( x - screenWidth * 0.5f ) );
		y = (int)( flAimY + ( y - screenHeight * 0.5f ) );
		return true;
	}

	// HUD overlay: project the aim point onto the overlay plane

	Vector forward, right, up;
	AngleVectors( m_angHmdAbs, &forward, &right, &up );

	Vector toAim = m_vecAimPos - m_vecHudOrigin;
	float flDepth = DotProduct( toAim, forward );
	if ( flDepth < 1.0f )
	{
		// Behind the eye: move it far outside the view instead of letting it be drawn at the center
		x = y = -100000;
		return true;
	}

	// Intersection with the overlay plane (vr_hud_distance in front of the eyes, vr_hud_size wide)
	const float flDistance = vr_hud_distance.GetFloat();
	const float flHudWidth = vr_hud_size.GetFloat();
	const float flHudHeight = flHudWidth * screenHeight / screenWidth;

	float flPlaneX = DotProduct( toAim, right ) / flDepth * flDistance;
	float flPlaneY = DotProduct( toAim, up ) / flDepth * flDistance;

	// Meters to pixels of the HUD
	float flAimX = ( flPlaneX / flHudWidth + 0.5f ) * screenWidth;
	float flAimY = ( 0.5f - flPlaneY / flHudHeight ) * screenHeight;

	x = (int)( flAimX + ( x - screenWidth * 0.5f ) );
	y = (int)( flAimY + ( y - screenHeight * 0.5f ) );
	return true;
}

void CVRSystem::RenderHud( const CViewSetup &hudViewSetupIn, ITexture *pRenderTarget )
{
	CMatRenderContextPtr pRenderContext( materials );

	int nScreenWidth, nScreenHeight;
	vgui::surface()->GetScreenSize( nScreenWidth, nScreenHeight );

	CViewSetup hudViewSetup = hudViewSetupIn;
	hudViewSetup.x = 0;
	hudViewSetup.y = 0;
	hudViewSetup.width = nScreenWidth;
	hudViewSetup.height = nScreenHeight;
	hudViewSetup.m_nUnscaledWidth = nScreenWidth;
	hudViewSetup.m_nUnscaledHeight = nScreenHeight;

	Frustum frustum;
	render->Push2DView( pRenderContext, hudViewSetup, 0, pRenderTarget, frustum );

	if ( pRenderTarget )
	{
		// Black is turned into transparency on the overlay
		pRenderContext->ClearColor4ub( 0, 0, 0, 0 );
		pRenderContext->ClearBuffers( true, false );
	}

	VGui_PreRender();

	CUtlVector< vgui::VPANEL > vecHudPanels;
	vecHudPanels.AddToTail( VGui_GetClientDLLRootPanel() );
	vecHudPanels.AddToTail( VGui_GetFullscreenRootVPANEL() );
	vecHudPanels.AddToTail( enginevgui->GetPanel( PANEL_CLIENTDLL_TOOLS ) );
	PositionHudPanels( vecHudPanels, hudViewSetup );

	m_bRenderingHud = ( pRenderTarget != NULL );
	m_bRenderingWindowHud = !m_bRenderingHud;
	AllowCurrentViewAccess( true );
	render->VGui_Paint( PAINT_INGAMEPANELS );
	AllowCurrentViewAccess( false );
	m_bRenderingHud = false;
	m_bRenderingWindowHud = false;

	VGui_PostRender();
	GetClientMode()->PostRenderVGui();
	pRenderContext->Flush( false );

	if ( pRenderTarget )
	{
		VRD3D_CopyCurrentRenderTarget( VRD3D_TEXTURE_HUD );
	}

	render->PopView( pRenderContext, frustum );
}

void CVRSystem::RenderEyeCrosshair( ITexture *pEyeTexture )
{
	static const char *s_pCrosshairElements[] = { "CHudCrosshair", "CHUDQuickInfo" };

	CMatRenderContextPtr pRenderContext( materials );

	CViewSetup eyeSetup;
	eyeSetup.x = 0;
	eyeSetup.y = 0;
	eyeSetup.width = m_nRenderWidth;
	eyeSetup.height = m_nRenderHeight;
	eyeSetup.m_nUnscaledWidth = m_nRenderWidth;
	eyeSetup.m_nUnscaledHeight = m_nRenderHeight;

	Frustum frustum;
	render->Push2DView( pRenderContext, eyeSetup, 0, pEyeTexture, frustum );

	m_bRenderingEyeCrosshair = true;
	AllowCurrentViewAccess( true );
	for ( int i = 0; i < ARRAYSIZE( s_pCrosshairElements ); ++i )
	{
		vgui::Panel *pPanel = dynamic_cast< vgui::Panel * >( GetHud().FindElement( s_pCrosshairElements[i] ) );
		if ( pPanel && pPanel->IsVisible() )
		{
			vgui::surface()->PaintTraverseEx( pPanel->GetVPanel(), false );
		}
	}
	AllowCurrentViewAccess( false );
	m_bRenderingEyeCrosshair = false;

	render->PopView( pRenderContext, frustum );
}

bool CVRSystem::GetEyeHudPanelBounds( int &x, int &y, int &w, int &h ) const
{
	if ( !m_bActive || !m_bRenderingEye )
		return false;

	vgui::surface()->GetScreenSize( w, h );
	x = ( (int)m_nRenderWidth - w ) / 2;
	y = ( (int)m_nRenderHeight - h ) / 2;
	return true;
}

bool CVRSystem::BeginAimedHudDraw( int &x, int &y, int nSavedClip[4] )
{
	if ( !AdjustHudTexturePosition( x, y ) )
		return false;

	vgui::surface()->GetClipRect( nSavedClip[0], nSavedClip[1], nSavedClip[2], nSavedClip[3] );
	int nScreenWidth, nScreenHeight;
	vgui::surface()->GetScreenSize( nScreenWidth, nScreenHeight );
	vgui::surface()->SetClipRect( 0, 0, MAX( nScreenWidth, (int)m_nRenderWidth ), MAX( nScreenHeight, (int)m_nRenderHeight ) );
	return true;
}

void CVRSystem::EndAimedHudDraw( const int nSavedClip[4] )
{
	vgui::surface()->SetClipRect( nSavedClip[0], nSavedClip[1], nSavedClip[2], nSavedClip[3] );
}

//-----------------------------------------------------------------------------
// CVRPortalledAngleWatcher
//-----------------------------------------------------------------------------
CVRPortalledAngleWatcher::CVRPortalledAngleWatcher()
{
	m_bActive = VR_IsActive();
	if ( m_bActive )
		engine->GetViewAngles( m_angBefore );
}

CVRPortalledAngleWatcher::~CVRPortalledAngleWatcher()
{
	if ( !m_bActive )
		return;

	QAngle angAfter;
	engine->GetViewAngles( angAfter );
	VRSystem()->OnPlayerPortalled( m_angBefore, angAfter );
}
