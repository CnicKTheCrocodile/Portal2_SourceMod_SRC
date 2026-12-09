//========= Portal 2 VR ============//
//
// Purpose: OpenVR integration of the client (head and controller tracking,
//          stereo rendering, VR input, menu overlay).
//
//          Port of the portal2vr hooks into native client code. Enabled with
//          the -vr command line parameter, works with the stock d3d9.dll
//          (frames are handed to SteamVR through D3D11, see vr_d3d.h).
//
//=============================================================================//

#ifndef VR_SYSTEM_H
#define VR_SYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "openvr.h"
#include "mathlib/vmatrix.h"
#include "materialsystem/materialsystemutil.h"

class CViewSetup;
class CUserCmd;
class ITexture;
class IMaterialSystem;
class CViewRender;
class C_BasePlayer;

struct VRTrackedDevicePose_t
{
	Vector m_vecPos;
	Vector m_vecVel;
	QAngle m_angAng;
	QAngle m_angAngVel;
};

class CVRSystem
{
public:
	CVRSystem();

	// -vr on the command line
	static bool IsRequested();

	bool Init( IMaterialSystem *pMaterialSystem );
	void Shutdown();
	void PostInit();

	bool IsActive() const { return m_bActive; }

	// Render targets, created from CBaseClientRenderTargets::InitClientRenderTargets
	void CreateRenderTargets( IMaterialSystem *pMaterialSystem );
	void ReleaseRenderTargets();

	// Renders both eyes (and optionally the window) instead of the regular view
	void RenderStereo( CViewRender *pViewRender, const CViewSetup &view, const CViewSetup &hudViewSetup, int nClearFlags, int whatToDraw );

	// End of the frame: submits to SteamVR, updates tracking and input
	void OnFrameEnd();
	static void OnPresentCallback();

	// Background thread: keeps SteamVR fed while the game thread is blocked (map loading)
	static void KeepAliveTick();
	void KeepAlive();

	// The loading screen was painted (game thread, during map loading): copy it for the headset
	void OnLoadingScreenPainted();

	// FRAME_RENDER_END: finds the engine D3D9 device, then runs OnFrameEnd
	void OnClientFrameEnd();

	// Player movement / view angles from the VR input
	void CreateMove( CUserCmd *pCmd );

	// Viewmodel follows the right controller
	void OverrideViewModelView( Vector &eyeOrigin, QAngle &eyeAngles );

	// Engine view angles changed while going through a portal
	void OnPlayerPortalled( const QAngle &angBefore, const QAngle &angAfter );

	// HUD textures (crosshair) are moved to the point the controller aims at
	bool AdjustHudTexturePosition( int &x, int &y );

	// While an eye is rendered: the HUD panels keep the window size and are centered in the eye
	// render target, so the HUD laid out for the window (titles, messages) is centered in the eye.
	bool GetEyeHudPanelBounds( int &x, int &y, int &w, int &h ) const;

	// Paints the HUD (window layout) into pRenderTarget (HUD overlay) or into the current target (game window)
	void RenderHud( const CViewSetup &hudViewSetup, ITexture *pRenderTarget );

	// Paints the crosshairs into the eye being rendered, at the aim point (not on the HUD overlay)
	void RenderEyeCrosshair( ITexture *pEyeTexture );

	// Wraps HUD drawing centered on the screen (crosshair) so it is drawn at the aim point:
	// moves x/y and widens the clip rect (the HUD panel is only as big as the window).
	// Returns false (nothing changed) when VR isn't rendering an eye.
	bool BeginAimedHudDraw( int &x, int &y, int nSavedClip[4] );
	void EndAimedHudDraw( const int nSavedClip[4] );
	bool WantsCrosshair() const;
	void SetCrosshairVisible( bool bVisible ) { m_bDrawCrosshair = bVisible; }

	// Takes the current headset position as the eye position (vr_recenter)
	void Recenter();

	float GetFOV() const { return m_flFov; }
	unsigned int GetRenderWidth() const { return m_nRenderWidth; }
	unsigned int GetRenderHeight() const { return m_nRenderHeight; }

	Vector GetRightControllerAbsPos() const;
	QAngle GetRightControllerAbsAngle() const { return m_angRightControllerAbs; }
	const Vector &GetRightControllerForward() const { return m_vecRightControllerForward; }

private:
	void SetActionManifest( const char *pFileName );
	void InstallApplicationManifest( const char *pFileName );

	void SubmitVRTextures();
	void RepositionOverlays();
	void UpdatePosesAndActions();
	void GetPoses();
	void GetPoseData( const vr::TrackedDevicePose_t &poseRaw, VRTrackedDevicePose_t &poseOut );
	void GetViewParameters();
	void UpdateHMDAngles();
	void UpdateTracking();
	void UpdateLaserPointer( C_BasePlayer *pLocalPlayer );
	void ProcessMenuInput();
	void ProcessInput();
	void ResetPosition();

	bool PressedDigitalAction( vr::VRActionHandle_t actionHandle, bool bCheckIfActionChanged = false );
	bool GetAnalogActionData( vr::VRActionHandle_t actionHandle, vr::InputAnalogActionData_t &analogDataOut );

	VMatrix VMatrixFromHmdMatrix( const vr::HmdMatrix34_t &hmdMat );
	vr::HmdMatrix34_t GetControllerTipMatrix( vr::ETrackedControllerRole controllerRole );
	bool CheckOverlayIntersectionForController( vr::VROverlayHandle_t overlayHandle, vr::ETrackedControllerRole controllerRole );

	Vector GetViewOrigin( const Vector &setupOrigin ) const;
	Vector GetViewOriginLeft( const Vector &setupOrigin ) const;
	Vector GetViewOriginRight( const Vector &setupOrigin ) const;
	Vector GetRecommendedViewmodelAbsPos( const Vector &eyePosition ) const;
	QAngle GetRecommendedViewmodelAbsAngle() const;

	Vector TraceAim( C_BasePlayer *pLocalPlayer ) const;
	Vector TraceEye( C_BasePlayer *pLocalPlayer, const Vector &cameraPos, const Vector &eyePos, QAngle &eyeAngle ) const;

private:
	bool m_bActive;
	bool m_bRenderedNewFrame;
	bool m_bTriedLateRenderTargets;

	vr::IVRSystem *m_pSystem;
	vr::IVRInput *m_pInput;
	vr::IVROverlay *m_pOverlay;
	vr::VROverlayHandle_t m_hMainMenuOverlay;

	bool m_bRenderTargetsCreated;
	unsigned int m_nWindowWidth;
	unsigned int m_nWindowHeight;

	CTextureReference m_LeftEyeTexture;
	CTextureReference m_RightEyeTexture;
	CTextureReference m_HudTexture;
	vr::VROverlayHandle_t m_hHudOverlay;
	bool m_bRenderingHud;			// HUD painted for the overlay
	bool m_bRenderingWindowHud;
	bool m_bRenderingEyeCrosshair;
	bool m_bEyeFrameSubmitted;		// the eye textures hold a game frame (resubmitted while the game hitches)	// crosshairs painted into an eye		// HUD painted over the left eye shown in the game window
	Vector m_vecLeftEyeOrigin;
	QAngle m_angLeftEyeAngles;
	Vector m_vecHudOrigin;		// between the eyes, the HUD overlay is placed relative to it

	unsigned int m_nRenderWidth;
	unsigned int m_nRenderHeight;
	float m_flAspect;
	float m_flFov;

	vr::VRTextureBounds_t m_TextureBounds[2];
	vr::TrackedDevicePose_t m_Poses[vr::k_unMaxTrackedDeviceCount];

	VRTrackedDevicePose_t m_HmdPose;
	VRTrackedDevicePose_t m_LeftControllerPose;
	VRTrackedDevicePose_t m_RightControllerPose;

	Vector m_vecEyeToHeadLeft;
	Vector m_vecEyeToHeadRight;
	float m_flIpd;
	float m_flEyeZ;

	Vector m_vecHmdForward;
	Vector m_vecHmdRight;
	Vector m_vecHmdUp;
	QAngle m_angHmdAbs;

	Vector m_vecHmdPosRelativeRaw;
	Vector m_vecHmdPosRelativeRawPrev;
	Vector m_vecHmdPosRelative;
	Vector m_vecCenter;
	Vector m_vecSetupOrigin;

	Vector m_vecRightControllerPosRel;
	QAngle m_angLeftControllerAbs;
	QAngle m_angRightControllerAbs;

	Vector m_vecLeftControllerForward;
	Vector m_vecLeftControllerRight;
	Vector m_vecLeftControllerUp;
	Vector m_vecRightControllerForward;
	Vector m_vecRightControllerRight;
	Vector m_vecRightControllerUp;

	Vector m_vecViewmodelForward;
	Vector m_vecViewmodelRight;
	Vector m_vecViewmodelUp;
	Vector m_vecViewmodelPosOffset;

	Vector m_vecAimPos;
	bool m_bDrawCrosshair;
	bool m_bRoomscaleActive;
	bool m_bPressedTurn;
	bool m_bCentered;

	// Eye being rendered (crosshair projection)
	bool m_bRenderingEye;
	Vector m_vecCurrentEyeOrigin;
	QAngle m_angCurrentEyeAngles;

	bool m_bApplyPortalRotationOffset;
	QAngle m_angPortalRotationOffset;
	QAngle m_angRotationOffset;

	double m_flPrevFrameTime;
	volatile double m_flLastGameFrameTime;	// last OnFrameEnd (read by the keep alive thread)
	bool m_bKeepAliveActive;				// the keep alive thread is submitting frames
	bool m_bLoadingImageReady;				// the window texture holds the loading screen

	// Action set
	vr::VRActionSetHandle_t m_ActionSet;
	vr::VRActiveActionSet_t m_ActiveActionSet;

	// Actions
	vr::VRActionHandle_t m_ActionJump;
	vr::VRActionHandle_t m_ActionPrimaryAttack;
	vr::VRActionHandle_t m_ActionSecondaryAttack;
	vr::VRActionHandle_t m_ActionReload;
	vr::VRActionHandle_t m_ActionWalk;
	vr::VRActionHandle_t m_ActionTurn;
	vr::VRActionHandle_t m_ActionUse;
	vr::VRActionHandle_t m_ActionNextItem;
	vr::VRActionHandle_t m_ActionPrevItem;
	vr::VRActionHandle_t m_ActionResetPosition;
	vr::VRActionHandle_t m_ActionCrouch;
	vr::VRActionHandle_t m_ActionFlashlight;
	vr::VRActionHandle_t m_ActionActivateVR;
	vr::VRActionHandle_t m_MenuSelect;
	vr::VRActionHandle_t m_MenuBack;
	vr::VRActionHandle_t m_MenuUp;
	vr::VRActionHandle_t m_MenuDown;
	vr::VRActionHandle_t m_MenuLeft;
	vr::VRActionHandle_t m_MenuRight;
	vr::VRActionHandle_t m_Spray;
	vr::VRActionHandle_t m_Scoreboard;
	vr::VRActionHandle_t m_ShowHUD;
	vr::VRActionHandle_t m_Pause;
};

// Creates the VR system; it only starts when -vr is on the command line
bool VRSystem_Init( IMaterialSystem *pMaterialSystem );

// NULL before VRSystem_Init (check IsActive() to know if VR is running)
CVRSystem *VRSystem();

// True when VR is running (shortcut for the call sites in the game code)
inline bool VR_IsActive()
{
	CVRSystem *pVR = VRSystem();
	return pVR && pVR->IsActive();
}

// Scoped watcher: passes the engine view angle change done by a portal teleport to the VR system
class CVRPortalledAngleWatcher
{
public:
	CVRPortalledAngleWatcher();
	~CVRPortalledAngleWatcher();

private:
	QAngle m_angBefore;
	bool m_bActive;
};

#endif // VR_SYSTEM_H
