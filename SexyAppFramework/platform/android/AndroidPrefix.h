// Force-included for every Android translation unit of the game (PVZ_ANDROID_M1=ON).
//
// Provides the Win32 compatibility surface declared in win_compat/ plus the
// handful of platform macros the game sources expect on Windows.
#pragma once

#if defined(__ANDROID__)

#include "win_compat/android_win32.h"

// The game sources are written for the ANSI Windows build.
#ifndef UNICODE
#ifndef _UNICODE
#define UNICODE_NOT_DEFINED
#endif
#endif

// SSE / intrinsics helpers used by the software rasterizer.
#ifndef _WIN32
#endif

#endif // __ANDROID__
