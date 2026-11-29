// Small Android-only debug helpers used by the M1/M2 port.
//
// There is no F10 key on a phone, so the framework's built-in screenshot key is
// unreachable.  Instead the game polls for a `screenshot.request` file in the
// current directory (the app data dir on Android): create it (adb push/touch),
// the next rendered frame is written to `screenshot_<n>.bmp` next to it.
//
// The same unit also carries the lightweight performance counters used by the
// Android performance work (see ANDROID-PORT-UI-PERF.md):
//  * frame/present rate and frame time,
//  * update / draw / present stage breakdown,
//  * board update / board draw sub-totals,
//  * a one-time dump of the real rendering path (backend, vsync, sizes).
// The counters are updated from the normal game loop and a summary line is
// printed to logcat (tag "PvzAndroid") once per second, so `adb logcat -s
// PvzAndroid` is enough to measure a device without any debugger attached.
#pragma once

struct SDL_Renderer;
struct SDL_Window;

namespace AndroidDebug
{
// Called once per frame from LawnApp::Redraw() after ImGui has been rendered and
// before SDL_RenderPresent().  Does nothing unless screenshot.request exists.
void MaybeSaveScreenshot(SDL_Renderer* theRenderer);

// Logs the toolkit-overlay visibility (default must be hidden) once at startup.
void LogToolkitOverlayState();

// One-time dump of the real video path (renderer backend, vsync state, window
// / output sizes, letterbox rect).  Called from LawnApp::MakeWindow().
void LogVideoInfo(SDL_Renderer* theRenderer, SDL_Window* theWindow, int theLogicalWidth, int theLogicalHeight);

// ---- performance counters (Android only) -----------------------------------
// All durations are milliseconds.  PerfAdd* may be called from the game loop.
void PerfAddUpdate(double theMs);       // LawnApp::UpdateAppStep
void PerfAddDraw(double theMs);         // LawnApp::DrawDirtyStuff
void PerfAddPresent(double theMs);      // LawnApp::Redraw (render + present)
void PerfAddBoardUpdate(double theMs);  // Board::Update
void PerfAddBoardDraw(double theMs);    // Board::Draw
// FixPixelsOnAlphaEdgeForBlending ("sanding"): CPU image post-processing that
// must only happen once per image, so any recurring cost here is a bug.
// theReason: 1=TodSandImageIfNeeded 2=Reanimator mSanded 3=FilterEffectCreateImage
// 4=ReanimAtlas.
void PerfAddSanding(double theMs, long long thePixels, int theWidth, int theHeight, const char* thePath, int theReason);

// Call once per presented frame (end of LawnApp::Redraw).  Aggregates one
// second of samples and prints the "PVZPERF ..." line to logcat.
void PerfFramePresented();

// Snapshot of the last completed one-second window, for the in-game panel.
// Any pointer may be null.
struct PerfSnapshot
{
	int		mFPS;
	double	mFrameMs;
	double	mUpdateMs;
	double	mDrawMs;
	double	mPresentMs;
	double	mBoardUpdateMs;
	double	mBoardDrawMs;
};
void PerfGetSnapshot(PerfSnapshot* theOut);

} // namespace AndroidDebug
