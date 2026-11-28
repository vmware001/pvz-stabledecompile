// Portable replacement for SexyAppFramework/SysFont.cpp (Win32 GDI).
//
// The real implementation rasterizes system fonts through GDI (CreateFontA /
// SelectObject / TextOut / CreateDIBSection), which does not exist on Android.
// M1 only needs the game to boot into its own menus, which use ImageFonts from
// the pak; the few widgets that ask for a system font (dialogs, debug overlays)
// get a silent font here.  M3.5 replaces this with an SDL3_ttf rasterizer.
//
// This file is compiled instead of SysFont.cpp (see tools/android/gen_android_sources.py).
#include "../../SysFont.h"

#include "../../SexyAppBase.h"
#include "../../ImageFont.h"

using namespace Sexy;

// Text is not drawn until the SDL3_ttf implementation lands; keep the layout
// metrics in a plausible range so dialogs do not collapse to zero size.
static int PortableFontHeight(int thePointSize)
{
    int aHeight = (thePointSize * 4 + 2) / 3; // 96dpi approximation of point size
    return (aHeight > 0) ? aHeight : 1;
}

void SysFont::Init(SexyAppBase* theApp, const std::string& theFace, int thePointSize, int theScript,
    bool bold, bool italics, bool underline, bool useDevCaps)
{
    (void)theFace;
    (void)theScript;
    (void)bold;
    (void)italics;
    (void)underline;
    (void)useDevCaps;
    mApp = theApp;
    mHFont = nullptr;
    mHeight = PortableFontHeight(thePointSize);
    mAscent = (mHeight * 3) / 4;
    mAscentPadding = 0;
    mLineSpacingOffset = 0;
    mDrawShadow = false;
    mSimulateBold = false;
}

SysFont::SysFont(const std::string& theFace, int thePointSize, bool bold, bool italics, bool underline)
{
    Init(nullptr, theFace, thePointSize, 0, bold, italics, underline, true);
}

SysFont::SysFont(SexyAppBase* theApp, const std::string& theFace, int thePointSize, int theScript,
    bool bold, bool italics, bool underline)
{
    Init(theApp, theFace, thePointSize, theScript, bold, italics, underline, true);
}

SysFont::SysFont(const SysFont& theSysFont)
{
    mApp = theSysFont.mApp;
    mHFont = nullptr;
    mHeight = theSysFont.mHeight;
    mAscent = theSysFont.mAscent;
    mAscentPadding = theSysFont.mAscentPadding;
    mLineSpacingOffset = theSysFont.mLineSpacingOffset;
    mDrawShadow = theSysFont.mDrawShadow;
    mSimulateBold = theSysFont.mSimulateBold;
}

SysFont::~SysFont()
{
}

ImageFont* SysFont::CreateImageFont()
{
    // Only used by the real GDI/native-drawing path, which this file replaces.
    return nullptr;
}

int SysFont::StringWidth(const SexyString& theString)
{
    // Rough estimate; the text itself is not rasterized yet.
    int aCharWidth = (mHeight / 2 > 0) ? mHeight / 2 : 1;
    return (int)(theString.length() * aCharWidth);
}

void SysFont::DrawString(Graphics*, int, int, const SexyString&, const Color&, const Rect&)
{
}

Font* SysFont::Duplicate()
{
    return new SysFont(*this);
}
