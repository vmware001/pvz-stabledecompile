// PortAudio replacement for Android (M1).
//
// PortAudio is only used by the microphone mini-games (LawnApp::TryToInitializePA).
// No PortAudio build exists for the Android APK, so every entry point fails
// cleanly and the microphone mini-game simply reports "no device".
//
// The real audio backends live in:
//   * AndroidAudio.cpp  - SDL3_mixer engine + SoundManager (SFX),
//   * AndroidBass.cpp   - BASS-compatible music engine (MO3 via libopenmpt,
//                         OGG via SDL3_mixer).

extern "C" {
#include <portaudio.h>
}

// ---------------------------------------------------------------------------
// PortAudio: only used for the microphone mini-games; report "no device".
// ---------------------------------------------------------------------------
extern "C" {

PaError Pa_Initialize(void)
{
    return paNotInitialized;
}

PaError Pa_Terminate(void)
{
    return paNotInitialized;
}

PaError Pa_OpenDefaultStream(PaStream** stream, int, int, PaSampleFormat, double, unsigned long,
    PaStreamCallback*, void*)
{
    if (stream != nullptr)
    {
        *stream = nullptr;
    }
    return paDeviceUnavailable;
}

PaError Pa_CloseStream(PaStream*)
{
    return paBadStreamPtr;
}

PaError Pa_StartStream(PaStream*)
{
    return paBadStreamPtr;
}

PaError Pa_StopStream(PaStream*)
{
    return paBadStreamPtr;
}

const char* Pa_GetErrorText(PaError theError)
{
    (void)theError;
    return "PortAudio is not available on Android";
}

} // extern "C"
