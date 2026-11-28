// ModVal + PopDRMComm stubs for Android M1.
//
// ModVal parses the game's own source files at runtime to hot-patch constants;
// that only makes sense for a developer Windows build.  ReparseModValues() is
// still referenced by SexyAppBase, so it returns false here (no values change).
//
// PopDRMComm is the old PopCap DRM IPC layer (window messages + shared memory).
// LawnApp still constructs it; on Android every entry point is a no-op and
// QueryData() reports the game as owned so no "buy" UI can appear.
#include "../../ModVal.h"
#include "../../Common.h"
#include "../../CritSect.h"

#include "Lawn/System/PopDRMComm.h"

namespace Sexy
{

int ModVal(int theAreaNum, const char* theFileName, int theInt)
{
    (void)theAreaNum;
    (void)theFileName;
    return theInt;
}

double ModVal(int theAreaNum, const char* theFileName, double theDouble)
{
    (void)theAreaNum;
    (void)theFileName;
    return theDouble;
}

float ModVal(int theAreaNum, const char* theFileName, float theFloat)
{
    (void)theAreaNum;
    (void)theFileName;
    return theFloat;
}

const char* ModVal(int theAreaNum, const char* theFileName, const char* theStr)
{
    (void)theAreaNum;
    (void)theFileName;
    return theStr;
}

void AddModValEnum(const std::string& theEnumName, int theVal)
{
    (void)theEnumName;
    (void)theVal;
}

bool ReparseModValues()
{
    return false;
}

} // namespace Sexy

PopDRMComm::PopDRMComm()
{
    mDrmGameWnd = nullptr;
    mHWnd = nullptr;
    mUNKNOWN__FileMapping = nullptr;
    mUNKNOWN__MapViewPtr = nullptr;
    mIsWindow = false;
    mEventHwnd = nullptr;
    mEventThreadHwnd = nullptr;
    mEventThreadID = 0;
    mCurrentThreadID = 0;
    memset(mWindowMessage, 0, sizeof(mWindowMessage));
    InitializeCriticalSection(&mCritSect);
}

PopDRMComm::~PopDRMComm()
{
    DeleteCriticalSection(&mCritSect);
}

void PopDRMComm::Start()
{
}

void PopDRMComm::EnableLocking()
{
}

void PopDRMComm::BuyGame()
{
}

bool PopDRMComm::DoIPC()
{
    return false;
}

bool PopDRMComm::QueryData()
{
    // No DRM on Android: present the game as fully owned.
    return true;
}
