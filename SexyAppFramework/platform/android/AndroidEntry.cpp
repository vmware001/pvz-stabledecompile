/*
 * Android entry point for the PvZ GOTY mod.
 *
 * M0 scope: prove that the NDK/Gradle/vcpkg/SDL3 toolchain produces a working
 * libmain.so on both x86_64 (MuMu) and arm64-v8a (real devices).
 *
 * M1 extends this file into the real game entry: it will create the SDL3
 * window/renderer, initialise the SexyAppFramework/LawnApp and enter the game
 * loop.  The Windows entry stays in ../../main.cpp (WinMain) and is not
 * compiled for Android.
 */

#include <cstdio>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <android/log.h>

#define PVZ_LOG_TAG "PvZAndroid"
#define PVZ_LOGI(...) __android_log_print(ANDROID_LOG_INFO, PVZ_LOG_TAG, __VA_ARGS__)

namespace
{
struct SmokeState
{
    int mFrame = 0;
    Uint64 mStartTicks = 0;
    int mTouchCount = 0;
};
} // namespace

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;

    PVZ_LOGI("=== PvZ GOTY Android entry (M0 smoke) ===");
    PVZ_LOGI("SDL version: %d.%d.%d (compiled), %d.%d.%d (linked)",
        SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION,
        SDL_GetVersion() / 1000000, (SDL_GetVersion() / 1000) % 1000, SDL_GetVersion() % 1000);
    PVZ_LOGI("CPU cores: %d  RAM: %d MB  pointer: %d-bit",
        SDL_GetNumLogicalCPUCores(), SDL_GetSystemRAM(), static_cast<int>(sizeof(void*) * 8));
    PVZ_LOGI("Base path: %s", SDL_GetBasePath() ? SDL_GetBasePath() : "(null)");
    PVZ_LOGI("Pref path: %s", SDL_GetPrefPath("vmware001", "pvzgodyt"));

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        PVZ_LOGI("SDL_Init(VIDEO) FAILED: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* aWindow = SDL_CreateWindow("PvZ GOTY", 800, 600, SDL_WINDOW_RESIZABLE);
    if (aWindow == nullptr)
    {
        PVZ_LOGI("SDL_CreateWindow FAILED: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetWindowFullscreen(aWindow, true);

    SDL_Renderer* aRenderer = SDL_CreateRenderer(aWindow, nullptr);
    if (aRenderer == nullptr)
    {
        PVZ_LOGI("SDL_CreateRenderer FAILED: %s", SDL_GetError());
        SDL_DestroyWindow(aWindow);
        SDL_Quit();
        return 1;
    }

    PVZ_LOGI("Renderer: %s", SDL_GetRendererName(aRenderer));
    int aW = 0, aH = 0;
    SDL_GetRenderOutputSize(aRenderer, &aW, &aH);
    PVZ_LOGI("Render output size: %dx%d", aW, aH);

    SmokeState aState;
    aState.mStartTicks = SDL_GetTicks();
    bool aRunning = true;
    while (aRunning)
    {
        SDL_Event anEvent;
        while (SDL_PollEvent(&anEvent))
        {
            switch (anEvent.type)
            {
            case SDL_EVENT_QUIT:
                aRunning = false;
                break;
            case SDL_EVENT_KEY_DOWN:
                if (anEvent.key.key == SDLK_AC_BACK || anEvent.key.key == SDLK_ESCAPE)
                {
                    aRunning = false;
                }
                break;
            case SDL_EVENT_FINGER_DOWN:
                aState.mTouchCount++;
                PVZ_LOGI("touch down at %.0f,%.0f (total %d)",
                    anEvent.tfinger.x * aW, anEvent.tfinger.y * aH, aState.mTouchCount);
                break;
            default:
                break;
            }
        }

        const Uint64 aElapsed = SDL_GetTicks() - aState.mStartTicks;
        const float aPhase = static_cast<float>(aElapsed % 3000) / 3000.0f;
        SDL_SetRenderDrawColor(aRenderer,
            static_cast<Uint8>(40 + 120 * aPhase),
            static_cast<Uint8>(120 - 40 * aPhase),
            static_cast<Uint8>(180 - 80 * aPhase),
            255);
        SDL_RenderClear(aRenderer);
        SDL_RenderPresent(aRenderer);

        aState.mFrame++;
        if (aState.mFrame == 1 || aState.mFrame % 300 == 0)
        {
            PVZ_LOGI("M0 smoke loop alive: frame=%d elapsed=%llu ms",
                aState.mFrame, static_cast<unsigned long long>(aElapsed));
        }

        SDL_Delay(16);
    }

    PVZ_LOGI("M0 smoke exiting after %d frames, %d touches",
        aState.mFrame, aState.mTouchCount);
    SDL_DestroyRenderer(aRenderer);
    SDL_DestroyWindow(aWindow);
    SDL_Quit();
    return 0;
}
