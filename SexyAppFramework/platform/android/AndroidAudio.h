// Android audio backend (M3.5).
//
// One process-wide SDL3_mixer mixer is shared by:
//   * the real SoundManager (SFX from the pak, decoded from memory), and
//   * the BASS-compatible music engine in AndroidBass.cpp (MO3 decoded with
//     libopenmpt, OGG/MP3 streamed by SDL3_mixer).
//
// The engine is deliberately hidden behind this small interface so the game /
// framework code (Lawn/System/Music.cpp, SexyAppBase) keeps using the original
// Windows-facing APIs (BASS + SoundManager) unchanged.
#pragma once

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

namespace Sexy
{

class SoundManager;

namespace AndroidAudio
{

// Opens the default playback device and creates the process-wide MIX_Mixer.
// Idempotent, thread-safe.  Returns nullptr when no audio device is available
// (the game then simply stays silent; it never fails to boot over audio).
MIX_Mixer* Mixer();
int SampleRate();

// Music bus gain, i.e. BassMusicInterface::SetVolume() ->
// BASS_CONFIG_GVOL_MUSIC / BASS_CONFIG_GVOL_STREAM.  0.0 = silent, 1.0 = full.
void SetMusicGain(double theGain);
double GetMusicGain();

// Called from LawnApp's SDL event loop for SDL_EVENT_WILL_ENTER_BACKGROUND /
// SDL_EVENT_DID_ENTER_FOREGROUND.  Pauses/resumes every mixer track so music
// and SFX stop while the app is in the background and continue where they were.
void Suspend();
void Resume();
bool Suspended();

// logcat line with the "PvzAndroid" tag, e.g. "music: mainmusic.mo3 ...".
void LogInfo(const char* theFormat, ...);

} // namespace AndroidAudio

// Platform replacement for DSoundManager (see AndroidAudio.cpp).
SoundManager* AndroidCreateSoundManager();

} // namespace Sexy
