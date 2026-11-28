// POSIX/SDL3 implementation of the Win32 subset declared in win_compat/android_win32.h.
//
// Everything here is deliberately small and "good enough to boot": file handles
// are FILE*, find handles are DIR*, events are pthread primitives, window/GDI
// calls are harmless no-ops (the real window lives in SDL3).
#include "android_win32.h"

#include <SDL3/SDL.h>
#include <android/log.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace
{

char gAppDir[PATH_MAX] = "/data/data/io.github.vmware001.pvzgodyt/files";

struct AndroidFile
{
    FILE* mFile = nullptr;
};

struct AndroidFind
{
    DIR* mDir = nullptr;
    std::string mPatternDir;
    std::string mPattern;
    bool mFirst = true;
};

struct AndroidEvent
{
    pthread_mutex_t mMutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t mCond = PTHREAD_COND_INITIALIZER;
    bool mSignalled = false;
    bool mManualReset = false;
};

void SplitPattern(const std::string& thePattern, std::string& theDir, std::string& theName)
{
    size_t aSlash = thePattern.find_last_of('/');
    if (aSlash == std::string::npos)
    {
        theDir = ".";
        theName = thePattern;
    }
    else
    {
        theDir = thePattern.substr(0, aSlash);
        if (theDir.empty())
        {
            theDir = "/";
        }
        theName = thePattern.substr(aSlash + 1);
    }
    if (theDir.empty())
    {
        theDir = ".";
    }
}

bool WildcardMatch(const char* thePattern, const char* theName)
{
    if (*thePattern == '\0')
    {
        return *theName == '\0';
    }
    if (*thePattern == '*')
    {
        while (*theName)
        {
            if (WildcardMatch(thePattern + 1, theName))
            {
                return true;
            }
            theName++;
        }
        return WildcardMatch(thePattern + 1, theName);
    }
    if (*thePattern == '?')
    {
        return *theName ? WildcardMatch(thePattern + 1, theName + 1) : false;
    }
    if (*thePattern != *theName)
    {
        return false;
    }
    return WildcardMatch(thePattern + 1, theName + 1);
}

DWORD FillFindData(AndroidFind* theFind, LPWIN32_FIND_DATAA theData)
{
    for (;;)
    {
        struct dirent* anEntry = readdir(theFind->mDir);
        if (anEntry == nullptr)
        {
            return ERROR_NO_MORE_FILES;
        }
        std::string aName = anEntry->d_name;
        if (aName == "." || aName == "..")
        {
            continue;
        }
        if (!WildcardMatch(theFind->mPattern.c_str(), aName.c_str()))
        {
            continue;
        }
        if (theFind->mPattern == "*" || theFind->mPattern == "*.*")
        {
            // match everything
        }

        memset(theData, 0, sizeof(*theData));
        std::string aFull = theFind->mPatternDir + "/" + aName;
        struct stat aStat;
        if (stat(aFull.c_str(), &aStat) == 0)
        {
            theData->dwFileAttributes = S_ISDIR(aStat.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
            theData->nFileSizeLow = (DWORD)(aStat.st_size & 0xFFFFFFFFu);
            theData->nFileSizeHigh = (DWORD)(aStat.st_size >> 32);
            theData->ftLastWriteTime.dwLowDateTime = (DWORD)(aStat.st_mtime & 0xFFFFFFFFu);
        }
        else
        {
            theData->dwFileAttributes = FILE_ATTRIBUTE_NORMAL;
        }
        strncpy(theData->cFileName, aName.c_str(), MAX_PATH - 1);
        theData->cFileName[MAX_PATH - 1] = 0;
        return ERROR_SUCCESS;
    }
}

} // namespace

extern "C" {

void AndroidSetAppDir(const char* theDir)
{
    if (theDir != nullptr)
    {
        strncpy(gAppDir, theDir, sizeof(gAppDir) - 1);
        gAppDir[sizeof(gAppDir) - 1] = 0;
    }
}

const char* AndroidGetAppDir(void)
{
    return gAppDir;
}

// ------------------------------------------------------------------ time
DWORD GetTickCount(void)
{
    return (DWORD)SDL_GetTicks();
}

DWORD GetTickCount64(void)
{
    return (DWORD)SDL_GetTicks();
}

DWORD timeGetTime(void)
{
    return (DWORD)SDL_GetTicks();
}

MMRESULT timeBeginPeriod(UINT)
{
    return 0;
}

MMRESULT timeEndPeriod(UINT)
{
    return 0;
}

void Sleep(DWORD theMilliseconds)
{
    SDL_Delay(theMilliseconds);
}

BOOL QueryPerformanceCounter(LONGLONG* theCount)
{
    if (theCount != nullptr)
    {
        *theCount = (LONGLONG)SDL_GetPerformanceCounter();
    }
    return TRUE;
}

BOOL QueryPerformanceFrequency(LONGLONG* theFrequency)
{
    if (theFrequency != nullptr)
    {
        *theFrequency = (LONGLONG)SDL_GetPerformanceFrequency();
    }
    return TRUE;
}

// ------------------------------------------------------------------ misc
static thread_local DWORD gLastError = 0;

DWORD GetLastError(void)
{
    return gLastError;
}

void SetLastError(DWORD theError)
{
    gLastError = theError;
}

DWORD GetCurrentThreadId(void)
{
    return (DWORD)(uintptr_t)pthread_self();
}

DWORD GetCurrentProcessId(void)
{
    return (DWORD)getpid();
}

int MessageBoxA(HWND, LPCSTR theText, LPCSTR theCaption, UINT theType)
{
    __android_log_print(ANDROID_LOG_INFO, "PvzAndroid", "MessageBox[%s]: %s",
        theCaption != nullptr ? theCaption : "", theText != nullptr ? theText : "");
    return (theType & 0x0F) == MB_YESNO ? IDYES : IDOK;
}

int MessageBoxW(HWND theWnd, LPCWSTR theText, LPCWSTR theCaption, UINT theType)
{
    char aText[2048] = {0};
    char aCaption[256] = {0};
    if (theText != nullptr)
    {
        wcstombs(aText, theText, sizeof(aText) - 1);
    }
    if (theCaption != nullptr)
    {
        wcstombs(aCaption, theCaption, sizeof(aCaption) - 1);
    }
    return MessageBoxA(theWnd, aText, aCaption, theType);
}

int MessageBox(HWND theWnd, LPCSTR theText, LPCSTR theCaption, UINT theType)
{
    return MessageBoxA(theWnd, theText, theCaption, theType);
}

void OutputDebugStringA(LPCSTR theString)
{
    if (theString != nullptr)
    {
        __android_log_print(ANDROID_LOG_DEBUG, "PvzAndroid", "%s", theString);
    }
}

void OutputDebugStringW(LPCWSTR theString)
{
    char aBuffer[2048] = {0};
    if (theString != nullptr)
    {
        wcstombs(aBuffer, theString, sizeof(aBuffer) - 1);
        OutputDebugStringA(aBuffer);
    }
}

BOOL IsDebuggerPresent(void)
{
    return FALSE;
}

void DebugBreak(void)
{
}

// ------------------------------------------------------------------ modules / paths
DWORD GetModuleFileNameA(HMODULE, LPSTR theFilename, DWORD theSize)
{
    if (theFilename == nullptr || theSize == 0)
    {
        return 0;
    }
    snprintf(theFilename, theSize, "%s/libmain.so", gAppDir);
    return (DWORD)strlen(theFilename);
}

DWORD GetModuleFileNameW(HMODULE, LPWSTR theFilename, DWORD theSize)
{
    char aBuffer[MAX_PATH] = {0};
    GetModuleFileNameA(nullptr, aBuffer, sizeof(aBuffer));
    if (theFilename != nullptr && theSize > 0)
    {
        mbstowcs(theFilename, aBuffer, theSize - 1);
        theFilename[theSize - 1] = 0;
    }
    return (DWORD)strlen(aBuffer);
}

HMODULE GetModuleHandleA(LPCSTR)
{
    return (HMODULE)1;
}

HMODULE LoadLibraryA(LPCSTR theName)
{
    __android_log_print(ANDROID_LOG_WARN, "PvzAndroid", "LoadLibraryA(%s) unsupported on Android",
        theName != nullptr ? theName : "");
    return nullptr;
}

FARPROC GetProcAddress(HMODULE, LPCSTR)
{
    return nullptr;
}

BOOL FreeLibrary(HMODULE)
{
    return TRUE;
}

HRESULT SHGetFolderPathA(HWND, int theCsidl, HANDLE, DWORD, LPSTR thePath)
{
    const char* aPath = gAppDir;
    if (thePath == nullptr)
    {
        return E_FAIL;
    }
    if (theCsidl == CSIDL_APPDATA || theCsidl == CSIDL_LOCAL_APPDATA || theCsidl == CSIDL_COMMON_APPDATA)
    {
        char* aPref = SDL_GetPrefPath("vmware001", "pvzgodyt");
        if (aPref != nullptr)
        {
            strncpy(thePath, aPref, MAX_PATH - 1);
            thePath[MAX_PATH - 1] = 0;
            size_t aLen = strlen(thePath);
            if (aLen > 1 && thePath[aLen - 1] == '/')
            {
                thePath[aLen - 1] = 0;
            }
            SDL_free(aPref);
            return S_OK;
        }
    }
    strncpy(thePath, aPath, MAX_PATH - 1);
    thePath[MAX_PATH - 1] = 0;
    return S_OK;
}

DWORD GetCurrentDirectoryA(DWORD theLength, LPSTR theBuffer)
{
    char aBuffer[PATH_MAX] = {0};
    if (getcwd(aBuffer, sizeof(aBuffer)) == nullptr)
    {
        strcpy(aBuffer, "/");
    }
    DWORD aLen = (DWORD)strlen(aBuffer);
    if (theBuffer != nullptr && theLength > aLen)
    {
        strcpy(theBuffer, aBuffer);
    }
    return aLen + 1;
}

BOOL SetCurrentDirectoryA(LPCSTR thePath)
{
    return thePath != nullptr && chdir(thePath) == 0;
}

DWORD GetFullPathNameA(LPCSTR theFileName, DWORD theLength, LPSTR theBuffer, LPSTR* theFilePart)
{
    if (theFileName == nullptr || theBuffer == nullptr)
    {
        return 0;
    }
    char aResolved[PATH_MAX] = {0};
    if (theFileName[0] == '/')
    {
        strncpy(aResolved, theFileName, sizeof(aResolved) - 1);
    }
    else
    {
        char aCwd[PATH_MAX] = {0};
        getcwd(aCwd, sizeof(aCwd));
        snprintf(aResolved, sizeof(aResolved), "%s/%s", aCwd, theFileName);
    }
    DWORD aLen = (DWORD)strlen(aResolved);
    if (theLength > aLen)
    {
        strcpy(theBuffer, aResolved);
    }
    if (theFilePart != nullptr)
    {
        char* aSlash = strrchr(theBuffer, '/');
        *theFilePart = aSlash != nullptr ? aSlash + 1 : theBuffer;
    }
    return aLen;
}

DWORD GetTempPathA(DWORD theLength, LPSTR theBuffer)
{
    const char* aPath = "/data/local/tmp/";
    DWORD aLen = (DWORD)strlen(aPath);
    if (theBuffer != nullptr && theLength > aLen)
    {
        strcpy(theBuffer, aPath);
    }
    return aLen;
}

BOOL CreateDirectoryA(LPCSTR thePath, LPSECURITY_ATTRIBUTES)
{
    if (thePath == nullptr)
    {
        return FALSE;
    }
    return mkdir(thePath, 0777) == 0 || errno == EEXIST;
}

BOOL RemoveDirectoryA(LPCSTR thePath)
{
    return thePath != nullptr && rmdir(thePath) == 0;
}

// ------------------------------------------------------------------ registry (no-op)
LONG RegOpenKeyExA(HKEY, LPCSTR, DWORD, DWORD, HKEY* theResult)
{
    if (theResult != nullptr)
    {
        *theResult = nullptr;
    }
    return ERROR_FILE_NOT_FOUND;
}

LONG RegOpenKeyA(HKEY, LPCSTR, HKEY* theResult)
{
    return RegOpenKeyExA(nullptr, nullptr, 0, 0, theResult);
}

LONG RegCreateKeyExA(HKEY, LPCSTR, DWORD, LPSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, HKEY* theResult, DWORD* theDisposition)
{
    if (theResult != nullptr)
    {
        *theResult = nullptr;
    }
    if (theDisposition != nullptr)
    {
        *theDisposition = 0;
    }
    return ERROR_SUCCESS;
}

LONG RegQueryValueExA(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD)
{
    return ERROR_FILE_NOT_FOUND;
}

LONG RegSetValueExA(HKEY, LPCSTR, DWORD, DWORD, const BYTE*, DWORD)
{
    return ERROR_SUCCESS;
}

LONG RegDeleteKeyA(HKEY, LPCSTR)
{
    return ERROR_SUCCESS;
}

LONG RegDeleteValueA(HKEY, LPCSTR)
{
    return ERROR_SUCCESS;
}

LONG RegCloseKey(HKEY)
{
    return ERROR_SUCCESS;
}

LONG RegEnumKeyExA(HKEY, DWORD, LPSTR, LPDWORD, LPDWORD, LPSTR, LPDWORD, FILETIME*)
{
    return ERROR_NO_MORE_FILES;
}

// ------------------------------------------------------------------ files
HANDLE CreateFileA(LPCSTR theFileName, DWORD theAccess, DWORD, LPSECURITY_ATTRIBUTES, DWORD theDisposition, DWORD, HANDLE)
{
    if (theFileName == nullptr)
    {
        return INVALID_HANDLE_VALUE;
    }
    const char* aMode = "rb";
    if (theDisposition == CREATE_ALWAYS || theDisposition == CREATE_NEW)
    {
        aMode = (theAccess & GENERIC_WRITE) != 0 ? "wb" : "rb";
    }
    else if ((theAccess & GENERIC_WRITE) != 0)
    {
        aMode = "r+b";
    }
    FILE* aFile = fopen(theFileName, aMode);
    if (aFile == nullptr && (theAccess & GENERIC_WRITE) != 0)
    {
        aFile = fopen(theFileName, "wb");
    }
    if (aFile == nullptr)
    {
        return INVALID_HANDLE_VALUE;
    }
    AndroidFile* aHandle = new AndroidFile();
    aHandle->mFile = aFile;
    return (HANDLE)aHandle;
}

BOOL ReadFile(HANDLE theFile, LPVOID theBuffer, DWORD theBytesToRead, LPDWORD theBytesRead, LPOVERLAPPED)
{
    AndroidFile* aHandle = (AndroidFile*)theFile;
    if (aHandle == nullptr || aHandle->mFile == nullptr)
    {
        return FALSE;
    }
    size_t aRead = fread(theBuffer, 1, theBytesToRead, aHandle->mFile);
    if (theBytesRead != nullptr)
    {
        *theBytesRead = (DWORD)aRead;
    }
    return aRead == theBytesToRead || feof(aHandle->mFile);
}

BOOL WriteFile(HANDLE theFile, LPCVOID theBuffer, DWORD theBytesToWrite, LPDWORD theBytesWritten, LPOVERLAPPED)
{
    AndroidFile* aHandle = (AndroidFile*)theFile;
    if (aHandle == nullptr || aHandle->mFile == nullptr)
    {
        return FALSE;
    }
    size_t aWritten = fwrite(theBuffer, 1, theBytesToWrite, aHandle->mFile);
    if (theBytesWritten != nullptr)
    {
        *theBytesWritten = (DWORD)aWritten;
    }
    return aWritten == theBytesToWrite;
}

DWORD SetFilePointer(HANDLE theFile, LONG theDistance, LONG* theHigh, DWORD theMoveMethod)
{
    AndroidFile* aHandle = (AndroidFile*)theFile;
    if (aHandle == nullptr || aHandle->mFile == nullptr)
    {
        return INVALID_SET_FILE_POINTER;
    }
    int aWhence = theMoveMethod == FILE_BEGIN ? SEEK_SET : (theMoveMethod == FILE_CURRENT ? SEEK_CUR : SEEK_END);
    if (fseek(aHandle->mFile, theDistance, aWhence) != 0)
    {
        return INVALID_SET_FILE_POINTER;
    }
    long aPos = ftell(aHandle->mFile);
    if (theHigh != nullptr)
    {
        *theHigh = 0;
    }
    return (DWORD)aPos;
}

DWORD GetFileSize(HANDLE theFile, LPDWORD theHigh)
{
    AndroidFile* aHandle = (AndroidFile*)theFile;
    if (aHandle == nullptr || aHandle->mFile == nullptr)
    {
        return INVALID_FILE_ATTRIBUTES;
    }
    long aCurrent = ftell(aHandle->mFile);
    fseek(aHandle->mFile, 0, SEEK_END);
    long aSize = ftell(aHandle->mFile);
    fseek(aHandle->mFile, aCurrent, SEEK_SET);
    if (theHigh != nullptr)
    {
        *theHigh = 0;
    }
    return (DWORD)aSize;
}

BOOL CloseHandle(HANDLE theObject)
{
    AndroidFile* aHandle = (AndroidFile*)theObject;
    if (aHandle != nullptr && aHandle->mFile != nullptr)
    {
        fclose(aHandle->mFile);
        delete aHandle;
        return TRUE;
    }
    delete (AndroidEvent*)theObject;
    return TRUE;
}

BOOL DeleteFileA(LPCSTR theFileName)
{
    return theFileName != nullptr && remove(theFileName) == 0;
}

BOOL MoveFileA(LPCSTR theExisting, LPCSTR theNew)
{
    return theExisting != nullptr && theNew != nullptr && rename(theExisting, theNew) == 0;
}

BOOL CopyFileA(LPCSTR theExisting, LPCSTR theNew, BOOL)
{
    FILE* aSrc = fopen(theExisting, "rb");
    if (aSrc == nullptr)
    {
        return FALSE;
    }
    FILE* aDst = fopen(theNew, "wb");
    if (aDst == nullptr)
    {
        fclose(aSrc);
        return FALSE;
    }
    char aBuffer[8192];
    size_t aRead = 0;
    while ((aRead = fread(aBuffer, 1, sizeof(aBuffer), aSrc)) > 0)
    {
        fwrite(aBuffer, 1, aRead, aDst);
    }
    fclose(aSrc);
    fclose(aDst);
    return TRUE;
}

DWORD GetFileAttributesA(LPCSTR theFileName)
{
    struct stat aStat;
    if (theFileName == nullptr || stat(theFileName, &aStat) != 0)
    {
        return INVALID_FILE_ATTRIBUTES;
    }
    return S_ISDIR(aStat.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}

BOOL SetFileAttributesA(LPCSTR, DWORD)
{
    return TRUE;
}

BOOL GetFileAttributesExA(LPCSTR theFileName, int, LPVOID theInfo)
{
    struct stat aStat;
    if (theFileName == nullptr || theInfo == nullptr || stat(theFileName, &aStat) != 0)
    {
        return FALSE;
    }
    WIN32_FILE_ATTRIBUTE_DATA* aData = (WIN32_FILE_ATTRIBUTE_DATA*)theInfo;
    memset(aData, 0, sizeof(*aData));
    aData->dwFileAttributes = S_ISDIR(aStat.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    aData->nFileSizeLow = (DWORD)(aStat.st_size & 0xFFFFFFFFu);
    aData->nFileSizeHigh = (DWORD)((uint64_t)aStat.st_size >> 32);
    aData->ftLastWriteTime.dwLowDateTime = (DWORD)(aStat.st_mtime & 0xFFFFFFFFu);
    return TRUE;
}

HANDLE FindFirstFileA(LPCSTR thePattern, LPWIN32_FIND_DATAA theData)
{
    if (thePattern == nullptr || theData == nullptr)
    {
        return INVALID_HANDLE_VALUE;
    }
    AndroidFind* aFind = new AndroidFind();
    SplitPattern(thePattern, aFind->mPatternDir, aFind->mPattern);
    aFind->mDir = opendir(aFind->mPatternDir.c_str());
    if (aFind->mDir == nullptr)
    {
        delete aFind;
        return INVALID_HANDLE_VALUE;
    }
    if (FillFindData(aFind, theData) != ERROR_SUCCESS)
    {
        closedir(aFind->mDir);
        delete aFind;
        return INVALID_HANDLE_VALUE;
    }
    aFind->mFirst = false;
    return (HANDLE)aFind;
}

BOOL FindNextFileA(HANDLE theFind, LPWIN32_FIND_DATAA theData)
{
    AndroidFind* aFind = (AndroidFind*)theFind;
    if (aFind == nullptr || aFind->mDir == nullptr || theData == nullptr)
    {
        return FALSE;
    }
    return FillFindData(aFind, theData) == ERROR_SUCCESS;
}

BOOL FindClose(HANDLE theFind)
{
    AndroidFind* aFind = (AndroidFind*)theFind;
    if (aFind == nullptr)
    {
        return FALSE;
    }
    if (aFind->mDir != nullptr)
    {
        closedir(aFind->mDir);
    }
    delete aFind;
    return TRUE;
}

BOOL FlushFileBuffers(HANDLE theFile)
{
    AndroidFile* aHandle = (AndroidFile*)theFile;
    return aHandle != nullptr && aHandle->mFile != nullptr && fflush(aHandle->mFile) == 0;
}

BOOL GetFileTime(HANDLE theFile, LPFILETIME theCreation, LPFILETIME theAccess, LPFILETIME theWrite)
{
    AndroidFile* aHandle = (AndroidFile*)theFile;
    if (aHandle == nullptr || aHandle->mFile == nullptr)
    {
        return FALSE;
    }
    if (theWrite != nullptr)
    {
        theWrite->dwLowDateTime = 0;
        theWrite->dwHighDateTime = 0;
    }
    (void)theCreation;
    (void)theAccess;
    return TRUE;
}

// ------------------------------------------------------------------ threading / sync
HANDLE CreateEventA(LPSECURITY_ATTRIBUTES, BOOL theManualReset, BOOL theInitialState, LPCSTR)
{
    AndroidEvent* anEvent = new AndroidEvent();
    anEvent->mManualReset = theManualReset != FALSE;
    anEvent->mSignalled = theInitialState != FALSE;
    return (HANDLE)anEvent;
}

BOOL SetEvent(HANDLE theEvent)
{
    AndroidEvent* anEvent = (AndroidEvent*)theEvent;
    if (anEvent == nullptr)
    {
        return FALSE;
    }
    pthread_mutex_lock(&anEvent->mMutex);
    anEvent->mSignalled = true;
    pthread_cond_broadcast(&anEvent->mCond);
    pthread_mutex_unlock(&anEvent->mMutex);
    return TRUE;
}

BOOL ResetEvent(HANDLE theEvent)
{
    AndroidEvent* anEvent = (AndroidEvent*)theEvent;
    if (anEvent == nullptr)
    {
        return FALSE;
    }
    pthread_mutex_lock(&anEvent->mMutex);
    anEvent->mSignalled = false;
    pthread_mutex_unlock(&anEvent->mMutex);
    return TRUE;
}

DWORD WaitForSingleObject(HANDLE theObject, DWORD theMilliseconds)
{
    AndroidEvent* anEvent = (AndroidEvent*)theObject;
    if (anEvent == nullptr)
    {
        return WAIT_TIMEOUT;
    }
    pthread_mutex_lock(&anEvent->mMutex);
    DWORD aResult = WAIT_OBJECT_0;
    if (!anEvent->mSignalled)
    {
        if (theMilliseconds == INFINITE)
        {
            while (!anEvent->mSignalled)
            {
                pthread_cond_wait(&anEvent->mCond, &anEvent->mMutex);
            }
        }
        else
        {
            struct timespec aDeadline;
            clock_gettime(CLOCK_REALTIME, &aDeadline);
            aDeadline.tv_sec += theMilliseconds / 1000;
            aDeadline.tv_nsec += (long)(theMilliseconds % 1000) * 1000000L;
            if (aDeadline.tv_nsec >= 1000000000L)
            {
                aDeadline.tv_sec++;
                aDeadline.tv_nsec -= 1000000000L;
            }
            while (!anEvent->mSignalled)
            {
                if (pthread_cond_timedwait(&anEvent->mCond, &anEvent->mMutex, &aDeadline) == ETIMEDOUT)
                {
                    aResult = anEvent->mSignalled ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
                    break;
                }
            }
        }
    }
    if (anEvent->mSignalled && !anEvent->mManualReset)
    {
        anEvent->mSignalled = false;
    }
    pthread_mutex_unlock(&anEvent->mMutex);
    return anEvent->mSignalled ? WAIT_OBJECT_0 : aResult;
}

DWORD WaitForMultipleObjects(DWORD theCount, const HANDLE* theHandles, BOOL theWaitAll, DWORD theMilliseconds)
{
    if (theCount == 0 || theHandles == nullptr)
    {
        return WAIT_TIMEOUT;
    }
    DWORD aStart = (DWORD)SDL_GetTicks();
    for (;;)
    {
        for (DWORD i = 0; i < theCount; i++)
        {
            if (WaitForSingleObject(theHandles[i], 0) == WAIT_OBJECT_0)
            {
                return i;
            }
        }
        if (!theWaitAll && theMilliseconds != INFINITE && SDL_GetTicks() - aStart >= theMilliseconds)
        {
            return WAIT_TIMEOUT;
        }
        SDL_Delay(1);
    }
}

HANDLE CreateThread(LPSECURITY_ATTRIBUTES, size_t, void* theStartAddress, LPVOID theParameter, DWORD, LPDWORD theThreadId)
{
    auto aFunction = reinterpret_cast<void (*)(void*)>(theStartAddress);
    std::thread* aThread = new std::thread([aFunction, theParameter]() {
        if (aFunction != nullptr)
        {
            aFunction(theParameter);
        }
    });
    aThread->detach();
    if (theThreadId != nullptr)
    {
        *theThreadId = 0;
    }
    return (HANDLE)aThread;
}

uintptr_t _beginthread(void (*theStart)(void*), unsigned, void* theArg)
{
    std::thread* aThread = new std::thread([theStart, theArg]() {
        if (theStart != nullptr)
        {
            theStart(theArg);
        }
    });
    aThread->detach();
    return (uintptr_t)aThread;
}

void _endthread(void)
{
}

// ------------------------------------------------------------------ window / GDI no-ops
BOOL ShowWindow(HWND, int)
{
    return TRUE;
}

HWND SetFocus(HWND theWnd)
{
    return theWnd;
}

HWND GetFocus(void)
{
    return nullptr;
}

BOOL SetWindowPos(HWND, HWND, int, int, int, int, UINT)
{
    return TRUE;
}

BOOL GetWindowRect(HWND, LPRECT theRect)
{
    if (theRect != nullptr)
    {
        theRect->left = 0;
        theRect->top = 0;
        theRect->right = 800;
        theRect->bottom = 600;
    }
    return TRUE;
}

BOOL GetClientRect(HWND, LPRECT theRect)
{
    return GetWindowRect(nullptr, theRect);
}

BOOL ClientToScreen(HWND, LPPOINT)
{
    return TRUE;
}

BOOL ScreenToClient(HWND, LPPOINT)
{
    return TRUE;
}

BOOL GetWindowPlacement(HWND, LPWINDOWPLACEMENT thePlacement)
{
    if (thePlacement != nullptr)
    {
        memset(thePlacement, 0, sizeof(*thePlacement));
        thePlacement->length = sizeof(WINDOWPLACEMENT);
        thePlacement->showCmd = SW_SHOWNORMAL;
    }
    return TRUE;
}

int GetSystemMetrics(int theIndex)
{
    int aWidth = 1920;
    int aHeight = 1080;
    SDL_Rect aBounds;
    if (SDL_GetDisplayBounds(0, &aBounds))
    {
        aWidth = aBounds.w;
        aHeight = aBounds.h;
    }
    switch (theIndex)
    {
    case SM_CXSCREEN:
    case SM_CXFULLSCREEN:
    case SM_CXVIRTUALSCREEN:
        return aWidth;
    case SM_CYSCREEN:
    case SM_CYFULLSCREEN:
    case SM_CYVIRTUALSCREEN:
        return aHeight;
    default:
        return 0;
    }
}

BOOL AdjustWindowRect(LPRECT theRect, DWORD, BOOL)
{
    return theRect != nullptr;
}

BOOL AdjustWindowRectEx(LPRECT theRect, DWORD, BOOL, DWORD)
{
    return theRect != nullptr;
}

BOOL GetCursorPos(LPPOINT thePoint)
{
    float aX = 0.0f;
    float aY = 0.0f;
    SDL_GetGlobalMouseState(&aX, &aY);
    if (thePoint != nullptr)
    {
        thePoint->x = (LONG)aX;
        thePoint->y = (LONG)aY;
    }
    return TRUE;
}

BOOL SetCursorPos(int theX, int theY)
{
    return SDL_WarpMouseGlobal((float)theX, (float)theY);
}

HWND SetCapture(HWND theWnd)
{
    return theWnd;
}

BOOL ReleaseCapture(void)
{
    return TRUE;
}

BOOL SetForegroundWindow(HWND)
{
    return TRUE;
}

HWND GetActiveWindow(void)
{
    return nullptr;
}

BOOL IsWindowVisible(HWND)
{
    return TRUE;
}

BOOL SetWindowTextA(HWND, LPCSTR)
{
    return TRUE;
}

int GetWindowTextA(HWND, LPSTR theString, int theCount)
{
    if (theString != nullptr && theCount > 0)
    {
        if (theCount > 1)
        {
            strcpy(theString, "Plants vs. Zombies");
        }
        else
        {
            theString[0] = 0;
        }
    }
    return 15;
}

BOOL InvalidateRect(HWND, const RECT*, BOOL)
{
    return TRUE;
}

BOOL UpdateWindow(HWND)
{
    return TRUE;
}

BOOL PostMessageA(HWND, UINT, ULONG_PTR, LONG_PTR)
{
    return TRUE;
}

LRESULT SendMessageA(HWND, UINT, ULONG_PTR, LONG_PTR)
{
    return 0;
}

BOOL PeekMessageA(LPMSG, HWND, UINT, UINT, UINT)
{
    return FALSE;
}

BOOL GetMessageA(LPMSG, HWND, UINT, UINT)
{
    return FALSE;
}

BOOL TranslateMessage(const MSG*)
{
    return TRUE;
}

LONG_PTR DispatchMessageA(const MSG*)
{
    return 0;
}

HCURSOR SetCursor(HCURSOR theCursor)
{
    return theCursor;
}

HCURSOR LoadCursorA(HINSTANCE, LPCSTR)
{
    return nullptr;
}

int ShowCursor(BOOL)
{
    return 0;
}

HBRUSH CreateSolidBrush(COLORREF)
{
    return nullptr;
}

BOOL DeleteObject(HGDIOBJ)
{
    return TRUE;
}

// ------------------------------------------------------------------ critical sections
void InitializeCriticalSection(LPCRITICAL_SECTION theSection)
{
    if (theSection != nullptr)
    {
        pthread_mutexattr_t anAttr;
        pthread_mutexattr_init(&anAttr);
        pthread_mutexattr_settype(&anAttr, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&theSection->mMutex, &anAttr);
        pthread_mutexattr_destroy(&anAttr);
    }
}

void DeleteCriticalSection(LPCRITICAL_SECTION theSection)
{
    if (theSection != nullptr)
    {
        pthread_mutex_destroy(&theSection->mMutex);
    }
}

void EnterCriticalSection(LPCRITICAL_SECTION theSection)
{
    if (theSection != nullptr)
    {
        pthread_mutex_lock(&theSection->mMutex);
    }
}

void LeaveCriticalSection(LPCRITICAL_SECTION theSection)
{
    if (theSection != nullptr)
    {
        pthread_mutex_unlock(&theSection->mMutex);
    }
}

BOOL TryEnterCriticalSection(LPCRITICAL_SECTION theSection)
{
    if (theSection == nullptr)
    {
        return FALSE;
    }
    return pthread_mutex_trylock(&theSection->mMutex) == 0;
}

// ------------------------------------------------------------------ CRT shims
int _snprintf(char* theBuffer, size_t theCount, const char* theFormat, ...)
{
    va_list anArgs;
    va_start(anArgs, theFormat);
    int aResult = vsnprintf(theBuffer, theCount, theFormat, anArgs);
    va_end(anArgs);
    return aResult;
}

int _vsnprintf(char* theBuffer, size_t theCount, const char* theFormat, va_list theArgs)
{
    return vsnprintf(theBuffer, theCount, theFormat, theArgs);
}

int _stricmp(const char* theA, const char* theB)
{
    return strcasecmp(theA, theB);
}

int _strnicmp(const char* theA, const char* theB, size_t theCount)
{
    return strncasecmp(theA, theB, theCount);
}

int stricmp(const char* theA, const char* theB)
{
    return _stricmp(theA, theB);
}

int strnicmp(const char* theA, const char* theB, size_t theCount)
{
    return _strnicmp(theA, theB, theCount);
}

char* _itoa(int theValue, char* theBuffer, int theRadix)
{
    if (theRadix == 10)
    {
        sprintf(theBuffer, "%d", theValue);
    }
    else if (theRadix == 16)
    {
        sprintf(theBuffer, "%x", theValue);
    }
    else
    {
        sprintf(theBuffer, "%d", theValue);
    }
    return theBuffer;
}

char* itoa(int theValue, char* theBuffer, int theRadix)
{
    return _itoa(theValue, theBuffer, theRadix);
}

char* _ltoa(long theValue, char* theBuffer, int theRadix)
{
    sprintf(theBuffer, theRadix == 16 ? "%lx" : "%ld", theValue);
    return theBuffer;
}

char* ltoa(long theValue, char* theBuffer, int theRadix)
{
    return _ltoa(theValue, theBuffer, theRadix);
}

char* _ultoa(unsigned long theValue, char* theBuffer, int theRadix)
{
    sprintf(theBuffer, theRadix == 16 ? "%lx" : "%lu", theValue);
    return theBuffer;
}

int strcpy_s(char* theDst, size_t theSize, const char* theSrc)
{
    if (theDst == nullptr || theSize == 0)
    {
        return EINVAL;
    }
    if (theSrc == nullptr)
    {
        theDst[0] = 0;
        return EINVAL;
    }
    strncpy(theDst, theSrc, theSize - 1);
    theDst[theSize - 1] = 0;
    return 0;
}

int strcat_s(char* theDst, size_t theSize, const char* theSrc)
{
    if (theDst == nullptr || theSrc == nullptr || theSize == 0)
    {
        return EINVAL;
    }
    size_t aLen = strlen(theDst);
    if (aLen + strlen(theSrc) >= theSize)
    {
        return ERANGE;
    }
    strcat(theDst, theSrc);
    return 0;
}

int sprintf_s(char* theDst, size_t theSize, const char* theFormat, ...)
{
    va_list anArgs;
    va_start(anArgs, theFormat);
    int aResult = vsnprintf(theDst, theSize, theFormat, anArgs);
    va_end(anArgs);
    return aResult;
}

int _mkdir(const char* thePath)
{
    return mkdir(thePath, 0777);
}

int _rmdir(const char* thePath)
{
    return rmdir(thePath);
}

int _chdir(const char* thePath)
{
    return chdir(thePath);
}

int _access(const char* thePath, int)
{
    return access(thePath, F_OK);
}

int _wtoi(const wchar_t* theString)
{
    return theString != nullptr ? (int)wcstol(theString, nullptr, 10) : 0;
}

} // extern "C"
