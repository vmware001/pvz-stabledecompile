// SEHCatcher replacement for Android M1.
//
// The real SEHCatcher is Win32/DBGHELP based (structured exception handling,
// stack walking, GUI crash dialog).  Android has no SEH and the framework still
// constructs the global `gSEHCatcher` and assigns to a few of its statics, so
// this file provides those symbols; crashes are logged by the OS / Tombstone
// instead.  A Java-side crash reporter is an M2+ item.
#include "../../SEHCatcher.h"

#include "../../HTTPTransfer.h"
#include "../../SexyAppBase.h"

namespace Sexy
{

SexyAppBase* SEHCatcher::mApp = nullptr;
HFONT SEHCatcher::mDialogFont = nullptr;
HFONT SEHCatcher::mBoldFont = nullptr;
HWND SEHCatcher::mYesButtonWindow = nullptr;
HWND SEHCatcher::mNoButtonWindow = nullptr;
HWND SEHCatcher::mDebugButtonWindow = nullptr;
HWND SEHCatcher::mEditWindow = nullptr;
bool SEHCatcher::mHasDemoFile = false;
bool SEHCatcher::mDebugError = false;
std::string SEHCatcher::mErrorTitle;
std::string SEHCatcher::mErrorText;
std::string SEHCatcher::mUserText;
std::string SEHCatcher::mUploadFileName;
std::wstring SEHCatcher::mCrashMessage;
std::string SEHCatcher::mSubmitHost;
std::wstring SEHCatcher::mSubmitErrorMessage;
std::wstring SEHCatcher::mSubmitMessage;
HMODULE SEHCatcher::mImageHelpLib = nullptr;
SYMINITIALIZEPROC SEHCatcher::mSymInitialize = nullptr;
SYMSETOPTIONSPROC SEHCatcher::mSymSetOptions = nullptr;
UNDECORATESYMBOLNAMEPROC SEHCatcher::mUnDecorateSymbolName = nullptr;
SYMCLEANUPPROC SEHCatcher::mSymCleanup = nullptr;
STACKWALKPROC SEHCatcher::mStackWalk = nullptr;
SYMFUNCTIONTABLEACCESSPROC SEHCatcher::mSymFunctionTableAccess = nullptr;
SYMGETMODULEBASEPROC SEHCatcher::mSymGetModuleBase = nullptr;
SYMGETSYMFROMADDRPROC SEHCatcher::mSymGetSymFromAddr = nullptr;
HTTPTransfer SEHCatcher::mSubmitReportTransfer;
bool SEHCatcher::mExiting = false;
bool SEHCatcher::mShowUI = false;
bool SEHCatcher::mAllowSubmit = false;
LPTOP_LEVEL_EXCEPTION_FILTER SEHCatcher::mPreviousFilter = nullptr;

// gSEHCatcher is defined by SexyAppBase.cpp on every platform.

SEHCatcher::SEHCatcher()
{
}

SEHCatcher::~SEHCatcher()
{
}

long __stdcall SEHCatcher::UnhandledExceptionFilter(LPEXCEPTION_POINTERS lpExceptPtr)
{
    (void)lpExceptPtr;
    return EXCEPTION_EXECUTE_HANDLER;
}

void SEHCatcher::DoHandleDebugEvent(LPEXCEPTION_POINTERS lpEP)
{
    (void)lpEP;
}

void SEHCatcher::WriteToFile(const std::string& theErrorText)
{
    (void)theErrorText;
}

bool SEHCatcher::LoadImageHelp()
{
    return false;
}

void SEHCatcher::UnloadImageHelp()
{
}

std::string SEHCatcher::GetSysInfo()
{
    return "Android";
}

void SEHCatcher::ShowErrorDialog(const std::string& theErrorTitle, const std::string& theErrorText)
{
    (void)theErrorTitle;
    (void)theErrorText;
}

} // namespace Sexy
