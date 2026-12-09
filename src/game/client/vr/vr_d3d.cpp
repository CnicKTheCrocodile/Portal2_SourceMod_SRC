//========= Portal 2 VR ============//
//
// Purpose: Hands the D3D9 frames of the game to SteamVR without a custom d3d9.dll.
//
//          - D3D9Ex device: GPU copy into D3D9Ex shared textures opened by D3D11.
//          - Plain D3D9 device: GPU copy into a render target, read back to
//            system memory and uploaded into D3D11 textures (slower).
//
//=============================================================================//

#include <windows.h>
#include <stdio.h>
#include <d3d9.h>
#include <d3d11.h>
#include <dxgi.h>
#include "vr/vr_d3d.h"

#pragma comment( lib, "d3d11.lib" )
#pragma comment( lib, "dxgi.lib" )

struct VRSharedTexture_t
{
	IDirect3DTexture9 *m_pD3D9Texture;		// render target (shared with D3D11 in D3D9Ex mode)
	IDirect3DSurface9 *m_pD3D9Surface;
	IDirect3DSurface9 *m_pSysMemSurface;	// read back copy (plain D3D9 mode)
	ID3D11Texture2D *m_pD3D11Texture;
	unsigned int m_nWidth;
	unsigned int m_nHeight;
	bool m_bNeedsUpload;
};


static int s_nFrameCount = 0;
static VRD3DPresentCallback_t s_pfnOnPresent = NULL;
static bool s_bInPresentCallback = false;
static unsigned int s_nEyeWidth = 0;
static unsigned int s_nEyeHeight = 0;

static IDirect3DDevice9 *s_pD3D9Device = NULL;
static IDirect3DDevice9Ex *s_pD3D9DeviceEx = NULL;	// NULL in plain D3D9 mode
static ID3D11Device *s_pD3D11Device = NULL;
static ID3D11DeviceContext *s_pD3D11Context = NULL;
static IDirect3DQuery9 *s_pCopyQuery = NULL;
static bool s_bCopyPending = false;
static bool s_bDeviceFailed = false;
static VRSharedTexture_t s_Textures[VRD3D_TEXTURE_COUNT];
static char s_szStatus[512] = "VR D3D: not initialized";

static void VRD3D_SetStatus( const char *pStatus )
{
	_snprintf_s( s_szStatus, sizeof( s_szStatus ), _TRUNCATE, "VR D3D: %s", pStatus );
	OutputDebugStringA( s_szStatus );
	OutputDebugStringA( "\n" );
}

const char *VRD3D_GetStatus()
{
	return s_szStatus;
}

// Which renderer modules are loaded in the process (diagnostics)
const char *VRD3D_GetRendererInfo()
{
	static char s_szInfo[256];
	_snprintf_s( s_szInfo, sizeof( s_szInfo ), _TRUNCATE, "VR D3D: %d frames; shaderapidx9.dll %s, shaderapivk.dll %s, d3d9.dll %s, dxvk_d3d9.dll %s",
		s_nFrameCount,
		GetModuleHandleA( "shaderapidx9.dll" ) ? "loaded" : "-",
		GetModuleHandleA( "shaderapivk.dll" ) ? "loaded" : "-",
		GetModuleHandleA( "d3d9.dll" ) ? "loaded" : "-",
		GetModuleHandleA( "dxvk_d3d9.dll" ) ? "loaded" : "-" );
	return s_szInfo;
}

//-----------------------------------------------------------------------------
// Textures
//-----------------------------------------------------------------------------
static void VRD3D_ReleaseTexture( VRSharedTexture_t &texture )
{
	if ( texture.m_pD3D11Texture )
		texture.m_pD3D11Texture->Release();
	if ( texture.m_pSysMemSurface )
		texture.m_pSysMemSurface->Release();
	if ( texture.m_pD3D9Surface )
		texture.m_pD3D9Surface->Release();
	if ( texture.m_pD3D9Texture )
		texture.m_pD3D9Texture->Release();

	ZeroMemory( &texture, sizeof( texture ) );
}

static bool VRD3D_CreateTexture( VRSharedTexture_t &texture, unsigned int nWidth, unsigned int nHeight )
{
	VRD3D_ReleaseTexture( texture );

	if ( s_pD3D9DeviceEx )
	{
		// Shared render target opened by D3D11
		HANDLE hShared = NULL;
		if ( FAILED( s_pD3D9DeviceEx->CreateTexture( nWidth, nHeight, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &texture.m_pD3D9Texture, &hShared ) ) || !hShared )
			return false;

		texture.m_pD3D9Texture->GetSurfaceLevel( 0, &texture.m_pD3D9Surface );

		if ( FAILED( s_pD3D11Device->OpenSharedResource( hShared, __uuidof( ID3D11Texture2D ), (void **)&texture.m_pD3D11Texture ) ) )
		{
			VRD3D_ReleaseTexture( texture );
			return false;
		}
	}
	else
	{
		// Render target + system memory copy, uploaded into a D3D11 texture
		if ( FAILED( s_pD3D9Device->CreateTexture( nWidth, nHeight, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &texture.m_pD3D9Texture, NULL ) ) )
			return false;

		texture.m_pD3D9Texture->GetSurfaceLevel( 0, &texture.m_pD3D9Surface );

		if ( FAILED( s_pD3D9Device->CreateOffscreenPlainSurface( nWidth, nHeight, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &texture.m_pSysMemSurface, NULL ) ) )
		{
			VRD3D_ReleaseTexture( texture );
			return false;
		}

		D3D11_TEXTURE2D_DESC desc;
		ZeroMemory( &desc, sizeof( desc ) );
		desc.Width = nWidth;
		desc.Height = nHeight;
		desc.MipLevels = 1;
		desc.ArraySize = 1;
		desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
		desc.SampleDesc.Count = 1;
		desc.Usage = D3D11_USAGE_DEFAULT;
		desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

		if ( FAILED( s_pD3D11Device->CreateTexture2D( &desc, NULL, &texture.m_pD3D11Texture ) ) )
		{
			VRD3D_ReleaseTexture( texture );
			return false;
		}
	}

	texture.m_nWidth = nWidth;
	texture.m_nHeight = nHeight;
	return true;
}

//-----------------------------------------------------------------------------
// Devices
//-----------------------------------------------------------------------------

// DXGI adapter used by the D3D9 device, so the D3D11 device runs on the same GPU
static IDXGIAdapter *VRD3D_FindAdapter()
{
	IDirect3D9 *pD3D9 = NULL;
	if ( FAILED( s_pD3D9Device->GetDirect3D( &pD3D9 ) ) || !pD3D9 )
		return NULL;

	IDirect3D9Ex *pD3D9Ex = NULL;
	pD3D9->QueryInterface( __uuidof( IDirect3D9Ex ), (void **)&pD3D9Ex );
	pD3D9->Release();
	if ( !pD3D9Ex )
		return NULL;

	D3DDEVICE_CREATION_PARAMETERS creationParams;
	s_pD3D9Device->GetCreationParameters( &creationParams );

	LUID luid;
	HRESULT hr = pD3D9Ex->GetAdapterLUID( creationParams.AdapterOrdinal, &luid );
	pD3D9Ex->Release();
	if ( FAILED( hr ) )
		return NULL;

	IDXGIFactory1 *pFactory = NULL;
	if ( FAILED( CreateDXGIFactory1( __uuidof( IDXGIFactory1 ), (void **)&pFactory ) ) )
		return NULL;

	IDXGIAdapter *pResult = NULL;
	IDXGIAdapter *pAdapter = NULL;
	for ( UINT i = 0; pFactory->EnumAdapters( i, &pAdapter ) != DXGI_ERROR_NOT_FOUND; ++i )
	{
		DXGI_ADAPTER_DESC desc;
		if ( SUCCEEDED( pAdapter->GetDesc( &desc ) ) &&
			 desc.AdapterLuid.LowPart == luid.LowPart && desc.AdapterLuid.HighPart == luid.HighPart )
		{
			pResult = pAdapter;
			break;
		}
		pAdapter->Release();
	}

	pFactory->Release();
	return pResult;
}

static void VRD3D_ReleaseDevice()
{
	for ( int i = 0; i < VRD3D_TEXTURE_COUNT; ++i )
		VRD3D_ReleaseTexture( s_Textures[i] );

	if ( s_pCopyQuery )
	{
		s_pCopyQuery->Release();
		s_pCopyQuery = NULL;
	}

	if ( s_pD3D11Context )
	{
		s_pD3D11Context->Release();
		s_pD3D11Context = NULL;
	}

	if ( s_pD3D11Device )
	{
		s_pD3D11Device->Release();
		s_pD3D11Device = NULL;
	}

	if ( s_pD3D9DeviceEx )
	{
		s_pD3D9DeviceEx->Release();
		s_pD3D9DeviceEx = NULL;
	}

	if ( s_pD3D9Device )
	{
		s_pD3D9Device->Release();
		s_pD3D9Device = NULL;
	}

	s_bCopyPending = false;
}

// Creates the D3D11 device and the eye textures for the engine device
static bool VRD3D_InitDevice( IDirect3DDevice9 *pDevice, bool bDXVK )
{
	s_pD3D9Device = pDevice;
	s_pD3D9Device->AddRef();

	// DXVK shared handles can't be opened by the native D3D11 runtime: read back instead
	if ( bDXVK || FAILED( pDevice->QueryInterface( __uuidof( IDirect3DDevice9Ex ), (void **)&s_pD3D9DeviceEx ) ) )
		s_pD3D9DeviceEx = NULL;

	IDXGIAdapter *pAdapter = VRD3D_FindAdapter();
	D3D_FEATURE_LEVEL featureLevel;
	HRESULT hr = D3D11CreateDevice( pAdapter, pAdapter ? D3D_DRIVER_TYPE_UNKNOWN : D3D_DRIVER_TYPE_HARDWARE, NULL, 0, NULL, 0, D3D11_SDK_VERSION, &s_pD3D11Device, &featureLevel, &s_pD3D11Context );
	if ( pAdapter )
		pAdapter->Release();

	if ( FAILED( hr ) || !s_pD3D11Device )
	{
		VRD3D_SetStatus( "D3D11CreateDevice failed" );
		return false;
	}

	if ( !VRD3D_CreateTexture( s_Textures[VRD3D_TEXTURE_LEFT_EYE], s_nEyeWidth, s_nEyeHeight ) ||
		 !VRD3D_CreateTexture( s_Textures[VRD3D_TEXTURE_RIGHT_EYE], s_nEyeWidth, s_nEyeHeight ) )
	{
		VRD3D_SetStatus( "could not create the eye textures" );
		return false;
	}

	// Black texture for the eyes while in the menus (SteamVR keeps waiting without scene frames)
	{
		static const unsigned int s_BlackPixels[16 * 16] = { 0 };
		D3D11_TEXTURE2D_DESC desc;
		ZeroMemory( &desc, sizeof( desc ) );
		desc.Width = 16;
		desc.Height = 16;
		desc.MipLevels = 1;
		desc.ArraySize = 1;
		desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
		desc.SampleDesc.Count = 1;
		desc.Usage = D3D11_USAGE_DEFAULT;
		desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

		D3D11_SUBRESOURCE_DATA data;
		data.pSysMem = s_BlackPixels;
		data.SysMemPitch = 16 * 4;
		data.SysMemSlicePitch = 0;
		s_pD3D11Device->CreateTexture2D( &desc, &data, &s_Textures[VRD3D_TEXTURE_BLANK].m_pD3D11Texture );
	}

	s_pD3D9Device->CreateQuery( D3DQUERYTYPE_EVENT, &s_pCopyQuery );

	char szStatus[128];
	_snprintf_s( szStatus, sizeof( szStatus ), _TRUNCATE, "ready (%s%s, eyes %ux%u)", bDXVK ? "DXVK, " : "", s_pD3D9DeviceEx ? "D3D9Ex shared textures" : "D3D9 read back", s_nEyeWidth, s_nEyeHeight );
	VRD3D_SetStatus( szStatus );
	return true;
}


//-----------------------------------------------------------------------------
// Finding the engine device
//-----------------------------------------------------------------------------

static bool VRD3D_IsReadable( const void *pAddress, size_t nSize )
{
	MEMORY_BASIC_INFORMATION mbi;
	if ( !pAddress || !VirtualQuery( pAddress, &mbi, sizeof( mbi ) ) )
		return false;

	const DWORD dwReadable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
	if ( mbi.State != MEM_COMMIT || !( mbi.Protect & dwReadable ) || ( mbi.Protect & PAGE_GUARD ) )
		return false;

	return (const unsigned char *)pAddress + nSize <= (const unsigned char *)mbi.BaseAddress + mbi.RegionSize;
}

static bool VRD3D_IsInModule( const void *pAddress, HMODULE hModule, size_t nImageSize )
{
	return (const unsigned char *)pAddress >= (const unsigned char *)hModule && (const unsigned char *)pAddress < (const unsigned char *)hModule + nImageSize;
}

// Returns the object if it looks like a D3D9 device: IUnknown methods and GetDirect3D (index 6)
// implemented by d3d9.dll, and it answers to IDirect3DDevice9. Nothing is called on the pointer
// before the memory checks.
static IDirect3DDevice9 *VRD3D_ValidateDevice( void *pCandidate, HMODULE hD3D9, size_t nD3D9Size )
{
	if ( !pCandidate || ( (size_t)pCandidate & 3 ) || !VRD3D_IsReadable( pCandidate, sizeof( void * ) ) )
		return NULL;

	void **pVTable = *(void ***)pCandidate;
	if ( !pVTable || ( (size_t)pVTable & 3 ) || !VRD3D_IsReadable( pVTable, 8 * sizeof( void * ) ) )
		return NULL;

	if ( !VRD3D_IsInModule( pVTable[0], hD3D9, nD3D9Size ) || !VRD3D_IsInModule( pVTable[1], hD3D9, nD3D9Size ) ||
		 !VRD3D_IsInModule( pVTable[2], hD3D9, nD3D9Size ) || !VRD3D_IsInModule( pVTable[6], hD3D9, nD3D9Size ) )
		return NULL;

	IDirect3DDevice9 *pDevice = NULL;
	if ( FAILED( ( (IUnknown *)pCandidate )->QueryInterface( __uuidof( IDirect3DDevice9 ), (void **)&pDevice ) ) || !pDevice )
		return NULL;

	pDevice->Release();
	return pDevice;
}

// RVA of the global device pointer of shaderapidx9.dll (Dx9Device()), found in the Portal 2
// build of December 2026. Only a first guess: validated, and the whole data is scanned otherwise.
#define VRD3D_SHADERAPI_DEVICE_RVA 0xDA5D8

// The engine doesn't expose its D3D9 device on PC, but shaderapidx9.dll keeps it in a global
// variable: look for it in the writable data of shaderapidx9.dll.
static IDirect3DDevice9 *VRD3D_FindEngineDevice()
{
	HMODULE hShaderAPI = GetModuleHandleA( "shaderapidx9.dll" );
	HMODULE hD3D9 = GetModuleHandleA( "d3d9.dll" );
	if ( !hShaderAPI || !hD3D9 )
		return NULL;

	IMAGE_NT_HEADERS *pD3D9Nt = (IMAGE_NT_HEADERS *)( (unsigned char *)hD3D9 + ( (IMAGE_DOS_HEADER *)hD3D9 )->e_lfanew );
	const size_t nD3D9Size = pD3D9Nt->OptionalHeader.SizeOfImage;

	IMAGE_NT_HEADERS *pNt = (IMAGE_NT_HEADERS *)( (unsigned char *)hShaderAPI + ( (IMAGE_DOS_HEADER *)hShaderAPI )->e_lfanew );

	// Known location first
	if ( VRD3D_SHADERAPI_DEVICE_RVA + sizeof( void * ) <= pNt->OptionalHeader.SizeOfImage )
	{
		void **pGlobal = (void **)( (unsigned char *)hShaderAPI + VRD3D_SHADERAPI_DEVICE_RVA );
		if ( VRD3D_IsReadable( pGlobal, sizeof( void * ) ) )
		{
			IDirect3DDevice9 *pDevice = VRD3D_ValidateDevice( *pGlobal, hD3D9, nD3D9Size );
			if ( pDevice )
				return pDevice;
		}
	}

	// Scan every writable section, page by page
	IMAGE_SECTION_HEADER *pSection = IMAGE_FIRST_SECTION( pNt );
	for ( int nSection = 0; nSection < pNt->FileHeader.NumberOfSections; ++nSection, ++pSection )
	{
		if ( !( pSection->Characteristics & IMAGE_SCN_MEM_WRITE ) )
			continue;

		unsigned char *pStart = (unsigned char *)hShaderAPI + pSection->VirtualAddress;
		unsigned char *pEnd = pStart + pSection->Misc.VirtualSize;

		for ( unsigned char *pPage = pStart; pPage < pEnd; pPage += 4096 )
		{
			unsigned char *pPageEnd = pPage + 4096 < pEnd ? pPage + 4096 : pEnd;
			if ( !VRD3D_IsReadable( pPage, pPageEnd - pPage ) )
				continue;

			for ( void **p = (void **)pPage; (unsigned char *)( p + 1 ) <= pPageEnd; ++p )
			{
				IDirect3DDevice9 *pDevice = VRD3D_ValidateDevice( *p, hD3D9, nD3D9Size );
				if ( pDevice )
					return pDevice;
			}
		}
	}

	return NULL;
}

void VRD3D_OnClientFrameEnd()
{
	++s_nFrameCount;

	if ( !s_pD3D9Device && !s_bDeviceFailed )
	{
		IDirect3DDevice9 *pDevice = VRD3D_FindEngineDevice();
		if ( !pDevice )
		{
			// The device may not exist yet during the very first frames
			if ( s_nFrameCount > 300 )
			{
				s_bDeviceFailed = true;

				// Describe what's at the known location, to understand why it was rejected
				char szDetail[MAX_PATH + 128] = "shaderapidx9.dll not loaded";
				HMODULE hShaderAPI = GetModuleHandleA( "shaderapidx9.dll" );
				if ( hShaderAPI )
				{
					void **pGlobal = (void **)( (unsigned char *)hShaderAPI + VRD3D_SHADERAPI_DEVICE_RVA );
					void *pObject = VRD3D_IsReadable( pGlobal, sizeof( void * ) ) ? *pGlobal : NULL;
					void **pVTable = ( pObject && VRD3D_IsReadable( pObject, sizeof( void * ) ) ) ? *(void ***)pObject : NULL;

					char szModule[MAX_PATH] = "?";
					HMODULE hOwner = NULL;
					if ( pVTable && VRD3D_IsReadable( pVTable, sizeof( void * ) ) &&
						 GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)pVTable[0], &hOwner ) )
					{
						GetModuleFileNameA( hOwner, szModule, sizeof( szModule ) );
					}

					_snprintf_s( szDetail, sizeof( szDetail ), _TRUNCATE, "object %p, vtable %p, QueryInterface in %s", pObject, pVTable, szModule );
				}

				char szStatus[MAX_PATH + 200];
				_snprintf_s( szStatus, sizeof( szStatus ), _TRUNCATE, "could not find the D3D9 device of the engine in shaderapidx9.dll (%s)", szDetail );
				VRD3D_SetStatus( szStatus );
			}
			return;
		}

		if ( !VRD3D_InitDevice( pDevice, false ) )
		{
			VRD3D_ReleaseDevice();
			s_bDeviceFailed = true;
			return;
		}
	}

	if ( s_pfnOnPresent && s_pD3D9Device && !s_bInPresentCallback )
	{
		s_bInPresentCallback = true;
		s_pfnOnPresent();
		s_bInPresentCallback = false;
	}
}

bool VRD3D_Init( unsigned int nEyeWidth, unsigned int nEyeHeight, VRD3DPresentCallback_t pfnOnPresent )
{
	VRD3D_Shutdown();

	s_nEyeWidth = nEyeWidth;
	s_nEyeHeight = nEyeHeight;
	s_pfnOnPresent = pfnOnPresent;
	s_bDeviceFailed = false;
	s_nFrameCount = 0;

	VRD3D_SetStatus( "looking for the engine device" );
	return true;
}

void VRD3D_Shutdown()
{
	s_pfnOnPresent = NULL;
	VRD3D_ReleaseDevice();
}

bool VRD3D_IsReady()
{
	return s_pD3D9Device != NULL && s_pD3D11Device != NULL;
}

//-----------------------------------------------------------------------------
// Copies
//-----------------------------------------------------------------------------
static bool VRD3D_CopySurface( IDirect3DSurface9 *pSource, VRSharedTexture_t &target )
{
	if ( !pSource || !target.m_pD3D9Surface )
		return false;

	if ( FAILED( s_pD3D9Device->StretchRect( pSource, NULL, target.m_pD3D9Surface, NULL, D3DTEXF_LINEAR ) ) )
		return false;

	target.m_bNeedsUpload = ( target.m_pSysMemSurface != NULL );
	s_bCopyPending = true;
	return true;
}

bool VRD3D_CopyCurrentRenderTarget( VRD3DTexture_t texture )
{
	if ( !s_pD3D9Device || texture < 0 || texture >= VRD3D_TEXTURE_COUNT )
		return false;

	IDirect3DSurface9 *pRenderTarget = NULL;
	if ( FAILED( s_pD3D9Device->GetRenderTarget( 0, &pRenderTarget ) ) || !pRenderTarget )
		return false;

	// The HUD texture follows the size of its render target
	if ( texture == VRD3D_TEXTURE_HUD )
	{
		D3DSURFACE_DESC desc;
		pRenderTarget->GetDesc( &desc );
		VRSharedTexture_t &hud = s_Textures[VRD3D_TEXTURE_HUD];
		if ( ( hud.m_nWidth != desc.Width || hud.m_nHeight != desc.Height ) && !VRD3D_CreateTexture( hud, desc.Width, desc.Height ) )
		{
			pRenderTarget->Release();
			return false;
		}
	}

	bool bResult = VRD3D_CopySurface( pRenderTarget, s_Textures[texture] );
	pRenderTarget->Release();
	return bResult;
}

bool VRD3D_CopyBackBuffer( unsigned int &nWidth, unsigned int &nHeight )
{
	if ( !s_pD3D9Device )
		return false;

	IDirect3DSurface9 *pBackBuffer = NULL;
	if ( FAILED( s_pD3D9Device->GetBackBuffer( 0, 0, D3DBACKBUFFER_TYPE_MONO, &pBackBuffer ) ) || !pBackBuffer )
		return false;

	D3DSURFACE_DESC desc;
	pBackBuffer->GetDesc( &desc );

	// The window size can change (video mode change): recreate the texture
	VRSharedTexture_t &window = s_Textures[VRD3D_TEXTURE_WINDOW];
	if ( window.m_nWidth != desc.Width || window.m_nHeight != desc.Height )
	{
		if ( !VRD3D_CreateTexture( window, desc.Width, desc.Height ) )
		{
			pBackBuffer->Release();
			return false;
		}
	}

	bool bResult = VRD3D_CopySurface( pBackBuffer, window );
	pBackBuffer->Release();

	nWidth = desc.Width;
	nHeight = desc.Height;
	return bResult;
}

bool VRD3D_MirrorToBackBuffer( VRD3DTexture_t texture )
{
	if ( !s_pD3D9Device || texture < 0 || texture >= VRD3D_TEXTURE_COUNT || !s_Textures[texture].m_pD3D9Surface )
		return false;

	IDirect3DSurface9 *pBackBuffer = NULL;
	if ( FAILED( s_pD3D9Device->GetBackBuffer( 0, 0, D3DBACKBUFFER_TYPE_MONO, &pBackBuffer ) ) || !pBackBuffer )
		return false;

	D3DSURFACE_DESC desc;
	pBackBuffer->GetDesc( &desc );

	// Fill the whole window without stretching: crop the centered part of the eye with the window aspect
	const VRSharedTexture_t &eye = s_Textures[texture];
	RECT src;
	LONG nSrcWidth = (LONG)eye.m_nWidth;
	LONG nSrcHeight = (LONG)( (float)eye.m_nWidth * desc.Height / desc.Width );
	if ( nSrcHeight > (LONG)eye.m_nHeight )
	{
		nSrcHeight = (LONG)eye.m_nHeight;
		nSrcWidth = (LONG)( (float)eye.m_nHeight * desc.Width / desc.Height );
	}
	src.left = ( (LONG)eye.m_nWidth - nSrcWidth ) / 2;
	src.top = ( (LONG)eye.m_nHeight - nSrcHeight ) / 2;
	src.right = src.left + nSrcWidth;
	src.bottom = src.top + nSrcHeight;

	HRESULT hr = s_pD3D9Device->StretchRect( eye.m_pD3D9Surface, &src, pBackBuffer, NULL, D3DTEXF_LINEAR );
	pBackBuffer->Release();
	return SUCCEEDED( hr );
}

// Plain D3D9 mode: GPU -> system memory -> D3D11 texture
static void VRD3D_UploadTexture( VRSharedTexture_t &texture )
{
	texture.m_bNeedsUpload = false;

	if ( FAILED( s_pD3D9Device->GetRenderTargetData( texture.m_pD3D9Surface, texture.m_pSysMemSurface ) ) )
		return;

	const bool bHud = ( &texture == &s_Textures[VRD3D_TEXTURE_HUD] );

	D3DLOCKED_RECT locked;
	if ( FAILED( texture.m_pSysMemSurface->LockRect( &locked, NULL, bHud ? 0 : D3DLOCK_READONLY ) ) )
		return;

	if ( bHud )
	{
		// The HUD is drawn on black: use the brightness as alpha so black is transparent on the overlay
		for ( unsigned int y = 0; y < texture.m_nHeight; ++y )
		{
			unsigned char *pPixel = (unsigned char *)locked.pBits + y * locked.Pitch;
			for ( unsigned int x = 0; x < texture.m_nWidth; ++x, pPixel += 4 )
			{
				unsigned char a = pPixel[0] > pPixel[1] ? pPixel[0] : pPixel[1];
				if ( pPixel[2] > a )
					a = pPixel[2];
				pPixel[3] = a;
			}
		}
	}

	s_pD3D11Context->UpdateSubresource( texture.m_pD3D11Texture, 0, NULL, locked.pBits, locked.Pitch, 0 );
	texture.m_pSysMemSurface->UnlockRect();
}

void VRD3D_WaitForCopies()
{
	if ( !s_bCopyPending )
		return;

	if ( s_pD3D9DeviceEx && s_pCopyQuery )
	{
		// No synchronization between D3D9 and D3D11 for shared textures: wait for the D3D9 GPU work
		s_pCopyQuery->Issue( D3DISSUE_END );

		const DWORD dwStart = GetTickCount();
		while ( s_pCopyQuery->GetData( NULL, 0, D3DGETDATA_FLUSH ) == S_FALSE )
		{
			// Safety net if the device is lost
			if ( GetTickCount() - dwStart > 100 )
				break;
		}
	}
	else
	{
		for ( int i = 0; i < VRD3D_TEXTURE_COUNT; ++i )
		{
			if ( s_Textures[i].m_bNeedsUpload )
				VRD3D_UploadTexture( s_Textures[i] );
		}

		if ( s_pD3D11Context )
			s_pD3D11Context->Flush();
	}

	s_bCopyPending = false;
}

void *VRD3D_GetSubmitTexture( VRD3DTexture_t texture )
{
	if ( texture < 0 || texture >= VRD3D_TEXTURE_COUNT )
		return NULL;

	return s_Textures[texture].m_pD3D11Texture;
}
