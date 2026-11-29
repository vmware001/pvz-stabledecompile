// Android-only debugging aids (framebuffer screenshots, overlay state logs and
// the lightweight performance counters).
#include "AndroidDebug.h"

#include <cstdio>
#include <cstring>
#include <unistd.h>

#include <SDL3/SDL.h>
#include <android/log.h>

#include "../../ToolkitOverlay.h"
#include "../../LawnApp.h"

#define PVZ_LOG_TAG "PvzAndroid"
#define PVZ_LOGI(...) __android_log_print(ANDROID_LOG_INFO, PVZ_LOG_TAG, __VA_ARGS__)

namespace AndroidDebug
{

// ---------------------------------------------------------------------------
// Performance counters
//
// Everything is a plain accumulation of SDL performance-counter ticks, sampled
// from the game loop.  No allocations, no locks: the overlay reads the same
// struct on the same thread.
// ---------------------------------------------------------------------------
namespace
{
	double TicksToMs(Uint64 theTicks)
	{
		return (double)theTicks * 1000.0 / (double)SDL_GetPerformanceFrequency();
	}

	struct PerfState
	{
		// current one-second window
		Uint64	mWindowStart;
		int		mFrames;
		Uint64	mLastPresentTicks;
		double	mFrameMsSum;
		double	mUpdateMsSum;
		double	mDrawMsSum;
		double	mPresentMsSum;
		double	mBoardUpdateMsSum;
		double	mBoardDrawMsSum;
		int		mBoardUpdates;
		int		mBoardDraws;
		double	mFrameMsMax;

		// image sanding (FixPixelsOnAlphaEdgeForBlending)
		double	mSandingMsSum;
		long long mSandingPixels;
		int		mSandingCalls;
		double	mSandingMsByReason[5];
		int		mSandingCallsByReason[5];

		// last completed window (what the overlay shows)
		PerfSnapshot mLast;
	};

	PerfState gPerf = {};
	bool gPerfStarted = false;
}

void PerfAddUpdate(double theMs)       { gPerf.mUpdateMsSum += theMs; }
void PerfAddDraw(double theMs)         { gPerf.mDrawMsSum += theMs; }
void PerfAddPresent(double theMs)      { gPerf.mPresentMsSum += theMs; }
void PerfAddBoardUpdate(double theMs)  { gPerf.mBoardUpdateMsSum += theMs; gPerf.mBoardUpdates++; }
void PerfAddBoardDraw(double theMs)    { gPerf.mBoardDrawMsSum += theMs; gPerf.mBoardDraws++; }

void PerfAddSanding(double theMs, long long thePixels, int theWidth, int theHeight, const char* thePath, int theReason)
{
	gPerf.mSandingMsSum += theMs;
	gPerf.mSandingPixels += thePixels;
	gPerf.mSandingCalls++;
	if (theReason >= 0 && theReason < 5)
	{
		gPerf.mSandingMsByReason[theReason] += theMs;
		gPerf.mSandingCallsByReason[theReason]++;
	}
	if (theMs > 20.0)
	{
		PVZ_LOGI("PVZPERF sanding %.1fms %dx%d px=%lld reason=%d path=%s",
			theMs, theWidth, theHeight, thePixels, theReason, thePath != nullptr ? thePath : "");
	}
}

void PerfFramePresented()
{
	Uint64 aNow = SDL_GetPerformanceCounter();
	if (!gPerfStarted)
	{
		gPerfStarted = true;
		gPerf.mWindowStart = aNow;
		gPerf.mLastPresentTicks = aNow;
	}
	else
	{
		double aFrameMs = TicksToMs(aNow - gPerf.mLastPresentTicks);
		gPerf.mFrameMsSum += aFrameMs;
		if (aFrameMs > gPerf.mFrameMsMax)
			gPerf.mFrameMsMax = aFrameMs;
		gPerf.mLastPresentTicks = aNow;
	}
	gPerf.mFrames++;

	double aElapsedMs = TicksToMs(aNow - gPerf.mWindowStart);
	if (aElapsedMs < 1000.0)
		return;

	int aFrames = gPerf.mFrames;
	double aFPS = aFrames > 1 ? (aFrames - 1) * 1000.0 / aElapsedMs : 0.0;
	double aFrameMs = aFrames > 0 ? gPerf.mFrameMsSum / aFrames : 0.0;
	double aUpdateMs = aFrames > 0 ? gPerf.mUpdateMsSum / aFrames : 0.0;
	double aDrawMs = aFrames > 0 ? gPerf.mDrawMsSum / aFrames : 0.0;
	double aPresentMs = aFrames > 0 ? gPerf.mPresentMsSum / aFrames : 0.0;
	double aBoardUpdateMs = gPerf.mBoardUpdates > 0 ? gPerf.mBoardUpdateMsSum / gPerf.mBoardUpdates : 0.0;
	double aBoardDrawMs = gPerf.mBoardDraws > 0 ? gPerf.mBoardDrawMsSum / gPerf.mBoardDraws : 0.0;

	PVZ_LOGI("PVZPERF fps=%.1f frame=%.2fms max=%.2fms update=%.2fms draw=%.2fms present=%.2fms "
		"board_upd=%.2fms(n=%d) board_draw=%.2fms(n=%d) sanding=%.2fms(n=%d,px=%lld) "
		"sand1=%.1f/%d sand2=%.1f/%d sand3=%.1f/%d sand4=%.1f/%d frames=%d",
		aFPS, aFrameMs, gPerf.mFrameMsMax, aUpdateMs, aDrawMs, aPresentMs,
		aBoardUpdateMs, gPerf.mBoardUpdates, aBoardDrawMs, gPerf.mBoardDraws,
		gPerf.mSandingMsSum, gPerf.mSandingCalls, gPerf.mSandingPixels,
		gPerf.mSandingMsByReason[1], gPerf.mSandingCallsByReason[1],
		gPerf.mSandingMsByReason[2], gPerf.mSandingCallsByReason[2],
		gPerf.mSandingMsByReason[3], gPerf.mSandingCallsByReason[3],
		gPerf.mSandingMsByReason[4], gPerf.mSandingCallsByReason[4],
		aFrames);

	gPerf.mLast.mFPS = (int)(aFPS + 0.5);
	gPerf.mLast.mFrameMs = aFrameMs;
	gPerf.mLast.mUpdateMs = aUpdateMs;
	gPerf.mLast.mDrawMs = aDrawMs;
	gPerf.mLast.mPresentMs = aPresentMs;
	gPerf.mLast.mBoardUpdateMs = aBoardUpdateMs;
	gPerf.mLast.mBoardDrawMs = aBoardDrawMs;

	// start a fresh window
	gPerf.mWindowStart = aNow;
	gPerf.mFrames = 0;
	gPerf.mFrameMsSum = 0.0;
	gPerf.mUpdateMsSum = 0.0;
	gPerf.mDrawMsSum = 0.0;
	gPerf.mPresentMsSum = 0.0;
	gPerf.mBoardUpdateMsSum = 0.0;
	gPerf.mBoardDrawMsSum = 0.0;
	gPerf.mBoardUpdates = 0;
	gPerf.mBoardDraws = 0;
	gPerf.mFrameMsMax = 0.0;
	gPerf.mSandingMsSum = 0.0;
	gPerf.mSandingPixels = 0;
	gPerf.mSandingCalls = 0;
	for (int i = 0; i < 5; i++)
	{
		gPerf.mSandingMsByReason[i] = 0.0;
		gPerf.mSandingCallsByReason[i] = 0;
	}
}

void PerfGetSnapshot(PerfSnapshot* theOut)
{
	if (theOut != nullptr)
		*theOut = gPerf.mLast;
}

// ---------------------------------------------------------------------------
// One-time video path dump
// ---------------------------------------------------------------------------
void LogVideoInfo(SDL_Renderer* theRenderer, SDL_Window* theWindow, int theLogicalWidth, int theLogicalHeight)
{
	if (theRenderer == nullptr || theWindow == nullptr)
	{
		PVZ_LOGI("PVZVIDEO renderer/window is null");
		return;
	}

	const char* aName = SDL_GetRendererName(theRenderer);
	int aOutW = 0;
	int aOutH = 0;
	SDL_GetRenderOutputSize(theRenderer, &aOutW, &aOutH);
	int aWinW = 0;
	int aWinH = 0;
	SDL_GetWindowSize(theWindow, &aWinW, &aWinH);
	int aPixW = 0;
	int aPixH = 0;
	SDL_GetWindowSizeInPixels(theWindow, &aPixW, &aPixH);
	float aScale = SDL_GetWindowDisplayScale(theWindow);

	SDL_FRect aLogicalRect = {};
	SDL_GetRenderLogicalPresentationRect(theRenderer, &aLogicalRect);

	int aVsync = 0;
	SDL_GetRenderVSync(theRenderer, &aVsync);

	PVZ_LOGI("PVZVIDEO renderer=%s vsync=%d logical=%dx%d output=%dx%d window=%dx%d pixels=%dx%d "
		"display_scale=%.2f letterbox=(%.0f,%.0f %.0fx%.0f)",
		aName != nullptr ? aName : "(null)", aVsync,
		theLogicalWidth, theLogicalHeight, aOutW, aOutH, aWinW, aWinH, aPixW, aPixH,
		aScale, aLogicalRect.x, aLogicalRect.y, aLogicalRect.w, aLogicalRect.h);
}

// ---------------------------------------------------------------------------
// Framebuffer screenshot + overlay state
// ---------------------------------------------------------------------------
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
