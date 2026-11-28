// Android audio backend (M3.5): shared SDL3_mixer engine + real SoundManager.
//
// The mixer is created once (lazily) and shared with the BASS-compatible music
// engine in AndroidBass.cpp.  Sound effects are loaded straight from the pak
// (or the deployed loose files) into memory and decoded by SDL3_mixer; there is
// no Windows-style "cached wav" write-to-disk path.
#include "AndroidAudio.h"

#include <android/log.h>

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "../../SoundInstance.h"
#include "../../SoundManager.h"
#include "../../../PakLib/PakInterface.h"

namespace Sexy
{

namespace
{

// ---------------------------------------------------------------------------
// Engine: one mixer for the whole process.
// ---------------------------------------------------------------------------
std::mutex gEngineMutex;
MIX_Mixer* gMixer = nullptr;
bool gMixerAttempted = false;
int gSampleRate = 44100;
double gMusicGain = 1.0;
bool gSuspended = false;

#ifdef __ANDROID__
#define PVZ_AUDIO_TAG "PvzAndroid"
#else
#define PVZ_AUDIO_TAG "PvzAudio"
#endif

} // namespace

namespace AndroidAudio
{

void LogInfo(const char* theFormat, ...)
{
    va_list aArgs;
    va_start(aArgs, theFormat);
    __android_log_vprint(ANDROID_LOG_INFO, PVZ_AUDIO_TAG, theFormat, aArgs);
    va_end(aArgs);
}

MIX_Mixer* Mixer()
{
    std::lock_guard<std::mutex> aLock(gEngineMutex);
    if (gMixer != nullptr || gMixerAttempted)
        return gMixer;

    gMixerAttempted = true;

    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0 && !SDL_InitSubSystem(SDL_INIT_AUDIO))
    {
        LogInfo("audio: SDL_InitSubSystem(AUDIO) failed: %s", SDL_GetError());
        return nullptr;
    }
    if (!MIX_Init())
    {
        LogInfo("audio: MIX_Init failed: %s", SDL_GetError());
        return nullptr;
    }

    SDL_AudioSpec aSpec = { SDL_AUDIO_F32, 2, 44100 };
    gMixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &aSpec);
    if (gMixer == nullptr)
    {
        LogInfo("audio: MIX_CreateMixerDevice failed: %s", SDL_GetError());
        MIX_Quit();
        return nullptr;
    }

    SDL_AudioSpec aGot = {};
    if (MIX_GetMixerFormat(gMixer, &aGot) && aGot.freq > 0)
        gSampleRate = aGot.freq;

    LogInfo("audio: mixer open, %d Hz, %d channel(s), %d decoder(s)",
        gSampleRate, aGot.channels > 0 ? aGot.channels : 2, MIX_GetNumAudioDecoders());
    for (int i = 0; i < MIX_GetNumAudioDecoders(); i++)
    {
        const char* aName = MIX_GetAudioDecoder(i);
        if (aName != nullptr)
            LogInfo("audio: decoder[%d] = %s", i, aName);
    }
    return gMixer;
}

int SampleRate()
{
    Mixer();
    return gSampleRate;
}

void SetMusicGain(double theGain)
{
    if (theGain < 0.0) theGain = 0.0;
    if (theGain > 1.0) theGain = 1.0;
    gMusicGain = theGain;
}

double GetMusicGain()
{
    return gMusicGain;
}

void Suspend()
{
    MIX_Mixer* aMixer = Mixer();
    if (aMixer == nullptr)
        return;

    std::lock_guard<std::mutex> aLock(gEngineMutex);
    if (gSuspended)
        return;

    gSuspended = true;
    MIX_PauseAllTracks(aMixer);
    LogInfo("audio: suspended (app in background)");
}

void Resume()
{
    MIX_Mixer* aMixer = Mixer();
    if (aMixer == nullptr)
        return;

    std::lock_guard<std::mutex> aLock(gEngineMutex);
    if (!gSuspended)
        return;

    gSuspended = false;
    MIX_ResumeAllTracks(aMixer);
    LogInfo("audio: resumed (app in foreground)");
}

bool Suspended()
{
    std::lock_guard<std::mutex> aLock(gEngineMutex);
    return gSuspended;
}

} // namespace AndroidAudio

namespace
{

// ---------------------------------------------------------------------------
// Helpers.
// ---------------------------------------------------------------------------
bool ReadResourceFile(const std::string& theFileName, std::vector<uint8_t>& theData)
{
    PFILE* aFile = p_fopen(theFileName.c_str(), "rb");
    if (aFile == nullptr)
        return false;

    p_fseek(aFile, 0, SEEK_END);
    long aSize = p_ftell(aFile);
    p_fseek(aFile, 0, SEEK_SET);
    if (aSize <= 0)
    {
        p_fclose(aFile);
        return false;
    }

    theData.resize(static_cast<size_t>(aSize));
    size_t aRead = p_fread(theData.data(), 1, static_cast<size_t>(aSize), aFile);
    p_fclose(aFile);
    return aRead == static_cast<size_t>(aSize);
}

class AndroidSoundManager;

// ---------------------------------------------------------------------------
// SoundInstance over one MIX_Track.
// ---------------------------------------------------------------------------
class AndroidSoundInstance : public SoundInstance
{
public:
    AndroidSoundManager* mManager = nullptr;
    MIX_Audio* mAudio = nullptr;
    MIX_Track* mTrack = nullptr;
    bool mReleased = false;
    bool mAutoRelease = false;
    bool mHasPlayed = false;
    double mBaseVolume = 1.0;
    double mVolume = 1.0;
    int mBasePan = 0;
    int mPan = 0;
    float mPitch = 1.0f;

    AndroidSoundInstance(AndroidSoundManager* theManager, MIX_Audio* theAudio);
    ~AndroidSoundInstance() override;

    void RehupVolume();
    void RehupPan();

    void Release() override;
    void SetBaseVolume(double theBaseVolume) override;
    void SetBasePan(int theBasePan) override;
    void AdjustPitch(double theNumSteps) override;
    void SetVolume(double theVolume) override;
    void SetPan(int thePosition) override;
    bool Play(bool looping, bool autoRelease) override;
    void Stop() override;
    bool IsPlaying() override;
    bool IsReleased() override;
    double GetVolume() override;
};

// ---------------------------------------------------------------------------
// Real SoundManager: SFX decoded straight from the pak data in memory.
// ---------------------------------------------------------------------------
class AndroidSoundManager : public SoundManager
{
public:
    MIX_Mixer* mMixer = nullptr;
    MIX_Audio* mSourceSounds[MAX_SOURCE_SOUNDS] = {};
    std::string mSourceFileNames[MAX_SOURCE_SOUNDS];
    double mBaseVolumes[MAX_SOURCE_SOUNDS] = {};
    int mBasePans[MAX_SOURCE_SOUNDS] = {};
    std::unique_ptr<AndroidSoundInstance> mPlayingSounds[MAX_CHANNELS];
    double mMasterVolume = 1.0;
    uint64_t mLastReleaseTick = 0;
    int mFailedSounds = 0;

    AndroidSoundManager();
    ~AndroidSoundManager() override;

    int FindFreeChannel();
    void ReleaseFreeChannels();
    bool DecodeSound(unsigned int theSfxID, const std::string& theFileName);

    bool Initialized() override;
    bool LoadSound(unsigned int theSfxID, const std::string& theFilename) override;
    int LoadSound(const std::string& theFilename) override;
    void ReleaseSound(unsigned int theSfxID) override;
    void SetVolume(double theVolume) override;
    bool SetBaseVolume(unsigned int theSfxID, double theBaseVolume) override;
    bool SetBasePan(unsigned int theSfxID, int theBasePan) override;
    SoundInstance* GetSoundInstance(unsigned int theSfxID) override;
    void ReleaseSounds() override;
    void ReleaseChannels() override;
    double GetMasterVolume() override;
    void SetMasterVolume(double theVolume) override;
    void Flush() override;
    void SetCooperativeWindow(HWND theHWnd, bool isWindowed) override;
    void StopAllSounds() override;
    int GetFreeSoundId() override;
    int GetNumSounds() override;
};

// --- AndroidSoundInstance --------------------------------------------------

AndroidSoundInstance::AndroidSoundInstance(AndroidSoundManager* theManager, MIX_Audio* theAudio)
    : mManager(theManager), mAudio(theAudio)
{
    mTrack = MIX_CreateTrack(theManager->mMixer);
}

AndroidSoundInstance::~AndroidSoundInstance()
{
    if (mTrack != nullptr)
        MIX_DestroyTrack(mTrack);
}

void AndroidSoundInstance::RehupVolume()
{
    if (mTrack == nullptr || mManager == nullptr)
        return;
    MIX_SetTrackGain(mTrack, static_cast<float>(mBaseVolume * mVolume * mManager->mMasterVolume));
}

void AndroidSoundInstance::RehupPan()
{
    // Panning is not exposed by the current SDL3_mixer track API; the game
    // barely uses it (only resource-level <Sound pan=".."> entries) so it is
    // accepted and ignored rather than faked.
}

void AndroidSoundInstance::Release()
{
    Stop();
    mReleased = true;
}

void AndroidSoundInstance::SetBaseVolume(double theBaseVolume)
{
    mBaseVolume = theBaseVolume;
    RehupVolume();
}

void AndroidSoundInstance::SetBasePan(int theBasePan)
{
    mBasePan = theBasePan;
    RehupPan();
}

void AndroidSoundInstance::AdjustPitch(double theNumSteps)
{
    mPitch = static_cast<float>(pow(1.0594630943592952645618252949463, theNumSteps));
    if (mTrack != nullptr)
        MIX_SetTrackFrequencyRatio(mTrack, mPitch);
}

void AndroidSoundInstance::SetVolume(double theVolume)
{
    mVolume = theVolume;
    RehupVolume();
}

void AndroidSoundInstance::SetPan(int thePosition)
{
    mPan = thePosition;
    RehupPan();
}

bool AndroidSoundInstance::Play(bool looping, bool autoRelease)
{
    Stop();

    mHasPlayed = true;
    mAutoRelease = autoRelease;

    if (mAudio == nullptr || mTrack == nullptr)
        return false;

    if (!MIX_SetTrackAudio(mTrack, mAudio))
        return false;

    RehupVolume();
    MIX_SetTrackFrequencyRatio(mTrack, mPitch);

    SDL_PropertiesID aOptions = SDL_CreateProperties();
    if (aOptions == 0)
        return false;
    SDL_SetNumberProperty(aOptions, MIX_PROP_PLAY_LOOPS_NUMBER, looping ? -1 : 0);
    const bool aPlayed = MIX_PlayTrack(mTrack, aOptions);
    SDL_DestroyProperties(aOptions);

    // Diagnostics for the Android port: the first few SFX starts are logged so
    // that "planting a plant reaches SoundManager" can be verified from logcat.
    static std::atomic<int> sPlayLogCount{ 0 };
    const int aPlayIndex = sPlayLogCount.fetch_add(1);
    if (aPlayIndex < 60)
        AndroidAudio::LogInfo("audio: sfx play #%d%s", aPlayIndex, looping ? " (looping)" : "");

    return aPlayed;
}

void AndroidSoundInstance::Stop()
{
    if (mTrack != nullptr)
        MIX_StopTrack(mTrack, 0);
    mAutoRelease = false;
}

bool AndroidSoundInstance::IsPlaying()
{
    return mAudio != nullptr && mHasPlayed && mTrack != nullptr && MIX_TrackPlaying(mTrack);
}

bool AndroidSoundInstance::IsReleased()
{
    if (!mReleased && mAutoRelease && mHasPlayed && !IsPlaying())
        Release();
    return mReleased;
}

double AndroidSoundInstance::GetVolume()
{
    return mVolume;
}

// --- AndroidSoundManager ---------------------------------------------------

AndroidSoundManager::AndroidSoundManager()
{
    for (int i = 0; i < MAX_SOURCE_SOUNDS; i++)
    {
        mBaseVolumes[i] = 1.0;
        mBasePans[i] = 0;
    }

    mMixer = AndroidAudio::Mixer();
    if (mMixer == nullptr)
    {
        AndroidAudio::LogInfo("audio: no output device, sound effects disabled");
        return;
    }
    AndroidAudio::LogInfo("audio: SoundManager ready");
}

AndroidSoundManager::~AndroidSoundManager()
{
    ReleaseChannels();
    ReleaseSounds();
}

bool AndroidSoundManager::Initialized()
{
    return mMixer != nullptr;
}

bool AndroidSoundManager::DecodeSound(unsigned int theSfxID, const std::string& theFileName)
{
    std::vector<uint8_t> aData;
    if (!ReadResourceFile(theFileName, aData))
        return false;

    // SDL_IOFromConstMem does not own the buffer; predecode=true makes
    // MIX_LoadAudio_IO decode everything before returning, so the vector can be
    // released right away (no cached wav files, no live pak pointer).
    SDL_IOStream* aIO = SDL_IOFromConstMem(aData.data(), aData.size());
    if (aIO == nullptr)
        return false;

    MIX_Audio* aAudio = MIX_LoadAudio_IO(mMixer, aIO, true, true);
    if (aAudio == nullptr)
    {
        AndroidAudio::LogInfo("audio: cannot decode '%s': %s", theFileName.c_str(), SDL_GetError());
        return false;
    }

    mSourceSounds[theSfxID] = aAudio;
    AndroidAudio::LogInfo("audio: sfx '%s' loaded (%u bytes)", theFileName.c_str(),
        static_cast<unsigned>(aData.size()));
    return true;
}

bool AndroidSoundManager::LoadSound(unsigned int theSfxID, const std::string& theFilename)
{
    if (theSfxID >= MAX_SOURCE_SOUNDS)
        return false;

    ReleaseSound(theSfxID);
    mSourceFileNames[theSfxID] = theFilename;

    if (mMixer == nullptr)
        return true; // no audio device: stay silent, do not fail resource loading

    // Same probing order as DSoundManager::LoadSound (wav / mp3 / ogg / au);
    // SDL3_mixer has built-in WAV, STBVORBIS and AU decoders.
    static const char* aExtensions[] = { ".wav", ".ogg", ".mp3", ".au" };
    bool aFileFound = false;
    for (const char* aExt : aExtensions)
    {
        std::string aPath = theFilename + aExt;
        std::vector<uint8_t> aData;
        if (!ReadResourceFile(aPath, aData))
            continue;
        aFileFound = true;

        SDL_IOStream* aIO = SDL_IOFromConstMem(aData.data(), aData.size());
        if (aIO == nullptr)
            continue;
        MIX_Audio* aAudio = MIX_LoadAudio_IO(mMixer, aIO, true, true);
        if (aAudio == nullptr)
        {
            AndroidAudio::LogInfo("audio: cannot decode '%s': %s", aPath.c_str(), SDL_GetError());
            continue;
        }
        mSourceSounds[theSfxID] = aAudio;
        AndroidAudio::LogInfo("audio: sfx '%s' loaded (%u bytes)", aPath.c_str(),
            static_cast<unsigned>(aData.size()));
        return true;
    }

    if (aFileFound)
    {
        // File exists but SDL3_mixer has no decoder for it: keep the game alive
        // (a failed LoadSound is fatal for ResourceManager) and stay silent.
        mFailedSounds++;
        AndroidAudio::LogInfo("audio: sfx '%s' found but undecodable, silent", theFilename.c_str());
        return true;
    }

    AndroidAudio::LogInfo("audio: sfx '%s' NOT FOUND in pak", theFilename.c_str());
    mSourceFileNames[theSfxID].clear();
    return false;
}

int AndroidSoundManager::LoadSound(const std::string& theFilename)
{
    for (int i = 0; i < MAX_SOURCE_SOUNDS; i++)
        if (mSourceFileNames[i] == theFilename)
            return i;

    for (int i = MAX_SOURCE_SOUNDS - 1; i >= 0; i--)
    {
        if (mSourceSounds[i] == nullptr && mSourceFileNames[i].empty())
        {
            if (!LoadSound(static_cast<unsigned>(i), theFilename))
                return -1;
            return i;
        }
    }
    return -1;
}

void AndroidSoundManager::ReleaseSound(unsigned int theSfxID)
{
    if (theSfxID >= MAX_SOURCE_SOUNDS)
        return;

    if (mSourceSounds[theSfxID] != nullptr)
        MIX_DestroyAudio(mSourceSounds[theSfxID]);
    mSourceSounds[theSfxID] = nullptr;
    mSourceFileNames[theSfxID].clear();
}

void AndroidSoundManager::SetVolume(double theVolume)
{
    mMasterVolume = theVolume;
    AndroidAudio::LogInfo("audio: sfx master volume -> %.2f", theVolume);
    for (int i = 0; i < MAX_CHANNELS; i++)
        if (mPlayingSounds[i] != nullptr)
            mPlayingSounds[i]->RehupVolume();
}

bool AndroidSoundManager::SetBaseVolume(unsigned int theSfxID, double theBaseVolume)
{
    if (theSfxID >= MAX_SOURCE_SOUNDS)
        return false;
    mBaseVolumes[theSfxID] = theBaseVolume;
    return true;
}

bool AndroidSoundManager::SetBasePan(unsigned int theSfxID, int theBasePan)
{
    if (theSfxID >= MAX_SOURCE_SOUNDS)
        return false;
    mBasePans[theSfxID] = theBasePan;
    return true;
}

SoundInstance* AndroidSoundManager::GetSoundInstance(unsigned int theSfxID)
{
    if (theSfxID >= MAX_SOURCE_SOUNDS)
        return nullptr;

    if (mSourceSounds[theSfxID] == nullptr)
        return nullptr;

    int aChannel = FindFreeChannel();
    if (aChannel < 0)
        return nullptr;

    mPlayingSounds[aChannel] = std::make_unique<AndroidSoundInstance>(this, mSourceSounds[theSfxID]);
    mPlayingSounds[aChannel]->SetBaseVolume(mBaseVolumes[theSfxID]);
    mPlayingSounds[aChannel]->SetBasePan(mBasePans[theSfxID]);
    return mPlayingSounds[aChannel].get();
}

void AndroidSoundManager::ReleaseSounds()
{
    for (int i = 0; i < MAX_SOURCE_SOUNDS; i++)
    {
        MIX_DestroyAudio(mSourceSounds[i]);
        mSourceSounds[i] = nullptr;
        mSourceFileNames[i].clear();
    }
}

void AndroidSoundManager::ReleaseChannels()
{
    for (int i = 0; i < MAX_CHANNELS; i++)
        mPlayingSounds[i].reset();
}

double AndroidSoundManager::GetMasterVolume()
{
    return mMasterVolume;
}

void AndroidSoundManager::SetMasterVolume(double theVolume)
{
    mMasterVolume = theVolume;
    for (int i = 0; i < MAX_CHANNELS; i++)
        if (mPlayingSounds[i] != nullptr)
            mPlayingSounds[i]->RehupVolume();
}

void AndroidSoundManager::Flush()
{
}

void AndroidSoundManager::SetCooperativeWindow(HWND, bool)
{
}

void AndroidSoundManager::StopAllSounds()
{
    for (int i = 0; i < MAX_CHANNELS; i++)
        if (mPlayingSounds[i] != nullptr)
            mPlayingSounds[i]->Release();
}

int AndroidSoundManager::GetFreeSoundId()
{
    for (int i = 0; i < MAX_SOURCE_SOUNDS; i++)
        if (mSourceSounds[i] == nullptr && mSourceFileNames[i].empty())
            return i;
    return -1;
}

int AndroidSoundManager::GetNumSounds()
{
    int aCount = 0;
    for (int i = 0; i < MAX_SOURCE_SOUNDS; i++)
        if (mSourceSounds[i] != nullptr)
            aCount++;
    return aCount;
}

int AndroidSoundManager::FindFreeChannel()
{
    uint64_t aTick = SDL_GetTicks();
    if (aTick - mLastReleaseTick > 1000)
    {
        ReleaseFreeChannels();
        mLastReleaseTick = aTick;
    }

    for (int i = 0; i < MAX_CHANNELS; i++)
    {
        if (mPlayingSounds[i] == nullptr)
            return i;
        if (mPlayingSounds[i]->IsReleased())
        {
            mPlayingSounds[i].reset();
            return i;
        }
    }

    // All channels busy: recycle the oldest one (DirectSound behaved the same
    // way when every channel was taken).
    for (int i = 0; i < MAX_CHANNELS; i++)
    {
        if (!mPlayingSounds[i]->IsPlaying())
        {
            mPlayingSounds[i].reset();
            return i;
        }
    }
    return -1;
}

void AndroidSoundManager::ReleaseFreeChannels()
{
    for (int i = 0; i < MAX_CHANNELS; i++)
        if (mPlayingSounds[i] != nullptr && mPlayingSounds[i]->IsReleased())
            mPlayingSounds[i].reset();
}

} // namespace

SoundManager* AndroidCreateSoundManager()
{
    return new AndroidSoundManager();
}

} // namespace Sexy
