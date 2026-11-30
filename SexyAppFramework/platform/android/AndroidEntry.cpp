/*
 * Android entry point for the PvZ GOTY mod (M1).
 *
 * Mirrors main.cpp's WinMain: create the LawnApp, point the framework at the
 * app's writable data directory (the paks live there, pushed with adb for M1),
 * run Init()/Start()/Shutdown().
 *
 * The Windows entry (main.cpp) is not part of the Android source list; SDL3's
 * SDL_main machinery invokes the main() below from SDLActivity.
 */

#include <cstdio>
#include <cstring>
#include <string>
#include <unistd.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <android/log.h>

#include "LawnApp.h"
#include "GameConstants.h"
#include "SexyAppFramework/Common.h"
#include "Sexy.TodLib/TodStringFile.h"
#include "AndroidDebug.h"

#define PVZ_LOG_TAG "PvzAndroid"
#define PVZ_LOGI(...) __android_log_print(ANDROID_LOG_INFO, PVZ_LOG_TAG, __VA_ARGS__)
#define PVZ_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, PVZ_LOG_TAG, __VA_ARGS__)

// Implemented by the win_compat platform layer (PortableWin32.cpp).  The
// framework's SHGetFolderPathA/GetModuleFileNameA stubs return this directory.
extern "C" void AndroidSetAppDir(const char* theDir);

// Defined in main.cpp on Windows; the framework references them.
bool (*gAppCloseRequest)();
bool (*gAppHasUsedCheatKeys)();
SexyString (*gGetCurrentLevelName)();

namespace
{
const char* FindGameDataDir()
{
    // MuMu/real device: /sdcard/Android/data/<pkg>/files (PvzActivity creates
    // it and the M1 test flow pushes main.pak/dependency.pak there).
    const char* aExternal = SDL_GetAndroidExternalStoragePath();
    if (aExternal != nullptr && aExternal[0] != 0)
    {
        return aExternal;
    }
    return nullptr;
}

bool AppFileExists(const std::string& thePath)
{
    FILE* aFile = fopen(thePath.c_str(), "rb");
    if (aFile == nullptr)
    {
        return false;
    }
    fclose(aFile);
    return true;
}
} // namespace

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;

    PVZ_LOGI("=== PvZ GOTY Android M1 entry ===");
    PVZ_LOGI("SDL %d.%d.%d", SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION);
    PVZ_LOGI("sizeof(void*)=%d", (int)sizeof(void*));

    // PvZ is a landscape-only game.  Without this hint SDL's Android window
    // creation calls setRequestedOrientation(FULL_USER) (it treats the window
    // as resizable), which follows the device/user rotation lock: on a phone
    // held upright with auto-rotate on, the game opened in PORTRAIT and was
    // squeezed between huge top/bottom black bars.  Asking for both landscape
    // directions makes SDL request USER_LANDSCAPE instead, so the activity
    // switches to landscape on its own (no adb/system settings involved) and
    // the launcher rotates back to portrait after the game exits.
    // Must be set before SDL_Init/SDL_CreateWindow reads it (AndroidEntry runs
    // before LawnApp::Init(), which creates the window in MakeWindow()).
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");

    const char* aDataDir = FindGameDataDir();
    if (aDataDir == nullptr)
    {
        // Very old Android: fall back to the app-private path.
        static std::string aFallback = "/data/data/io.github.vmware001.pvzgodyt/files";
        aDataDir = aFallback.c_str();
    }
    PVZ_LOGI("Data dir: %s", aDataDir);

    // The framework uses relative paths everywhere (pak files, properties,
    // userdata); run from the data directory.
    if (chdir(aDataDir) != 0)
    {
        PVZ_LOGE("chdir(%s) failed: %s", aDataDir, strerror(errno));
    }
    AndroidSetAppDir(aDataDir);

    // Saves/config live in "<data dir>/userdata/" (see SetAppDataFolder()'s
    // Android branch in SexyAppFramework/Common.cpp).  The Windows framework
    // normally gets this from SHGetFolderPathA(), which never runs on Android
    // because shell32.dll cannot be loaded.
    Sexy::SetAppDataFolder(aDataDir);
    PVZ_LOGI("app data dir: %s", Sexy::GetAppDataFolder().c_str());

    {
        char aCwd[1024] = {0};
        if (getcwd(aCwd, sizeof(aCwd)) != nullptr)
        {
            PVZ_LOGI("cwd: %s", aCwd);
        }
    }
    PVZ_LOGI("main.pak present: %s", AppFileExists("main.pak") ? "yes" : "NO");
    PVZ_LOGI("dependency.pak present: %s", AppFileExists("dependency.pak") ? "yes" : "NO");
    PVZ_LOGI("pvz_args.txt present: %s", AppFileExists("pvz_args.txt") ? "yes" : "no");
    PVZ_LOGI("pvz_args_intent.txt present: %s", AppFileExists("pvz_args_intent.txt") ? "yes" : "no");

    gAppCloseRequest = LawnGetCloseRequest;
    gAppHasUsedCheatKeys = LawnHasUsedCheatKeys;
    gGetCurrentLevelName = LawnGetCurrentLevelName;

    TodStringListSetColors(gLawnStringFormats, gLawnStringFormatCount);

    PVZ_LOGI("creating LawnApp");
    gLawnApp = new LawnApp();
    // Android: the in-game toolkit defaults "自动收集" (auto collect sun/coins)
    // to ON.  It is only set once at process start, so switching it off in the
    // panel keeps it off; the Windows/PC toolkit startup is not touched.
    gPvzToolkitBridge.flags |= TK_CHEAT_AUTO_COLLECT;
    PVZ_LOGI("toolkit: TK_CHEAT_AUTO_COLLECT default ON (flags=0x%08x)", gPvzToolkitBridge.flags);
    // M3.5: real audio (SDL3_mixer sound manager + BASS-compatible libopenmpt
    // music engine).  Keep mWantFMod false so the Windows FMod backend is not
    // selected; AndroidCreateSoundManager/patform audio handle the rest.
    gLawnApp->mNoSoundNeeded = false;
    gLawnApp->mWantFMod = false;
    gLawnApp->mChangeDirTo = _S(".");
    AndroidDebug::LogToolkitOverlayState();
    PVZ_LOGI("LawnApp::Init()");
    gLawnApp->Init();
    PVZ_LOGI("LawnApp::Start()");
    gLawnApp->Start();
    PVZ_LOGI("LawnApp::Shutdown()");
    gLawnApp->Shutdown();
    delete gLawnApp;
    gLawnApp = nullptr;

    PVZ_LOGI("=== PvZ GOTY Android M1 exit ===");
    return 0;
}
