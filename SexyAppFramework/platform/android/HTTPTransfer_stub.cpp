// HTTPTransfer replacement for Android M1.
//
// The real class is a WinSock HTTP client used by the Windows crash reporter.
// Android uses the OS-level crash reporting / a later Java-side uploader, so
// only the constructor/destructor are needed (SEHCatcher_stub.cpp owns an
// HTTPTransfer instance).
#include "../../HTTPTransfer.h"

using namespace Sexy;

HTTPTransfer::HTTPTransfer()
{
    mTransferId = 0;
    mSocket = -1;
    mPort = 0;
    mContentLength = 0;
    mTransferPending = false;
    mThreadRunning = false;
    mExiting = false;
    mAborted = false;
    mResult = RESULT_NOT_STARTED;
    mDemoLastKnownResult = RESULT_NOT_STARTED;
}

HTTPTransfer::~HTTPTransfer()
{
}
