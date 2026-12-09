//========= Portal 2 VR ============//
//
// Purpose: Hands the D3D9 frames of the game to SteamVR without a custom d3d9.dll.
//
//          OpenVR can't take D3D9 textures, so each eye (and the window for the
//          menu overlay) is copied on the GPU into a D3D9Ex shared texture that
//          is opened by a D3D11 device; the D3D11 textures are submitted.
//          With a plain D3D9 device (-nod3d9ex) the frames are read back to
//          system memory instead (slower).
//
//          The engine doesn't expose its D3D9 device on PC: it is found in the
//          data of shaderapidx9.dll (pointer to an object implemented by
//          d3d9.dll that answers to IDirect3DDevice9). No function is patched.
//
//          Kept free of Source and D3D headers: d3d9.h / d3d11.h are only
//          included by vr_d3d.cpp.
//
//=============================================================================//

#ifndef VR_D3D_H
#define VR_D3D_H
#ifdef _WIN32
#pragma once
#endif

enum VRD3DTexture_t
{
	VRD3D_TEXTURE_LEFT_EYE = 0,
	VRD3D_TEXTURE_RIGHT_EYE,
	VRD3D_TEXTURE_WINDOW,
	VRD3D_TEXTURE_BLANK,	// black, submitted to the eyes while the menu overlay is shown
	VRD3D_TEXTURE_HUD,		// HUD shown on an overlay in front of the player (black becomes transparent)

	VRD3D_TEXTURE_COUNT
};

typedef void ( *VRD3DPresentCallback_t )();

// pfnOnPresent is called at the end of every client frame (see VRD3D_OnClientFrameEnd),
// once the engine device was found and the D3D11 side created.
bool VRD3D_Init( unsigned int nEyeWidth, unsigned int nEyeHeight, VRD3DPresentCallback_t pfnOnPresent );
void VRD3D_Shutdown();

// True once the engine device was found and the shared textures exist
bool VRD3D_IsReady();

// Call at the end of each client frame (FRAME_RENDER_END): finds the engine device the
// first time, then runs the frame update callback
void VRD3D_OnClientFrameEnd();

// Current state, for the vr_status console command
const char *VRD3D_GetStatus();
const char *VRD3D_GetRendererInfo();

// Copies the render target bound on the D3D9 device into the shared eye texture
bool VRD3D_CopyCurrentRenderTarget( VRD3DTexture_t texture );

// Copies the back buffer (game window, menus) into the shared window texture
bool VRD3D_CopyBackBuffer( unsigned int &nWidth, unsigned int &nHeight );

// Draws an eye (already copied) into the back buffer, letterboxed, so the PC window shows the game
bool VRD3D_MirrorToBackBuffer( VRD3DTexture_t texture );

// Waits until the D3D9 copies are finished on the GPU (call before submitting)
void VRD3D_WaitForCopies();

// ID3D11Texture2D to submit to OpenVR (TextureType_DirectX), NULL if not created
void *VRD3D_GetSubmitTexture( VRD3DTexture_t texture );

#endif // VR_D3D_H
