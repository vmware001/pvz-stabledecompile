// POSIX/SDL3 implementation of the Win32 subset declared in win_compat/android_win32.h.
//
// Everything here is deliberately small and "good enough to boot": file handles
// are FILE*, find handles are DIR*, events are pthread primitives, window/GDI
// calls are harmless no-ops (the real window lives in SDL3).
#include "android_win32.h"

#include <SDL3/SDL.h>
#include <android/log.h>

#include <algorithm>
#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace
{

char gAppDir[PATH_MAX] = "/data/data/io.github.vmware001.pvzgodyt/files";

// The game is Windows source and builds a lot of paths with backslashes
// ("userdata\\game1_70.dat", "compiled\\particles\\...").  POSIX only
// understands '/', so every path that reaches the OS through this layer is
// normalised first; the Windows build is untouched because this file is
// Android-only.
std::string AndroidPosixPath(const char* thePath)
{
    std::string aResult = (thePath != nullptr) ? thePath : "";
    for (char& aChar : aResult)
    {
        if (aChar == '\\')
        {
            aChar = '/';
        }
    }
    return aResult;
}

// One-line debug argument file support: Android has no command line, so
// /sdcard/Android/data/<pkg>/files/pvz_args.txt (plus the per-launch
// pvz_args_intent.txt written by PvzActivity for `am start --es pvzargs ...`)
// are folded into GetCommandLineA().  Repair the file if a stale one is there.
bool ReadArgsFile(const char* theName, std::string& theArgs)
{
    FILE* aFile = fopen(theName, "rb");
    if (aFile == nullptr)
    {
        return false;
    }
    char aBuffer[1024] = {0};
    size_t aRead = fread(aBuffer, 1, sizeof(aBuffer) - 1, aFile);
    fclose(aFile);
    std::string aText(aBuffer, aRead);
    // Keep only the first line(s); newlines are argument separators.
    for (char& aChar : aText)
    {
        if (aChar == '\r' || aChar == '\n' || aChar == '\t')
        {
            aChar = ' ';
        }
    }
    while (!aText.empty() && aText.front() == ' ')
    {
        aText.erase(aText.begin());
    }
    while (!aText.empty() && aText.back() == ' ')
    {
        aText.pop_back();
    }
    if (aText.empty())
    {
        return false;
    }
    theArgs = aText;
    return true;
}

// Every emulate Windows handle starts with a kind tag so CloseHandle() can tell
// FILE / event / find / file-mapping handles apart.
enum AndroidHandleKind : uint32_t
{
    ANDROID_HANDLE_FILE = 0x46494C45u,    // 'FILE'
    ANDROID_HANDLE_FIND = 0x46494E44u,    // 'FIND'
    ANDROID_HANDLE_EVENT = 0x45564E54u,   // 'EVNT'
    ANDROID_HANDLE_MAPPING = 0x4D415000u, // 'MAP\0'
};

struct AndroidHandleHeader
{
    uint32_t mKind = 0;
};

struct AndroidFile
{
    uint32_t mKind = ANDROID_HANDLE_FILE;
    FILE* mFile = nullptr;
};

struct AndroidFind
{
    uint32_t mKind = ANDROID_HANDLE_FIND;
    DIR* mDir = nullptr;
    std::string mPatternDir;
    std::string mPattern;
    bool mFirst = true;
};

struct AndroidEventImpl
{
    uint32_t mKind = ANDROID_HANDLE_EVENT;
    pthread_mutex_t mMutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t mCond = PTHREAD_COND_INITIALIZER;
    bool mSignalled = false;
    bool mManualReset = false;
};

struct AndroidMapping
{
    uint32_t mKind = ANDROID_HANDLE_MAPPING;
    std::string mName;
    HANDLE mFile = nullptr;
    std::vector<char> mData;
};

std::mutex gMappingMutex;
std::vector<AndroidMapping*> gMappings;

// Named mappings (PakInterface shares one PakInterfaceBase* through a named
// mapping) must return the same buffer for every caller in the process.
AndroidMapping* FindNamedMapping(const char* theName)
{
    if (theName == nullptr || *theName == 0)
    {
        return nullptr;
    }
    for (AndroidMapping* aMapping : gMappings)
    {
        if (aMapping->mName == theName)
        {
            return aMapping;
        }
    }
    return nullptr;
}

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

BOOL QueryPerformanceCounter(LARGE_INTEGER* theCount)
{
    if (theCount != nullptr)
    {
        theCount->QuadPart = (int64_t)SDL_GetPerformanceCounter();
    }
    return TRUE;
}

BOOL QueryPerformanceFrequency(LARGE_INTEGER* theFrequency)
{
    if (theFrequency != nullptr)
    {
        theFrequency->QuadPart = (int64_t)SDL_GetPerformanceFrequency();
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
    std::string aName = AndroidPosixPath(theFileName);
    if (!aName.empty() && aName[0] == '/')
    {
        strncpy(aResolved, aName.c_str(), sizeof(aResolved) - 1);
    }
    else
    {
        char aCwd[PATH_MAX] = {0};
        getcwd(aCwd, sizeof(aCwd));
        snprintf(aResolved, sizeof(aResolved), "%s/%s", aCwd, aName.c_str());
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
    std::string aPath = AndroidPosixPath(theFileName);
    FILE* aFile = fopen(aPath.c_str(), aMode);
    if (aFile == nullptr && (theAccess & GENERIC_WRITE) != 0)
    {
        aFile = fopen(aPath.c_str(), "wb");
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
    if (theObject == nullptr || theObject == INVALID_HANDLE_VALUE)
    {
        return FALSE;
    }
    AndroidHandleHeader* aHeader = (AndroidHandleHeader*)theObject;
    switch (aHeader->mKind)
    {
    case ANDROID_HANDLE_FILE:
    {
        AndroidFile* aFile = (AndroidFile*)theObject;
        if (aFile->mFile != nullptr)
        {
            fclose(aFile->mFile);
        }
        delete aFile;
        return TRUE;
    }
    case ANDROID_HANDLE_EVENT:
        delete (AndroidEventImpl*)theObject;
        return TRUE;
    case ANDROID_HANDLE_FIND:
        return FindClose(theObject);
    case ANDROID_HANDLE_MAPPING:
    {
        AndroidMapping* aMapping = (AndroidMapping*)theObject;
        {
            std::lock_guard<std::mutex> aLock(gMappingMutex);
            gMappings.erase(std::remove(gMappings.begin(), gMappings.end(), aMapping), gMappings.end());
        }
        delete aMapping;
        return TRUE;
    }
    default:
        // Unknown handle: nothing sane can be done, but never crash the game.
        return FALSE;
    }
}

BOOL DeleteFileA(LPCSTR theFileName)
{
    return theFileName != nullptr && remove(AndroidPosixPath(theFileName).c_str()) == 0;
}

BOOL MoveFileA(LPCSTR theExisting, LPCSTR theNew)
{
    return theExisting != nullptr && theNew != nullptr &&
        rename(AndroidPosixPath(theExisting).c_str(), AndroidPosixPath(theNew).c_str()) == 0;
}

BOOL CopyFileA(LPCSTR theExisting, LPCSTR theNew, BOOL)
{
    FILE* aSrc = fopen(AndroidPosixPath(theExisting).c_str(), "rb");
    if (aSrc == nullptr)
    {
        return FALSE;
    }
    FILE* aDst = fopen(AndroidPosixPath(theNew).c_str(), "wb");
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
    if (theFileName == nullptr)
    {
        return INVALID_FILE_ATTRIBUTES;
    }
    struct stat aStat;
    if (stat(AndroidPosixPath(theFileName).c_str(), &aStat) != 0)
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
    if (theFileName == nullptr || theInfo == nullptr)
    {
        return FALSE;
    }
    struct stat aStat;
    if (stat(AndroidPosixPath(theFileName).c_str(), &aStat) != 0)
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
    std::string aPattern = AndroidPosixPath(thePattern);
    SplitPattern(aPattern, aFind->mPatternDir, aFind->mPattern);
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

// Unsuffixed Wide/ANSI aliases used directly by PakInterface.h.
HANDLE FindFirstFile(LPCSTR thePattern, LPWIN32_FIND_DATAA theData)
{
    return FindFirstFileA(thePattern, theData);
}

BOOL FindNextFile(HANDLE theFind, LPWIN32_FIND_DATAA theData)
{
    return FindNextFileA(theFind, theData);
}

// _wfopen: the game passes UTF-16 paths from the Win32 layer.  Convert to UTF-8
// (the only encoding Android's CRT understands) and call fopen().
FILE* _wfopen(const wchar_t* theFileName, const wchar_t* theMode)
{
    if (theFileName == nullptr || theMode == nullptr)
    {
        return nullptr;
    }
    char aPath[PATH_MAX * 3];
    char aMode[16];
    char* aConverted = SDL_iconv_string("UTF-8", "WCHAR_T",
        (const char*)theFileName, (wcslen(theFileName) + 1) * sizeof(wchar_t));
    if (aConverted == nullptr)
    {
        return nullptr;
    }
    strncpy(aPath, aConverted, sizeof(aPath) - 1);
    aPath[sizeof(aPath) - 1] = 0;
    SDL_free(aConverted);
    size_t aModeLen = wcslen(theMode);
    if (aModeLen >= sizeof(aMode))
    {
        aModeLen = sizeof(aMode) - 1;
    }
    for (size_t i = 0; i < aModeLen; i++)
    {
        aMode[i] = (char)(theMode[i] & 0xFF);
    }
    aMode[aModeLen] = 0;
    return fopen(AndroidPosixPath(aPath).c_str(), aMode);
}

// ------------------------------------------------------ memory mapped files
HANDLE CreateFileMappingA(HANDLE theFile, LPSECURITY_ATTRIBUTES, DWORD,
    DWORD theSizeHigh, DWORD theSizeLow, LPCSTR theName)
{
    uint64_t aSize = ((uint64_t)theSizeHigh << 32) | theSizeLow;

    std::lock_guard<std::mutex> aLock(gMappingMutex);

    AndroidMapping* aExisting = FindNamedMapping(theName);
    if (aExisting != nullptr)
    {
        return (HANDLE)aExisting;
    }

    AndroidMapping* aMapping = new AndroidMapping();
    aMapping->mName = (theName != nullptr) ? theName : "";
    aMapping->mFile = theFile;

    if (theFile == nullptr || theFile == INVALID_HANDLE_VALUE)
    {
        if (aSize == 0)
        {
            aSize = 4096;
        }
        aMapping->mData.resize((size_t)aSize, 0);
    }
    else
    {
        AndroidFile* aHandle = (AndroidFile*)theFile;
        if (aHandle->mKind != ANDROID_HANDLE_FILE || aHandle->mFile == nullptr)
        {
            delete aMapping;
            return nullptr;
        }
        long aSaved = ftell(aHandle->mFile);
        fseek(aHandle->mFile, 0, SEEK_END);
        long aFileSize = ftell(aHandle->mFile);
        fseek(aHandle->mFile, 0, SEEK_SET);
        if (aSize == 0)
        {
            aSize = (uint64_t)aFileSize;
        }
        aMapping->mData.resize((size_t)aSize);
        size_t aRead = 0;
        if (aSize > 0 && aFileSize > 0)
        {
            aRead = fread(aMapping->mData.data(), 1, (size_t)aSize, aHandle->mFile);
        }
        if (aRead < aMapping->mData.size())
        {
            // Reading past EOF is fine: the tail stays zero-filled.
        }
        fseek(aHandle->mFile, aSaved, SEEK_SET);
    }

    gMappings.push_back(aMapping);
    return (HANDLE)aMapping;
}

PVOID MapViewOfFile(HANDLE theMapping, DWORD, DWORD theOffsetHigh, DWORD theOffsetLow,
    size_t theNumberOfBytes)
{
    AndroidMapping* aMapping = (AndroidMapping*)theMapping;
    if (aMapping == nullptr || aMapping->mKind != ANDROID_HANDLE_MAPPING)
    {
        return nullptr;
    }
    uint64_t anOffset = ((uint64_t)theOffsetHigh << 32) | theOffsetLow;
    if (anOffset >= aMapping->mData.size())
    {
        return nullptr;
    }
    (void)theNumberOfBytes;
    return aMapping->mData.data() + anOffset;
}

BOOL UnmapViewOfFile(const void*)
{
    // The buffer is owned by the mapping handle and freed in CloseHandle().
    return TRUE;
}

BOOL FlushViewOfFile(const void*, size_t)
{
    return TRUE;
}

// ------------------------------------------------------------------ threading / sync
HANDLE CreateEventA(LPSECURITY_ATTRIBUTES, BOOL theManualReset, BOOL theInitialState, LPCSTR)
{
    AndroidEventImpl* anEvent = new AndroidEventImpl();
    anEvent->mManualReset = theManualReset != FALSE;
    anEvent->mSignalled = theInitialState != FALSE;
    return (HANDLE)anEvent;
}

BOOL SetEvent(HANDLE theEvent)
{
    AndroidEventImpl* anEvent = (AndroidEventImpl*)theEvent;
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
    AndroidEventImpl* anEvent = (AndroidEventImpl*)theEvent;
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
    AndroidEventImpl* anEvent = (AndroidEventImpl*)theObject;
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

BOOL CreateCaret(HWND, HBITMAP, int, int)
{
    return TRUE;
}

BOOL SetCaretPos(int, int)
{
    return TRUE;
}

BOOL ShowCaret(HWND)
{
    return TRUE;
}

BOOL HideCaret(HWND)
{
    return TRUE;
}

BOOL DestroyCaret(void)
{
    return TRUE;
}

HANDLE GetCurrentThread(void)
{
    return (HANDLE)pthread_self();
}

int GetThreadPriority(HANDLE)
{
    return THREAD_PRIORITY_NORMAL;
}

BOOL SetThreadPriority(HANDLE, int)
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

int strcmpi(const char* theA, const char* theB)
{
    return _stricmp(theA, theB);
}

int _strcmpi(const char* theA, const char* theB)
{
    return _stricmp(theA, theB);
}

int sscanf_s(const char* theBuffer, const char* theFormat, ...)
{
    va_list anArgs;
    va_start(anArgs, theFormat);
    int aResult = vsscanf(theBuffer, theFormat, anArgs);
    va_end(anArgs);
    return aResult;
}

char* strupr(char* theString)
{
    if (theString != nullptr)
    {
        for (char* p = theString; *p; p++)
        {
            *p = (char)toupper((unsigned char)*p);
        }
    }
    return theString;
}

// MSVC 64-bit time CRT entry points.
__time64_t _time64(__time64_t* theTime)
{
    time_t aNow = time(nullptr);
    if (theTime != nullptr)
    {
        *theTime = (__time64_t)aNow;
    }
    return (__time64_t)aNow;
}

__time32_t _time32(__time32_t* theTime)
{
    time_t aNow = time(nullptr);
    if (theTime != nullptr)
    {
        *theTime = (__time32_t)aNow;
    }
    return (__time32_t)aNow;
}

struct tm* _localtime64(const __time64_t* theTime)
{
    time_t aTime = (theTime != nullptr) ? (time_t)*theTime : time(nullptr);
    return localtime(&aTime);
}

errno_t _localtime64_s(struct tm* theTm, const __time64_t* theTime)
{
    if (theTm == nullptr || theTime == nullptr)
    {
        return EINVAL;
    }
    time_t aTime = (time_t)*theTime;
    if (localtime_r(&aTime, theTm) == nullptr)
    {
        return EINVAL;
    }
    return 0;
}

errno_t _gmtime64_s(struct tm* theTm, const __time64_t* theTime)
{
    if (theTm == nullptr || theTime == nullptr)
    {
        return EINVAL;
    }
    time_t aTime = (time_t)*theTime;
    if (gmtime_r(&aTime, theTm) == nullptr)
    {
        return EINVAL;
    }
    return 0;
}

char* _ctime64(const __time64_t* theTime)
{
    time_t aTime = (theTime != nullptr) ? (time_t)*theTime : time(nullptr);
    return ctime(&aTime);
}

double _difftime64(__time64_t theT1, __time64_t theT0)
{
    return (double)(theT1 - theT0);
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

char* _getcwd(char* theBuffer, int theMaxLen)
{
    return getcwd(theBuffer, (size_t)theMaxLen);
}

char* _strtime(char* theBuffer)
{
    time_t aNow = time(nullptr);
    struct tm aTm;
    localtime_r(&aNow, &aTm);
    strftime(theBuffer, 9, "%H:%M:%S", &aTm);
    return theBuffer;
}

int vsnwprintf(wchar_t* theBuffer, size_t theCount, const wchar_t* theFormat, va_list theArgs)
{
    return vswprintf(theBuffer, theCount, theFormat, theArgs);
}


// ---------------------------------------------------------------------------
// Win32 application layer (window messages, GDI, dialogs, clipboard, ...)
// ---------------------------------------------------------------------------
// The game creates and renders its window through SDL3 (LawnApp::MakeWindow),
// so nothing below is on the Android hot path: these are safe no-ops that keep
// the unchanged Win32 framework sources compiling and let stray calls fail
// gracefully instead of crashing.

HBRUSH gAndroidFakeBrush = nullptr;

HDC GetDC(HWND)
{
    return nullptr;
}

int ReleaseDC(HWND, HDC)
{
    return 1;
}

HDC BeginPaint(HWND, LPPAINTSTRUCT thePaint)
{
    if (thePaint != nullptr)
    {
        memset(thePaint, 0, sizeof(*thePaint));
    }
    return nullptr;
}

BOOL EndPaint(HWND, const PAINTSTRUCT*)
{
    return TRUE;
}

HGDIOBJ SelectObject(HDC, HGDIOBJ theObject)
{
    return theObject;
}

BOOL DeleteDC(HDC)
{
    return TRUE;
}

HDC CreateCompatibleDC(HDC)
{
    return nullptr;
}

HBITMAP CreateDIBSection(HDC, const BITMAPINFO*, UINT, void** theBits, HANDLE, DWORD)
{
    if (theBits != nullptr)
    {
        *theBits = nullptr;
    }
    return nullptr;
}

int GetDeviceCaps(HDC, int theIndex)
{
    // LOGPIXELSY (88) is the only value the framework asks for in practice.
    return (theIndex == 88) ? 96 : 0;
}

int MulDiv(int theNumber, int theNumerator, int theDenominator)
{
    if (theDenominator == 0)
    {
        return 0;
    }
    return (int)(((int64_t)theNumber * theNumerator) / theDenominator);
}

int GetObjectA(HGDIOBJ, int theSize, LPVOID theObject)
{
    if (theObject != nullptr && theSize > 0)
    {
        memset(theObject, 0, (size_t)theSize);
    }
    return 0;
}

HGDIOBJ GetStockObject(int)
{
    return nullptr;
}

HFONT CreateFontA(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCSTR)
{
    return nullptr;
}

HFONT CreateFontIndirectA(const LOGFONTA*)
{
    return nullptr;
}

BOOL GetTextMetricsA(HDC, LPTEXTMETRICA theMetrics)
{
    if (theMetrics != nullptr)
    {
        memset(theMetrics, 0, sizeof(*theMetrics));
        theMetrics->tmHeight = 12;
        theMetrics->tmAscent = 10;
        theMetrics->tmDescent = 2;
    }
    return TRUE;
}

BOOL GetTextExtentPoint32A(HDC, LPCSTR theString, int theCount, LPSIZE theSize)
{
    if (theSize != nullptr)
    {
        theSize->cx = (theCount > 0) ? theCount * 6 : 0;
        theSize->cy = 12;
    }
    (void)theString;
    return TRUE;
}

BOOL GetTextExtentPoint32W(HDC, LPCWSTR theString, int theCount, LPSIZE theSize)
{
    return GetTextExtentPoint32A(nullptr, nullptr, theCount, theSize);
}

int SetBkMode(HDC, int)
{
    return 1;
}

COLORREF SetTextColor(HDC, COLORREF theColor)
{
    return theColor;
}

COLORREF SetBkColor(HDC, COLORREF theColor)
{
    return theColor;
}

BOOL TextOutA(HDC, int, int, LPCSTR, int)
{
    return TRUE;
}

BOOL Rectangle(HDC, int, int, int, int)
{
    return TRUE;
}

BOOL FillRect(HDC, const RECT*, HBRUSH)
{
    return TRUE;
}

int IntersectClipRect(HDC, int, int, int, int)
{
    return 1;
}

BOOL GdiFlush(void)
{
    return TRUE;
}

int GetDlgCtrlID(HWND)
{
    return 0;
}

HWND CreateWindowExA(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID)
{
    return nullptr;
}

BOOL DestroyWindow(HWND)
{
    return TRUE;
}

LRESULT DefWindowProcA(HWND, UINT, WPARAM, LPARAM theParam)
{
    return (LRESULT)theParam;
}

BOOL EnumWindows(WNDENUMPROC, LPARAM)
{
    return TRUE;
}

BOOL EnumChildWindows(HWND, WNDENUMPROC, LPARAM)
{
    return TRUE;
}

int GetClassNameA(HWND, LPSTR theClassName, int theMaxCount)
{
    if (theClassName != nullptr && theMaxCount > 0)
    {
        theClassName[0] = 0;
    }
    return 0;
}

HWND GetDlgItem(HWND, int)
{
    return nullptr;
}

BOOL EndDialog(HWND, INT_PTR)
{
    return TRUE;
}

BOOL MoveWindow(HWND, int, int, int, int, BOOL)
{
    return TRUE;
}

HWND SetParent(HWND theChild, HWND)
{
    return theChild;
}

int MapWindowPoints(HWND, HWND, LPPOINT, UINT)
{
    return 0;
}

HWND WindowFromPoint(POINT)
{
    return nullptr;
}

BOOL IsChild(HWND, HWND)
{
    return FALSE;
}

BOOL IsIconic(HWND)
{
    return FALSE;
}

UINT_PTR SetTimer(HWND, UINT_PTR theId, UINT, void*)
{
    return theId;
}

BOOL KillTimer(HWND, UINT_PTR)
{
    return TRUE;
}

UINT RegisterWindowMessageA(LPCSTR)
{
    return 0xC000;
}

HANDLE CreateMutexA(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR)
{
    static int sMutex;
    return (HANDLE)&sMutex;
}

DWORD GetMessagePos(void)
{
    return 0;
}

LPSTR GetCommandLineA(void)
{
    // Android has no usable command line: SDL_main gets argc/argv but the game
    // reads GetCommandLineA() directly for its debug switches (--iz-endless,
    // --iz-enhanced, -tod, ...).  Fold the optional argument files in:
    //   files/pvz_args_intent.txt  written by PvzActivity for
    //                              `am start ... --es pvzargs "--iz-enhanced"`
    //   files/pvz_args.txt         persistent one-line debug args (adb push)
    static char sCommandLine[1536] = "PlantsVsZombies.exe";
    static bool sBuilt = false;
    if (!sBuilt)
    {
        sBuilt = true;
        std::string aExtra;
        std::string aArgs;
        if (ReadArgsFile("pvz_args_intent.txt", aArgs))
        {
            aExtra += " ";
            aExtra += aArgs;
            // One-shot: never let a debug launch leak into the next normal start.
            remove("pvz_args_intent.txt");
        }
        if (ReadArgsFile("pvz_args.txt", aArgs))
        {
            aExtra += " ";
            aExtra += aArgs;
            // One-shot as well: adb push of files/pvz_args.txt is a *next launch*
            // debug switch.  Leaving it around made every later icon launch jump
            // straight into IZE Enhanced instead of the main menu.
            remove("pvz_args.txt");
        }
        if (!aExtra.empty() && strlen(sCommandLine) + aExtra.size() < sizeof(sCommandLine) - 1)
        {
            strncat(sCommandLine, aExtra.c_str(), sizeof(sCommandLine) - strlen(sCommandLine) - 1);
        }
        __android_log_print(ANDROID_LOG_INFO, "PvzAndroid", "command line: %s", sCommandLine);
    }
    return sCommandLine;
}

UINT GetWindowsDirectoryA(LPSTR theBuffer, UINT theSize)
{
    (void)theSize;
    if (theBuffer != nullptr)
    {
        strncpy(theBuffer, gAppDir, theSize - 1);
        theBuffer[theSize - 1] = 0;
    }
    return (UINT)strlen(gAppDir);
}

BOOL SystemParametersInfoA(UINT theAction, UINT, PVOID theParam, UINT)
{
    if (theAction == SPI_GETWORKAREA && theParam != nullptr)
    {
        RECT* aRect = (RECT*)theParam;
        aRect->left = 0;
        aRect->top = 0;
        aRect->right = 1920;
        aRect->bottom = 1080;
    }
    return TRUE;
}

LONG ChangeDisplaySettingsA(DEVMODEA*, DWORD)
{
    return DISP_CHANGE_SUCCESSFUL;
}

BOOL GetVersionExA(LPOSVERSIONINFOA theInfo)
{
    // Report a modern Windows so every legacy "is this Win9x/Vista" check is
    // false without crashing.
    if (theInfo != nullptr)
    {
        theInfo->dwMajorVersion = 10;
        theInfo->dwMinorVersion = 0;
        theInfo->dwBuildNumber = 19045;
        theInfo->dwPlatformId = VER_PLATFORM_WIN32_NT;
    }
    return TRUE;
}

ATOM RegisterClassA(const WNDCLASSA*)
{
    return 1;
}

BOOL UnregisterClassA(LPCSTR, HINSTANCE)
{
    return TRUE;
}

LONG GetWindowLongA(HWND, int)
{
    return 0;
}

LONG SetWindowLongA(HWND, int, LONG theValue)
{
    return theValue;
}

HWND GetParent(HWND)
{
    return nullptr;
}

BOOL EnableWindow(HWND, BOOL)
{
    return TRUE;
}

int GetKeyState(int)
{
    return 0;
}

HICON LoadIconA(HINSTANCE, LPCSTR)
{
    return nullptr;
}

BOOL DestroyCursor(HCURSOR)
{
    return TRUE;
}

INT_PTR SendDlgItemMessageA(HWND, int, UINT, WPARAM, LPARAM)
{
    return 0;
}

BOOL OpenClipboard(HWND)
{
    return FALSE;
}

BOOL CloseClipboard(void)
{
    return TRUE;
}

BOOL EmptyClipboard(void)
{
    return TRUE;
}

HANDLE SetClipboardData(UINT, HANDLE theHandle)
{
    return theHandle;
}

HANDLE GetClipboardData(UINT)
{
    return nullptr;
}

BOOL IsClipboardFormatAvailable(UINT)
{
    return FALSE;
}

HGLOBAL GlobalAlloc(UINT theFlags, size_t theBytes)
{
    void* aBlock = (theFlags & GMEM_ZEROINIT) ? calloc(1, theBytes) : malloc(theBytes);
    return (HGLOBAL)aBlock;
}

HGLOBAL GlobalFree(HGLOBAL theBlock)
{
    free(theBlock);
    return nullptr;
}

LPVOID GlobalLock(HGLOBAL theBlock)
{
    return (LPVOID)theBlock;
}

BOOL GlobalUnlock(HGLOBAL)
{
    return TRUE;
}

HRSRC FindResourceA(HMODULE, LPCSTR, LPCSTR)
{
    return nullptr;
}

HGLOBAL LoadResource(HMODULE, HRSRC)
{
    return nullptr;
}

DWORD SizeofResource(HMODULE, HRSRC)
{
    return 0;
}

LPVOID LockResource(HGLOBAL theResource)
{
    return (LPVOID)theResource;
}

HINSTANCE ShellExecuteA(HWND, LPCSTR, LPCSTR theFile, LPCSTR, LPCSTR, INT)
{
    __android_log_print(ANDROID_LOG_INFO, "PvzAndroid", "ShellExecute(%s) ignored on Android",
        theFile != nullptr ? theFile : "(null)");
    return nullptr;
}

HRESULT CoInitialize(LPVOID)
{
    return S_OK;
}

void CoUninitialize(void)
{
}

LPTOP_LEVEL_EXCEPTION_FILTER SetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER)
{
    // SEH does not exist on Android; the crash file path is SEHCatcher_stub.cpp.
    return nullptr;
}

LONG RegEnumKeyA(HKEY, DWORD, LPSTR, DWORD)
{
    return ERROR_NO_MORE_ITEMS;
}

BOOL EnumDisplaySettingsA(LPCSTR, DWORD, DEVMODEA* theMode)
{
    if (theMode != nullptr)
    {
        memset(theMode, 0, sizeof(*theMode));
        theMode->dmSize = sizeof(DEVMODEA);
        theMode->dmPelsWidth = 1920;
        theMode->dmPelsHeight = 1080;
        theMode->dmBitsPerPel = 32;
        theMode->dmDisplayFrequency = 60;
    }
    return TRUE;
}

LONG SetWindowLongW(HWND theWnd, int theIndex, LONG theValue)
{
    return SetWindowLongA(theWnd, theIndex, theValue);
}

BOOL PlaySoundA(LPCSTR theSound, HMODULE, DWORD)
{
    (void)theSound;
    // Silent audio on Android (M1); the game's sound manager is stubbed too.
    return FALSE;
}

int MultiByteToWideChar(UINT theCodePage, DWORD, LPCSTR theMultiByte, int theMultiByteLen,
    LPWSTR theWideChar, int theWideCharLen)
{
    (void)theCodePage;
    if (theMultiByte == nullptr)
    {
        return 0;
    }
    if (theMultiByteLen < 0)
    {
        theMultiByteLen = (int)strlen(theMultiByte) + 1;
    }
    if (theWideCharLen == 0)
    {
        return theMultiByteLen;
    }
    int aWritten = 0;
    for (int i = 0; i < theMultiByteLen && aWritten < theWideCharLen; i++)
    {
        theWideChar[aWritten++] = (WCHAR)(unsigned char)theMultiByte[i];
    }
    return aWritten;
}

int WideCharToMultiByte(UINT theCodePage, DWORD, LPCWSTR theWideChar, int theWideCharLen,
    LPSTR theMultiByte, int theMultiByteLen, LPCSTR, BOOL* theUsedDefaultChar)
{
    (void)theCodePage;
    if (theUsedDefaultChar != nullptr)
    {
        *theUsedDefaultChar = FALSE;
    }
    if (theWideChar == nullptr)
    {
        return 0;
    }
    if (theWideCharLen < 0)
    {
        theWideCharLen = (int)wcslen(theWideChar) + 1;
    }
    if (theMultiByteLen == 0)
    {
        return theWideCharLen;
    }
    int aWritten = 0;
    for (int i = 0; i < theWideCharLen && aWritten < theMultiByteLen; i++)
    {
        theMultiByte[aWritten++] = (char)(theWideChar[i] & 0xFF);
    }
    return aWritten;
}

INT_PTR DialogBoxIndirectParamA(HINSTANCE, LPDLGTEMPLATE, HWND, DLGPROC, LPARAM)
{
    // No Win32 dialogs on Android; the framework draws its own widget UI.  This
    // only backs a debug demo-marker dialog on Windows.
    return -1;
}

} // extern "C"

// SexyAppFramework's sexyfopen() on Android: the framework concatenates
// Windows-style paths ("<appdata>userdata\game1_70.dat"), so normalise the
// separators before handing the path to the C runtime.  Declared in Common.h.
FILE* AndroidSexyFopen(const char* thePath, const char* theMode)
{
    if (thePath == nullptr || theMode == nullptr)
    {
        return nullptr;
    }
    return fopen(AndroidPosixPath(thePath).c_str(), theMode);
}
