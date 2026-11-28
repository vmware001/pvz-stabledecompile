// Portable (silent) audio + BASS + PortAudio replacement for Android M1.
//
// The Windows build uses BASS (BassLoader.cpp / BassMusicInterface.cpp) and
// PortAudio (microphone mini-games).  Neither library exists in the Android APK,
// so M1 ships:
//   * a BASS_INSTANCE whose function pointers are safe no-ops (Music.cpp keeps
//     compiling and never dereferences a null pointer),
//   * a BassMusicInterface stub whose music map is real (Music.cpp casts to it)
//     but every playback call is a no-op,
//   * a silent SoundManager (the framework still creates one),
//   * PortAudio entry points that fail cleanly (LawnApp::TryToInitializePA returns
//     false, which only disables the microphone mini-game).
// M3.5 replaces this file with SDL3 audio (see ANDROID-PORT-M0M1.md).
#include <cstring>

#include "../../BassLoader.h"
#include "../../BassMusicInterface.h"
#include "../../MusicInterface.h"
#include "../../SoundManager.h"
#include "../../SoundInstance.h"

extern "C" {
#include <portaudio.h>
}

using namespace Sexy;

// ---------------------------------------------------------------------------
// BASS_INSTANCE: every entry point is a harmless stub.
// ---------------------------------------------------------------------------
#define BASS_STUB(ret, name, args, value) \
    static ret WINAPI Stub_##name args { (void)0; return value; }

static DWORD WINAPI Stub_GetVersion() { return 0; }
static BOOL WINAPI Stub_Init(int, DWORD, DWORD, HWND, GUID*) { return FALSE; }
static void WINAPI Stub_NoArg() {}
static BOOL WINAPI Stub_False() { return FALSE; }
static BOOL WINAPI Stub_True() { return TRUE; }
static BOOL WINAPI Stub_Volume(DWORD) { return TRUE; }
static BOOL WINAPI Stub_GetInfo(BASS_INFO* theInfo) { if (theInfo) memset(theInfo, 0, sizeof(*theInfo)); return TRUE; }
static DWORD WINAPI Stub_Config(DWORD, DWORD) { return 0; }
static DWORD WINAPI Stub_GetConfig(DWORD) { return 0; }
static BOOL WINAPI Stub_ChannelHandle(DWORD) { return FALSE; }
static BOOL WINAPI Stub_ChannelPlay(DWORD, BOOL) { return FALSE; }
static BOOL WINAPI Stub_ChannelSetAttr(DWORD, DWORD, float) { return FALSE; }
static BOOL WINAPI Stub_ChannelGetAttr(DWORD, DWORD, float* theValue)
{
    if (theValue != nullptr)
    {
        *theValue = 0.0f;
    }
    return FALSE;
}
static BOOL WINAPI Stub_ChannelSetPos(DWORD, QWORD, DWORD) { return FALSE; }
static QWORD WINAPI Stub_ChannelGetPos(DWORD, DWORD) { return 0; }
static DWORD WINAPI Stub_ChannelFlags(DWORD, DWORD, DWORD) { return 0; }
static DWORD WINAPI Stub_ChannelIsActive(DWORD) { return 0; }
static BOOL WINAPI Stub_ChannelSlide(DWORD, DWORD, float, DWORD) { return FALSE; }
static DWORD WINAPI Stub_ChannelIsSliding(DWORD, DWORD) { return 0; }
static DWORD WINAPI Stub_ChannelGetLevel(DWORD) { return 0; }
static HFX WINAPI Stub_SetFX(DWORD, DWORD, int) { return 0; }
static BOOL WINAPI Stub_RemoveFX(DWORD, HFX) { return FALSE; }
static QWORD WINAPI Stub_GetLength(DWORD, DWORD) { return 0; }
static DWORD WINAPI Stub_GetData(DWORD, void*, DWORD) { return 0; }
static HSYNC WINAPI Stub_SetSync(DWORD, DWORD, QWORD, SYNCPROC*, void*) { return 0; }
static BOOL WINAPI Stub_RemoveSync(DWORD, HSYNC) { return FALSE; }
static HMUSIC WINAPI Stub_MusicLoad(DWORD, const void*, QWORD, DWORD, DWORD, DWORD) { return 0; }
static BOOL WINAPI Stub_MusicFree(HMUSIC) { return FALSE; }
static HSTREAM WINAPI Stub_StreamCreateFile(BOOL, const void*, QWORD, QWORD, DWORD) { return 0; }
static BOOL WINAPI Stub_StreamFree(HSTREAM) { return FALSE; }
static BOOL WINAPI Stub_FXSetParameters(HFX, const void*) { return FALSE; }
static BOOL WINAPI Stub_FXGetParameters(HFX, void*) { return FALSE; }
static HPLUGIN WINAPI Stub_PluginLoad(char*, DWORD) { return 0; }
static HSAMPLE WINAPI Stub_SampleLoad(BOOL, const void*, QWORD, DWORD, DWORD, DWORD) { return 0; }
static BOOL WINAPI Stub_SampleFree(HSAMPLE) { return FALSE; }
static BOOL WINAPI Stub_SampleSetInfo(HSAMPLE, BASS_SAMPLE*) { return FALSE; }
static BOOL WINAPI Stub_SampleGetInfo(HSAMPLE, BASS_SAMPLE*) { return FALSE; }
static DWORD WINAPI Stub_SampleGetChannel(HSAMPLE, DWORD) { return 0; }
static BOOL WINAPI Stub_SampleStop(HSAMPLE) { return FALSE; }
static int WINAPI Stub_ErrorGetCode() { return 0; }

namespace Sexy
{
BASS_INSTANCE* gBass = nullptr;

BASS_INSTANCE::BASS_INSTANCE(const char* dllName)
{
    (void)dllName;
    mModule = nullptr;
    mVersion2 = false;

    BASS_GetVersion = Stub_GetVersion;
    BASS_Init = Stub_Init;
    BASS_Free = Stub_NoArg;
    BASS_Stop = Stub_False;
    BASS_Start = Stub_False;
    BASS_SetVolume = Stub_Volume;
    BASS_GetVolume = Stub_True;
    BASS_GetInfo = Stub_GetInfo;
    BASS_SetConfig = Stub_Config;
    BASS_GetConfig = Stub_GetConfig;
    BASS_ChannelStop = Stub_ChannelHandle;
    BASS_ChannelPlay = Stub_ChannelPlay;
    BASS_ChannelPause = Stub_ChannelHandle;
    BASS_ChannelSetAttribute = Stub_ChannelSetAttr;
    BASS_ChannelGetAttribute = Stub_ChannelGetAttr;
    BASS_ChannelSetPosition = Stub_ChannelSetPos;
    BASS_ChannelGetPosition = Stub_ChannelGetPos;
    BASS_ChannelFlags = Stub_ChannelFlags;
    BASS_ChannelIsActive = Stub_ChannelIsActive;
    BASS_ChannelSlideAttribute = Stub_ChannelSlide;
    BASS_ChannelIsSliding = Stub_ChannelIsSliding;
    BASS_ChannelGetLevel = Stub_ChannelGetLevel;
    BASS_ChannelSetFX = Stub_SetFX;
    BASS_ChannelRemoveFX = Stub_RemoveFX;
    BASS_ChannelGetLength = Stub_GetLength;
    BASS_ChannelGetData = Stub_GetData;
    BASS_ChannelSetSync = Stub_SetSync;
    BASS_ChannelRemoveSync = Stub_RemoveSync;
    BASS_MusicLoad = Stub_MusicLoad;
    BASS_MusicFree = Stub_MusicFree;
    BASS_StreamCreateFile = Stub_StreamCreateFile;
    BASS_StreamFree = Stub_StreamFree;
    BASS_FXSetParameters = Stub_FXSetParameters;
    BASS_FXGetParameters = Stub_FXGetParameters;
    BASS_PluginLoad = Stub_PluginLoad;
    BASS_SampleLoad = Stub_SampleLoad;
    BASS_SampleFree = Stub_SampleFree;
    BASS_SampleSetInfo = Stub_SampleSetInfo;
    BASS_SampleGetInfo = Stub_SampleGetInfo;
    BASS_SampleGetChannel = Stub_SampleGetChannel;
    BASS_SampleStop = Stub_SampleStop;
    BASS_ErrorGetCode = Stub_ErrorGetCode;
}

BASS_INSTANCE::~BASS_INSTANCE()
{
}

BASS_INSTANCE* BASS_CreateInstance(char* dllName)
{
    return new BASS_INSTANCE(dllName);
}

void BASS_FreeInstance(BASS_INSTANCE* instance)
{
    delete instance;
}

void LoadBassDLL()
{
    if (gBass == nullptr)
    {
        gBass = new BASS_INSTANCE("bass.dll");
    }
}

void FreeBassDLL()
{
    delete gBass;
    gBass = nullptr;
}

// ---------------------------------------------------------------------------
// BassMusicInfo / BassMusicInterface stubs (Music.cpp casts to these types).
// ---------------------------------------------------------------------------
BassMusicInfo::BassMusicInfo()
{
    mHMusic = 0;
    mHStream = 0;
    mVolume = 0.0;
    mVolumeAdd = 0.0;
    mVolumeCap = 1.0;
    mStopOnFade = false;
}

BassMusicInterface::BassMusicInterface(HWND theHWnd)
{
    (void)theHWnd;
    mMaxMusicVolume = 100;
    mMusicLoadFlags = 0;
}

BassMusicInterface::~BassMusicInterface()
{
}

bool BassMusicInterface::LoadMusic(int, const std::string&) { return false; }
void BassMusicInterface::PlayMusic(int, int, bool) {}
void BassMusicInterface::StopMusic(int) {}
void BassMusicInterface::StopAllMusic() {}
void BassMusicInterface::UnloadMusic(int) {}
void BassMusicInterface::UnloadAllMusic() {}
void BassMusicInterface::PauseAllMusic() {}
void BassMusicInterface::ResumeAllMusic() {}
void BassMusicInterface::PauseMusic(int) {}
void BassMusicInterface::ResumeMusic(int) {}
void BassMusicInterface::FadeIn(int, int, double, bool) {}
void BassMusicInterface::FadeOut(int, bool, double) {}
void BassMusicInterface::FadeOutAll(bool, double) {}
void BassMusicInterface::SetSongVolume(int, double) {}
void BassMusicInterface::SetSongMaxVolume(int, double) {}
bool BassMusicInterface::IsPlaying(int) { return false; }
void BassMusicInterface::SetVolume(double) {}
void BassMusicInterface::SetMusicAmplify(int, double) {}
void BassMusicInterface::Update() {}

int BassMusicInterface::GetMusicOrder(int)
{
    return 0;
}
} // namespace Sexy

// ---------------------------------------------------------------------------
// Silent SoundManager (the framework always creates one).
// ---------------------------------------------------------------------------
namespace
{
class AndroidSoundManager : public SoundManager
{
public:
    int mNumSounds = 0;

    AndroidSoundManager() {}
    virtual ~AndroidSoundManager() {}

    virtual bool Initialized() { return true; }

    // Pretend every sound loads: ResourceManager::LoadSound treats failure as a
    // fatal resource error, and the game has no audio device on this milestone.
    virtual bool LoadSound(unsigned int, const std::string&)
    {
        mNumSounds++;
        return true;
    }

    virtual int LoadSound(const std::string&)
    {
        return mNumSounds++;
    }

    virtual void ReleaseSound(unsigned int) {}
    virtual void SetVolume(double) {}
    virtual bool SetBaseVolume(unsigned int, double) { return true; }
    virtual bool SetBasePan(unsigned int, int) { return true; }

    // TodFoley checks for nullptr and simply skips playback.
    virtual SoundInstance* GetSoundInstance(unsigned int) { return nullptr; }

    virtual void ReleaseSounds() {}
    virtual void ReleaseChannels() {}
    virtual double GetMasterVolume() { return 0.0; }
    virtual void SetMasterVolume(double) {}
    virtual void Flush() {}
    virtual void SetCooperativeWindow(HWND, bool) {}
    virtual void StopAllSounds() {}
    virtual int GetFreeSoundId() { return mNumSounds; }
    virtual int GetNumSounds() { return mNumSounds; }
};
} // namespace

namespace Sexy
{
SoundManager* AndroidCreateSoundManager()
{
    return new AndroidSoundManager();
}
} // namespace Sexy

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
