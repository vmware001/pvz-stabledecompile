// Force-included for every Android translation unit of the game (PVZ_ANDROID_M1=ON).
//
// Provides the Win32 compatibility surface declared in win_compat/ plus the
// handful of platform macros the game sources expect on Windows.
#pragma once

#if defined(__ANDROID__)

#include "win_compat/android_win32.h"

// The game sources were written against MSVC + <windows.h>, which expose
// min()/max() as *macros*.  Pre-include the standard headers that would
// otherwise be broken by those macros, then define them (the game never calls
// std::min / std::max, only emplacements such as std::numeric_limits<T>::max()).
#ifdef __cplusplus
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <limits>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <set>
#include <sstream>
#include <stack>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#endif // __cplusplus

// The game sources are written for the ANSI Windows build.
#ifndef UNICODE
#ifndef _UNICODE
#define UNICODE_NOT_DEFINED
#endif
#endif

#endif // __ANDROID__
