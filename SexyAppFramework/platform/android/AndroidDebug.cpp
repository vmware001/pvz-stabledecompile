// Android-only debugging aids (framebuffer screenshots and overlay state logs).
#include "AndroidDebug.h"

#include <cstdio>
#include <cstring>
#include <unistd.h>

#include <SDL3/SDL.h>
#include <android/log.h>

#include "../../ToolkitOverlay.h"

#define PVZ_LOG_TAG "PvzAndroid"
#define PVZ_LOGI(...) __android_log_print(ANDROID_LOG_INFO, PVZ_LOG_TAG, __VA_ARGS__)

namespace AndroidDebug
{

void MaybeSaveScreenshot(SDL_Renderer* theRenderer)
{
    static int sCounter = 0;
    if (theRenderer == nullptr || access("screenshot.request", F_OK) != 0)
    {
        return;
    }

    SDL_Surface* aSurface = SDL_RenderReadPixels(theRenderer, nullptr);
    if (aSurface == nullptr)
    {
        PVZ_LOGI("screenshot failed: %s", SDL_GetError());
        unlink("screenshot.request");
        return;
    }

    char aName[64];
    snprintf(aName, sizeof(aName), "screenshot_%d.bmp", sCounter++);
    if (SDL_SaveBMP(aSurface, aName))
    {
        PVZ_LOGI("screenshot saved: %s (%dx%d)", aName, aSurface->w, aSurface->h);
    }
    else
    {
        PVZ_LOGI("screenshot save failed: %s", SDL_GetError());
    }
    SDL_DestroySurface(aSurface);
    unlink("screenshot.request");
}

void LogToolkitOverlayState()
{
#if _HAS_TOOLKIT_OVERLAY
    PVZ_LOGI("toolkit overlay visible at startup: %s", PvzToolkitOverlay::IsVisible() ? "YES" : "no");
#endif
}

} // namespace AndroidDebug
