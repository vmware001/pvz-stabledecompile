// DirectDraw / Direct3D / DirectSound type stubs.
//
// The Windows renderer sources are not compiled on Android (the game renders
// through SDL3), but a handful of headers still declare pointers/members of
// DirectX types.  Declaring them as opaque pointers (and minimal structs for
// the few by-value members) is enough for those headers to parse.
#pragma once

typedef struct IDirectDraw* LPDIRECTDRAW;
typedef struct IDirectDraw7* LPDIRECTDRAW7;
typedef struct IDirectDrawSurface* LPDIRECTDRAWSURFACE;
typedef struct IDirectDrawSurface7* LPDIRECTDRAWSURFACE7;
typedef struct IDirectDrawClipper* LPDIRECTDRAWCLIPPER;
typedef struct IDirectDrawPalette* LPDIRECTDRAWPALETTE;

typedef struct IDirect3D* LPDIRECT3D;
typedef struct IDirect3D7* LPDIRECT3D7;
typedef struct IDirect3DDevice7* LPDIRECT3DDEVICE7;
typedef struct IDirect3DVertexBuffer7* LPDIRECT3DVERTEXBUFFER7;
typedef struct IDirectDrawSurface7* LPDIRECTDRAWSURFACE7;
typedef struct IDirect3D8* LPDIRECT3D8;
typedef struct IDirect3DDevice8* LPDIRECT3DDEVICE8;
typedef struct IDirect3DDevice8* LPDIRECT3DDEVICE;
typedef struct IDirect3DTexture8* LPDIRECT3DTEXTURE8;
typedef struct IDirect3DSurface8* LPDIRECT3DSURFACE8;
typedef struct IDirect3DVertexBuffer8* LPDIRECT3DVERTEXBUFFER8;

typedef struct IDirectSound* LPDIRECTSOUND;
typedef struct IDirectSound8* LPDIRECTSOUND8;
typedef struct IDirectSoundBuffer* LPDIRECTSOUNDBUFFER;
typedef struct IDirectSoundBuffer8* LPDIRECTSOUNDBUFFER8;

typedef struct _DDSURFACEDESC
{
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwHeight;
    DWORD dwWidth;
    DWORD lPitch;
    DWORD dwBackBufferCount;
    DWORD dwMipMapCount;
    DWORD dwAlphaBitDepth;
    DWORD dwReserved;
    LPVOID lpSurface;
    DWORD dwRefreshRate;
} DDSURFACEDESC, *LPDDSURFACEDESC;

// DirectDraw 7 surface description (the fields the graphics headers touch).
typedef struct _DDSURFACEDESC2
{
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwHeight;
    DWORD dwWidth;
    union { LONG lPitch; DWORD dwLinearSize; };
    DWORD dwBackBufferCount;
    union { DWORD dwMipMapCount; DWORD dwRefreshRate; };
    DWORD dwAlphaBitDepth;
    DWORD dwReserved;
    LPVOID lpSurface;
    DWORD ddckCKDestBltLow;
    DWORD ddckCKDestBltHigh;
    DWORD ddckCKDestOverlayLow;
    DWORD ddckCKDestOverlayHigh;
    DWORD dwEmptyFaceColor;
} DDSURFACEDESC2, *LPDDSURFACEDESC2;

typedef struct _D3DVIEWPORT7
{
    DWORD dwX;
    DWORD dwY;
    DWORD dwWidth;
    DWORD dwHeight;
    float dvMinZ;
    float dvMaxZ;
} D3DVIEWPORT7, *LPD3DVIEWPORT7;

typedef struct _DDSCAPS
{
    DWORD dwCaps;
} DDSCAPS, *LPDDSCAPS;

typedef struct _DDBLTFX
{
    DWORD dwSize;
    DWORD dwDDFX;
    DWORD dwROP;
    DWORD dwDDROP;
    DWORD dwRotationAngle;
    DWORD dwZBufferOpCode;
    DWORD dwZBufferLow;
    DWORD dwZBufferHigh;
    DWORD dwZBufferBaseDest;
    DWORD dwDestAlpha;
    DWORD dwDestBlend;
} DDBLTFX, *LPDDBLTFX;

typedef struct _DDCOLORKEY
{
    DWORD dwColorSpaceLowValue;
    DWORD dwColorSpaceHighValue;
} DDCOLORKEY, *LPDDCOLORKEY;

typedef struct _DDPIXELFORMAT
{
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwFourCC;
    DWORD dwRGBBitCount;
    DWORD dwRBitMask;
    DWORD dwGBitMask;
    DWORD dwBBitMask;
    DWORD dwRGBAlphaBitMask;
} DDPIXELFORMAT, *LPDDPIXELFORMAT;

typedef struct tagPALETTEENTRY
{
    BYTE peRed;
    BYTE peGreen;
    BYTE peBlue;
    BYTE peFlags;
} PALETTEENTRY, *LPPALETTEENTRY;

typedef struct _D3DPRESENT_PARAMETERS_
{
    UINT BackBufferWidth;
    UINT BackBufferHeight;
    DWORD BackBufferFormat;
    UINT BackBufferCount;
    DWORD MultiSampleType;
    DWORD SwapEffect;
    HWND hDeviceWindow;
    BOOL Windowed;
    BOOL EnableAutoDepthStencil;
    DWORD AutoDepthStencilFormat;
    DWORD Flags;
    UINT FullScreen_RefreshRateInHz;
    UINT FullScreen_PresentationInterval;
} D3DPRESENT_PARAMETERS;

typedef struct _D3DADAPTER_IDENTIFIER8
{
    char Driver[MAX_PATH];
    char Description[MAX_PATH];
    char DeviceName[MAX_PATH];
} D3DADAPTER_IDENTIFIER8;

typedef struct _D3DADAPTER_IDENTIFIER9
{
    char Driver[MAX_PATH];
    char Description[MAX_PATH];
    char DeviceName[MAX_PATH];
} D3DADAPTER_IDENTIFIER9;

typedef struct _D3DDISPLAYMODE
{
    UINT Width;
    UINT Height;
    UINT RefreshRate;
    DWORD Format;
} D3DDISPLAYMODE;

typedef struct _D3DCAPS8
{
    DWORD DeviceType;
    DWORD Caps;
    DWORD Caps2;
} D3DCAPS8;

typedef DWORD D3DFORMAT;
typedef DWORD D3DDEVTYPE;
typedef DWORD D3DRESOURCETYPE;

#ifndef _WAVEFORMATEX_
#define _WAVEFORMATEX_
typedef struct tagWAVEFORMATEX
{
    WORD wFormatTag;
    WORD nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    WORD nBlockAlign;
    WORD wBitsPerSample;
    WORD cbSize;
} WAVEFORMATEX, *LPWAVEFORMATEX;
typedef const WAVEFORMATEX* LPCWAVEFORMATEX;
#endif

typedef struct _DSBUFFERDESC
{
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwBufferBytes;
    DWORD dwReserved;
    LPWAVEFORMATEX lpwfxFormat;
    GUID guid3DAlgorithm;
} DSBUFFERDESC, *LPDSBUFFERDESC;

typedef struct _DDSCAPS2
{
    DWORD dwCaps;
    DWORD dwCaps2;
    DWORD dwCaps3;
    DWORD dwCaps4;
    DWORD dwVolumeDepth;
} DDSCAPS2;

#ifdef __cplusplus
// The framework touches two IDirectDraw methods in dead-at-runtime code paths
// (window mode switches); give the stub type just those methods.
struct IDirectDraw
{
    HRESULT RestoreDisplayMode() { return 0; }
    HRESULT FlipToGDISurface() { return 0; }
    HRESULT SetDisplayMode(DWORD, DWORD, DWORD) { return 0; }
    HRESULT SetCooperativeLevel(HWND, DWORD) { return 0; }
    HRESULT GetCaps(void*, void*) { return 0; }
    HRESULT CreatePalette(DWORD, void*, void**, void*) { return 0; }
    HRESULT CreateSurface(void*, void**, void*) { return 0; }
    HRESULT GetDisplayMode(void*) { return 0; }
};
#endif
