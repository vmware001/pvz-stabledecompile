// Small Android-only debug helpers used by the M1/M2 port.
//
// There is no F10 key on a phone, so the framework's built-in screenshot key is
// unreachable.  Instead the game polls for a `screenshot.request` file in the
// current directory (the app data dir on Android): create it (adb push/touch),
// the next rendered frame is written to `screenshot_<n>.bmp` next to it.
#pragma once

struct SDL_Renderer;

namespace AndroidDebug
{
// Called once per frame from LawnApp::Redraw() after ImGui has been rendered and
// before SDL_RenderPresent().  Does nothing unless screenshot.request exists.
void MaybeSaveScreenshot(SDL_Renderer* theRenderer);

// Logs the toolkit-overlay visibility (default must be hidden) once at startup.
void LogToolkitOverlayState();
} // namespace AndroidDebug
