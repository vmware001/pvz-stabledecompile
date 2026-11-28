// Portable DDImage for the Android M1 build.
//
// The game renders through SDL3 (SDL3Image), so DDImage is never used as the
// drawing target on Android.  It exists because the framework still constructs
// DDImage objects (SexyAppBase::GetImage, demo overlays, DDInterface screen
// image) and dynamic_cast's to it; all drawing entry points forward to the
// MemoryImage software implementation so nothing silently breaks if a dead code
// path does use one.
#include "../../DDImage.h"

#include "../../DDInterface.h"
#include "../../MemoryImage.h"

using namespace Sexy;

DDImage::DDImage()
{
    mDDInterface = nullptr;
    mSurface = nullptr;
    mSurfaceSet = false;
    mNoLock = false;
    mVideoMemory = false;
    mFirstPixelTrans = false;
    mWantDDSurface = false;
    mDrawToBits = false;
    mLockCount = 0;
    memset(&mLockedSurfaceDesc, 0, sizeof(mLockedSurfaceDesc));
}

DDImage::DDImage(DDInterface* theDDInterface)
{
    mDDInterface = theDDInterface;
    mSurface = nullptr;
    mSurfaceSet = false;
    mNoLock = false;
    mVideoMemory = false;
    mFirstPixelTrans = false;
    mWantDDSurface = false;
    mDrawToBits = false;
    mLockCount = 0;
    memset(&mLockedSurfaceDesc, 0, sizeof(mLockedSurfaceDesc));
    if (mDDInterface != nullptr)
    {
        mDDInterface->AddDDImage(this);
    }
}

DDImage::~DDImage()
{
    if (mDDInterface != nullptr)
    {
        mDDInterface->RemoveDDImage(this);
    }
}

void DDImage::Init()
{
    mDDInterface = nullptr;
    mSurface = nullptr;
    mSurfaceSet = false;
    mNoLock = false;
    mVideoMemory = false;
    mFirstPixelTrans = false;
    mWantDDSurface = false;
    mDrawToBits = false;
    mLockCount = 0;
    memset(&mLockedSurfaceDesc, 0, sizeof(mLockedSurfaceDesc));
}

void DDImage::DeleteAllNonSurfaceData()
{
    MemoryImage::DeleteNativeData();
}

bool DDImage::GenerateDDSurface()
{
    return false;
}

void DDImage::DeleteDDSurface()
{
    mSurface = nullptr;
    mSurfaceSet = false;
}

void DDImage::ReInit()
{
    MemoryImage::ReInit();
}

void DDImage::SetVideoMemory(bool wantVideoMemory)
{
    mVideoMemory = wantVideoMemory;
}

void DDImage::RehupFirstPixelTrans()
{
    mFirstPixelTrans = false;
}

LPDIRECTDRAWSURFACE DDImage::GetSurface()
{
    return mSurface;
}

void DDImage::BitsChanged()
{
    MemoryImage::BitsChanged();
}

void DDImage::CommitBits()
{
    MemoryImage::CommitBits();
}

void DDImage::NormalFillRect(const Rect& theRect, const Color& theColor)
{
    (void)theRect;
    (void)theColor;
}

void DDImage::AdditiveFillRect(const Rect& theRect, const Color& theColor)
{
    (void)theRect;
    (void)theColor;
}

void DDImage::NormalBlt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor)
{
    MemoryImage::NormalBlt(theImage, theX, theY, theSrcRect, theColor);
}

void DDImage::AdditiveBlt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor)
{
    MemoryImage::AdditiveBlt(theImage, theX, theY, theSrcRect, theColor);
}

void DDImage::NormalDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
    MemoryImage::NormalDrawLine(theStartX, theStartY, theEndX, theEndY, theColor, 0);
}

void DDImage::AdditiveDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
    MemoryImage::AdditiveDrawLine(theStartX, theStartY, theEndX, theEndY, theColor, 0);
}

void DDImage::NormalDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
    MemoryImage::NormalDrawLineAA(theStartX, theStartY, theEndX, theEndY, theColor, 0);
}

void DDImage::AdditiveDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Color& theColor)
{
    MemoryImage::AdditiveDrawLineAA(theStartX, theStartY, theEndX, theEndY, theColor, 0);
}

void DDImage::NormalBltMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor)
{
    (void)theImage;
    (void)theX;
    (void)theY;
    (void)theSrcRect;
    (void)theColor;
}

void DDImage::AdditiveBltMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor)
{
    (void)theImage;
    (void)theX;
    (void)theY;
    (void)theSrcRect;
    (void)theColor;
}

void DDImage::FillScanLinesWithCoverage(Span* theSpans, int theSpanCount, const Color& theColor,
    int theDrawMode, const BYTE* theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight)
{
    MemoryImage::FillScanLinesWithCoverage(theSpans, theSpanCount, theColor, theDrawMode, theCoverage,
        theCoverX, theCoverY, theCoverWidth, theCoverHeight);
}

bool DDImage::LockSurface()
{
    mLockCount++;
    return true;
}

bool DDImage::UnlockSurface()
{
    if (mLockCount > 0)
    {
        mLockCount--;
    }
    return true;
}

void DDImage::SetSurface(LPDIRECTDRAWSURFACE theSurface)
{
    mSurface = theSurface;
    mSurfaceSet = theSurface != nullptr;
}

void DDImage::Create(int theWidth, int theHeight)
{
    MemoryImage::Create(theWidth, theHeight);
}

ulong* DDImage::GetBits()
{
    return MemoryImage::GetBits();
}

bool DDImage::PolyFill3D(const Point theVertices[], int theNumVertices, const Rect* theClipRect,
    const Color& theColor, int theDrawMode, int tx, int ty, bool comvex)
{
    (void)theVertices;
    (void)theNumVertices;
    (void)theClipRect;
    (void)theColor;
    (void)theDrawMode;
    (void)tx;
    (void)ty;
    (void)comvex;
    return false;
}

void DDImage::FillRect(const Rect& theRect, const Color& theColor, int theDrawMode)
{
    MemoryImage::FillRect(theRect, theColor, theDrawMode);
}

void DDImage::DrawLine(double theStartX, double theStartY, double theEndX, double theEndY,
    const Color& theColor, int theDrawMode)
{
    MemoryImage::DrawLine(theStartX, theStartY, theEndX, theEndY, theColor, theDrawMode, 0);
}

void DDImage::DrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY,
    const Color& theColor, int theDrawMode)
{
    MemoryImage::DrawLineAA(theStartX, theStartY, theEndX, theEndY, theColor, theDrawMode, 0);
}

void DDImage::Blt(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor, int theDrawMode)
{
    MemoryImage::Blt(theImage, theX, theY, theSrcRect, theColor, theDrawMode);
}

void DDImage::BltF(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect& theClipRect,
    const Color& theColor, int theDrawMode)
{
    MemoryImage::BltF(theImage, theX, theY, theSrcRect, theClipRect, theColor, theDrawMode);
}

void DDImage::BltRotated(Image* theImage, float theX, float theY, const Rect& theSrcRect, const Rect& theClipRect,
    const Color& theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY)
{
    MemoryImage::BltRotated(theImage, theX, theY, theSrcRect, theClipRect, theColor, theDrawMode,
        theRot, theRotCenterX, theRotCenterY);
}

void DDImage::StretchBlt(Image* theImage, const Rect& theDestRect, const Rect& theSrcRect, const Rect& theClipRect,
    const Color& theColor, int theDrawMode, bool fastStretch)
{
    MemoryImage::StretchBlt(theImage, theDestRect, theSrcRect, theClipRect, theColor, theDrawMode, fastStretch);
}

void DDImage::BltMatrix(Image* theImage, float x, float y, const SexyMatrix3& theMatrix, const Rect& theClipRect,
    const Color& theColor, int theDrawMode, const Rect& theSrcRect, bool blend)
{
    MemoryImage::BltMatrix(theImage, x, y, theMatrix, theClipRect, theColor, theDrawMode, theSrcRect, blend);
}

void DDImage::BltTrianglesTex(Image* theTexture, const TriVertex theVertices[][3], int theNumTriangles,
    const Rect& theClipRect, const Color& theColor, int theDrawMode, float tx, float ty, bool blend)
{
    MemoryImage::BltTrianglesTex(theTexture, theVertices, theNumTriangles, theClipRect, theColor,
        theDrawMode, tx, ty, blend);
}

void DDImage::BltMirror(Image* theImage, int theX, int theY, const Rect& theSrcRect, const Color& theColor,
    int theDrawMode)
{
    (void)theImage;
    (void)theX;
    (void)theY;
    (void)theSrcRect;
    (void)theColor;
    (void)theDrawMode;
}

void DDImage::StretchBltMirror(Image* theImage, const Rect& theDestRectOrig, const Rect& theSrcRect,
    const Rect& theClipRect, const Color& theColor, int theDrawMode, bool fastStretch)
{
    (void)theImage;
    (void)theDestRectOrig;
    (void)theSrcRect;
    (void)theClipRect;
    (void)theColor;
    (void)theDrawMode;
    (void)fastStretch;
}

bool DDImage::Palletize()
{
    return MemoryImage::Palletize();
}

void DDImage::PurgeBits()
{
    MemoryImage::PurgeBits();
}

void DDImage::DeleteNativeData()
{
    MemoryImage::DeleteNativeData();
}

void DDImage::DeleteExtraBuffers()
{
    MemoryImage::DeleteExtraBuffers();
}

bool DDImage::Check3D(DDImage* theImage)
{
    return theImage != nullptr && theImage->mDDInterface != nullptr && theImage->mDDInterface->mIs3D;
}

bool DDImage::Check3D(Image* theImage)
{
    return dynamic_cast<DDImage*>(theImage) != nullptr && Check3D((DDImage*)theImage);
}
