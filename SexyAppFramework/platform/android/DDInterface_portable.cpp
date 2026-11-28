// Portable DDInterface / D3DInterface stubs for the Android M1 build.
//
// The game draws through SDL3 (LawnApp::MakeWindow creates the SDL window,
// renderer and SDL3Image), so this class only has to:
//   * exist for the many mDDInterface->mWideScreen* reads (widescreen offsets),
//   * hand out a MemoryImage-backed "screen image" for the dead code paths that
//     still ask for one,
//   * never fail, so SexyAppBase's startup proceeds into the SDL render path.
#include "../../DDInterface.h"

#include "../../DDImage.h"
#include "../../D3DInterface.h"
#include "../../D3DTester.h"
#include "../../MemoryImage.h"
#include "../../SexyAppBase.h"

using namespace Sexy;

// Defined in D3DInterface.cpp on Windows (read by SexyAppBase::Redraw).
namespace Sexy
{
bool gD3DInterfacePreDrawError = false;
}

DDInterface::DDInterface(SexyAppBase* theApp)
{
    mApp = theApp;
    mD3DInterface = nullptr;
    mD3DTester = nullptr;
    mIs3D = false;
    mInRedraw = false;
    mDD = nullptr;
    mDD7 = nullptr;
    mPrimarySurface = nullptr;
    mSecondarySurface = nullptr;
    mDrawSurface = nullptr;
    mWidth = 800;
    mHeight = 600;
    mDesktopWidth = 800;
    mDesktopHeight = 600;
    mIsWidescreen = false;
    mDisplayWidth = 800;
    mDisplayHeight = 600;
    mFullscreenBits = 32;
    mRefreshRate = 60;
    mMillisecondsPerFrame = 16;
    mScanLineFailCount = 0;
    mRedAddTable = nullptr;
    mGreenAddTable = nullptr;
    mBlueAddTable = nullptr;
    memset(mRedConvTable, 0, sizeof(mRedConvTable));
    memset(mGreenConvTable, 0, sizeof(mGreenConvTable));
    memset(mBlueConvTable, 0, sizeof(mBlueConvTable));
    mInitialized = false;
    mHWnd = nullptr;
    mIsWindowed = true;
    mScreenImage = nullptr;
    mVideoOnlyDraw = false;
    mInitCount = 0;
    mCursorWidth = 0;
    mCursorHeight = 0;
    mNextCursorX = 0;
    mNextCursorY = 0;
    mCursorX = 0;
    mCursorY = 0;
    mCursorImage = nullptr;
    mCursorImage = nullptr;
    mHasOldCursorArea = false;
    mOldCursorArea = nullptr;
    mNewCursorArea = nullptr;
    mOldCursorAreaImage = nullptr;
    mNewCursorAreaImage = nullptr;
    mWideScreenExtraWidth = 0;
    mWideScreenOffsetX = 0;
    mWideScreenExtraHeight = 0;
    mWideScreenOffsetY = 0;

    // 32bpp masks so the software tinting helpers never divide by zero.
    mRGBBits = 32;
    mRedMask = 0x00FF0000;
    mGreenMask = 0x0000FF00;
    mBlueMask = 0x000000FF;
    mRedBits = 8;
    mGreenBits = 8;
    mBlueBits = 8;
    mRedShift = 16;
    mGreenShift = 8;
    mBlueShift = 0;
}

DDInterface::~DDInterface()
{
    delete mScreenImage;
    mScreenImage = nullptr;
    delete mD3DInterface;
    mD3DInterface = nullptr;
    delete mD3DTester;
    mD3DTester = nullptr;
}

std::string DDInterface::ResultToString(int theResult)
{
    switch (theResult)
    {
    case RESULT_OK: return "OK";
    case RESULT_FAIL: return "FAIL";
    default: return "Unknown DirectDraw error";
    }
}

bool DDInterface::GotDXError(HRESULT theResult, const char* theContext)
{
    (void)theResult;
    (void)theContext;
    return false;
}

DDImage* DDInterface::GetScreenImage()
{
    return mScreenImage;
}

HRESULT DDInterface::CreateSurface(DDSURFACEDESC2* theDesc, LPDIRECTDRAWSURFACE* theSurface, void*)
{
    (void)theDesc;
    if (theSurface != nullptr)
    {
        *theSurface = nullptr;
    }
    return E_FAIL;
}

void DDInterface::ClearSurface(LPDIRECTDRAWSURFACE theSurface)
{
    (void)theSurface;
}

bool DDInterface::Do3DTest(HWND theHWND)
{
    (void)theHWND;
    return false;
}

int DDInterface::Init(HWND theWindow, bool IsWindowed)
{
    mHWnd = theWindow;
    mIsWindowed = IsWindowed;
    mInitialized = true;
    mInitCount++;

    // Match the game's logical resolution as configured by LawnApp::MakeWindow.
    int aWidth = (mApp != nullptr && mApp->mWidth > 0) ? mApp->mWidth : 800;
    int aHeight = (mApp != nullptr && mApp->mHeight > 0) ? mApp->mHeight : 600;
    mWidth = aWidth;
    mHeight = aHeight;
    mDisplayWidth = aWidth;
    mDisplayHeight = aHeight;
    mDesktopWidth = aWidth;
    mDesktopHeight = aHeight;

    if (mScreenImage == nullptr)
    {
        // Software fallback surface; the real drawing target is the SDL3Image
        // created by LawnApp::MakeWindow.
        mScreenImage = new DDImage(this);
    }
    if (mScreenImage->mWidth != aWidth || mScreenImage->mHeight != aHeight)
    {
        mScreenImage->Create(aWidth, aHeight);
    }
    return RESULT_OK;
}

bool DDInterface::Redraw(Rect* theClipRect)
{
    (void)theClipRect;
    // SDL3 presents the frame: LawnApp/WidgetManager calls SDL_RenderPresent.
    return true;
}

void DDInterface::SetVideoOnlyDraw(bool videoOnlyDraw)
{
    mVideoOnlyDraw = videoOnlyDraw;
}

void DDInterface::RemapMouse(int& theX, int& theY)
{
    (void)theX;
    (void)theY;
}

ulong DDInterface::GetColorRef(ulong theRGB)
{
    return theRGB;
}

void DDInterface::AddDDImage(DDImage* theDDImage)
{
    if (theDDImage != nullptr)
    {
        mDDImageSet.insert(theDDImage);
    }
}

void DDInterface::RemoveDDImage(DDImage* theDDImage)
{
    if (theDDImage != nullptr)
    {
        mDDImageSet.erase(theDDImage);
    }
}

void DDInterface::Remove3DData(MemoryImage* theImage)
{
    (void)theImage;
}

void DDInterface::Cleanup()
{
    for (DDImage* anImage : mDDImageSet)
    {
        if (anImage != nullptr)
        {
            anImage->mDDInterface = nullptr;
        }
    }
    mDDImageSet.clear();
    mInitialized = false;
}

bool DDInterface::CopyBitmap(LPDIRECTDRAWSURFACE theSurface, HBITMAP TheBitmap, int theX, int theY,
    int theWidth, int theHeight)
{
    (void)theSurface;
    (void)TheBitmap;
    (void)theX;
    (void)theY;
    (void)theWidth;
    (void)theHeight;
    return false;
}

void DDInterface::RestoreOldCursorAreaFrom(LPDIRECTDRAWSURFACE theSurface, bool adjust)
{
    (void)theSurface;
    (void)adjust;
}

void DDInterface::DrawCursorTo(LPDIRECTDRAWSURFACE theSurface, bool adjust)
{
    (void)theSurface;
    (void)adjust;
}

void DDInterface::MoveCursorTo(LPDIRECTDRAWSURFACE theSurface, bool adjust, int theNewCursorX, int theNewCursorY)
{
    (void)theSurface;
    (void)adjust;
    mCursorX = theNewCursorX;
    mCursorY = theNewCursorY;
}

bool DDInterface::SetCursorImage(Image* theImage)
{
    mCursorImage = theImage;
    return theImage != nullptr;
}

void DDInterface::SetCursorPos(int theCursorX, int theCursorY)
{
    mCursorX = theCursorX;
    mCursorY = theCursorY;
}

// ---------------------------------------------------------------------------
// D3DInterface: only the two methods the SDL3 rendering path can reach.
// ---------------------------------------------------------------------------
bool D3DInterface::RecoverBits(MemoryImage* theImage)
{
    (void)theImage;
    return false;
}

void D3DInterface::DrawTrianglesTex(const TriVertex theVertices[][3], int theNumTriangles,
    const Color& theColor, int theDrawMode, Image* theTexture, float tx, float ty, bool blend)
{
    (void)theVertices;
    (void)theNumTriangles;
    (void)theColor;
    (void)theDrawMode;
    (void)theTexture;
    (void)tx;
    (void)ty;
    (void)blend;
}
