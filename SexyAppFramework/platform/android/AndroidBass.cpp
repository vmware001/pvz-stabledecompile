// BASS-compatible music engine for Android (M3.5).
//
// The Windows build plays the MOD/OGG soundtrack through bass.dll; on Android
// we instead re-implement the small subset of the BASS API that the game uses
// (see SexyAppFramework/BassLoader.h) on top of:
//   * libopenmpt for the MO3 module music (mainmusic.mo3), and
//   * SDL3_mixer tracks for streamed formats (ZombiesOnYourLawn.ogg).
//
// Because BassLoader.cpp / BassMusicInterface.cpp / Lawn/System/Music.cpp are
// kept byte-for-byte identical on Windows, the existing music logic (stems,
// burst states, packed order positions, fades, GameMusicPause) runs unchanged
// on Android - it just talks to this shim instead of bass.dll.
//
// Position semantics match BASS: BASS_POS_MUSIC_ORDER is
// MAKELONG(order, row) == (row << 16) | order.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <libopenmpt/libopenmpt.h>
#include <libopenmpt/libopenmpt_ext.h>

#include "../../BassLoader.h"
#include "AndroidAudio.h"

using namespace Sexy;

namespace
{

// ---------------------------------------------------------------------------
// MO3 / MOD decoder.  Rendered into an SDL_AudioStream through its get
// callback; the stream is attached to a MIX_Track, so the mixer pulls PCM as
// needed.  Adapted from PvZ-Portable (src/SexyAppFramework/sound/OpenMptMusic),
// Copyright (C) 2026 Zhou Qiankang, LGPL-3.0-or-later.
// ---------------------------------------------------------------------------
class OpenMptMusic
{
public:
    OpenMptMusic() = default;
    ~OpenMptMusic()
    {
        if (mStream != nullptr)
            SDL_DestroyAudioStream(mStream);
        if (mModuleExt != nullptr)
            openmpt_module_ext_destroy(mModuleExt);
    }
    OpenMptMusic(const OpenMptMusic&) = delete;
    OpenMptMusic& operator=(const OpenMptMusic&) = delete;

    bool Load(const void* theData, size_t theSize, int theSampleRate)
    {
        if (theData == nullptr || theSize == 0)
            return false;

        int aError = 0;
        const char* aErrorMessage = nullptr;
        mModuleExt = openmpt_module_ext_create_from_memory(
            theData, theSize, nullptr, nullptr, nullptr, nullptr, &aError, &aErrorMessage, nullptr);
        if (mModuleExt == nullptr)
        {
            AndroidAudio::LogInfo("music: openmpt cannot open module: %s",
                aErrorMessage != nullptr ? aErrorMessage : "unknown error");
            return false;
        }

        mModule = openmpt_module_ext_get_module(mModuleExt);
        if (mModule == nullptr ||
            !openmpt_module_ext_get_interface(mModuleExt, LIBOPENMPT_EXT_C_INTERFACE_INTERACTIVE,
                &mInteractive, sizeof(mInteractive)))
        {
            AndroidAudio::LogInfo("music: openmpt interactive interface unavailable, channel mute disabled");
            std::memset(&mInteractive, 0, sizeof(mInteractive));
        }

        mSampleRate = theSampleRate;
        openmpt_module_set_repeat_count(mModule, -1);
        openmpt_module_ctl_set_boolean(mModule, "seek.sync_samples", 0);

        SDL_AudioSpec aSpec = { SDL_AUDIO_F32, 2, mSampleRate };
        mStream = SDL_CreateAudioStream(&aSpec, &aSpec);
        if (mStream == nullptr)
        {
            AndroidAudio::LogInfo("music: SDL_CreateAudioStream failed: %s", SDL_GetError());
            return false;
        }

        if (!SDL_SetAudioStreamGetCallback(mStream, &OpenMptMusic::GetCallback, this))
        {
            AndroidAudio::LogInfo("music: SDL_SetAudioStreamGetCallback failed: %s", SDL_GetError());
            return false;
        }
        return true;
    }

    SDL_AudioStream* GetStream() const { return mStream; }

    void SetLooping(bool theLooping)
    {
        if (mModule != nullptr)
            openmpt_module_set_repeat_count(mModule, theLooping ? -1 : 0);
    }

    void Rewind()
    {
        SDL_ClearAudioStream(mStream);
        openmpt_module_set_position_seconds(mModule, 0.0);
    }

    void JumpToOrder(int thePackedOrder)
    {
        const uint32_t aValue = static_cast<uint32_t>(thePackedOrder);
        openmpt_module_set_position_order_row(mModule,
            static_cast<int32_t>(aValue & 0xFFFF),
            static_cast<int32_t>((aValue >> 16) & 0xFFFF));
    }

    int GetOrder() const
    {
        const uint32_t aOrder = static_cast<uint32_t>(openmpt_module_get_current_order(mModule));
        const uint32_t aRow = static_cast<uint32_t>(openmpt_module_get_current_row(mModule));
        return static_cast<int>((aRow << 16) | (aOrder & 0xFFFF));
    }

    void SetChannelVolume(int theChannel, double theVolume)
    {
        if (mInteractive.set_channel_volume != nullptr)
            mInteractive.set_channel_volume(mModuleExt, theChannel, theVolume);
    }

private:
    static void SDLCALL GetCallback(void* theUserData, SDL_AudioStream* theStream, int theAdditionalAmount, int)
    {
        (void)theStream;
        static_cast<OpenMptMusic*>(theUserData)->Render(theAdditionalAmount);
    }

    void Render(int theByteCount)
    {
        while (theByteCount > 0)
        {
            const int aRequested = theByteCount / static_cast<int>(sizeof(float) * 2);
            const int aFrames = aRequested < 2048 ? aRequested : 2048;
            if (aFrames <= 0)
                return;

            const size_t aRendered = openmpt_module_read_interleaved_float_stereo(
                mModule, mSampleRate, static_cast<size_t>(aFrames), mBuffer.data());
            if (aRendered == 0)
            {
                // Song end with repeat_count 0: stay silent instead of spinning.
                std::memset(mBuffer.data(), 0, static_cast<size_t>(aFrames) * sizeof(float) * 2);
                if (!SDL_PutAudioStreamData(mStream, mBuffer.data(),
                        aFrames * static_cast<int>(sizeof(float) * 2)))
                    return;
                theByteCount -= aFrames * static_cast<int>(sizeof(float) * 2);
                continue;
            }

            const int aBytes = static_cast<int>(aRendered * sizeof(float) * 2);
            if (!SDL_PutAudioStreamData(mStream, mBuffer.data(), aBytes))
                return;
            theByteCount -= aBytes;

            // Diagnostics for the Android port: prove that the decoder really
            // produces non-silent PCM (logcat: "music: render active peak=..").
            float aPeak = 0.0f;
            const size_t aSamples = aRendered * 2;
            for (size_t i = 0; i < aSamples; i++)
            {
                const float aAbs = std::fabs(mBuffer[i]);
                if (aAbs > aPeak)
                    aPeak = aAbs;
            }
            if (aPeak > mPeakAbs)
                mPeakAbs = aPeak;
            if (++mRenderCalls % 256 == 0)
            {
                AndroidAudio::LogInfo("music: render active, peak=%.3f", mPeakAbs);
                mPeakAbs = 0.0f;
            }
        }
    }

    openmpt_module_ext* mModuleExt = nullptr;
    openmpt_module* mModule = nullptr;
    openmpt_module_ext_interface_interactive mInteractive = {};
    SDL_AudioStream* mStream = nullptr;
    int mSampleRate = 44100;
    std::array<float, 2048 * 2> mBuffer = {};
    size_t mRenderCalls = 0;
    float mPeakAbs = 0.0f;
};

// ---------------------------------------------------------------------------
// One BASS channel: either a MOD/MO3 module or an OGG/MP3 stream.
// ---------------------------------------------------------------------------
struct BassChannel
{
    DWORD mHandle = 0;
    bool mIsModule = false;
    std::unique_ptr<OpenMptMusic> mModule;
    MIX_Audio* mAudio = nullptr;
    std::vector<uint8_t> mStreamData; // memory backing for non-predecoded audio (unused today)
    MIX_Track* mTrack = nullptr;

    float mVolume = 1.0f;   // BASS_ATTRIB_VOL
    float mAmplify = 1.0f;  // BASS_ATTRIB_MUSIC_AMPLIFY / 50 (BASS default 50 == 1.0)
    float mBpm = 155.0f;    // BASS_ATTRIB_MUSIC_BPM (reported back; resync is cosmetic here)
    float mSpeed = 3.0f;    // BASS_ATTRIB_MUSIC_SPEED
    DWORD mFlags = 0;
    bool mLooping = true;
    int mState = BASS_ACTIVE_STOPPED;

    ~BassChannel()
    {
        if (mTrack != nullptr)
            MIX_DestroyTrack(mTrack);
        mTrack = nullptr;
        mModule.reset();
        if (mAudio != nullptr)
            MIX_DestroyAudio(mAudio);
        mAudio = nullptr;
    }
};

std::recursive_mutex gChannelsMutex;
std::map<DWORD, std::unique_ptr<BassChannel>> gChannels;
DWORD gNextHandle = 0x00010000;

void ApplyGain(BassChannel& theChannel)
{
    if (theChannel.mTrack == nullptr)
        return;
    MIX_SetTrackGain(theChannel.mTrack,
        theChannel.mVolume * theChannel.mAmplify * static_cast<float>(AndroidAudio::GetMusicGain()));
}

void ReapplyAllGain()
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    for (auto& [aHandle, aChannel] : gChannels)
    {
        (void)aHandle;
        ApplyGain(*aChannel);
    }
}

// MIX_LockMixer stops the mixer's audio callback from running, which is what
// serializes access to the libopenmpt module state with the render callback.
struct ScopedMixerLock
{
    MIX_Mixer* mMixer = nullptr;
    explicit ScopedMixerLock(MIX_Mixer* theMixer) : mMixer(theMixer)
    {
        if (mMixer != nullptr)
            MIX_LockMixer(mMixer);
    }
    ~ScopedMixerLock()
    {
        if (mMixer != nullptr)
            MIX_UnlockMixer(mMixer);
    }
    ScopedMixerLock(const ScopedMixerLock&) = delete;
    ScopedMixerLock& operator=(const ScopedMixerLock&) = delete;
};

BassChannel* FindChannel(DWORD theHandle)
{
    auto anItr = gChannels.find(theHandle);
    return anItr == gChannels.end() ? nullptr : anItr->second.get();
}

DWORD AddChannel(std::unique_ptr<BassChannel> theChannel)
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    DWORD aHandle = gNextHandle++;
    theChannel->mHandle = aHandle;
    gChannels.emplace(aHandle, std::move(theChannel));
    return aHandle;
}

void StartTrack(BassChannel& theChannel)
{
    SDL_PropertiesID aOptions = SDL_CreateProperties();
    if (aOptions == 0)
        return;
    // Modules loop inside libopenmpt itself (repeat_count = -1), so the mixer
    // only has to keep pulling; file streams loop through MIX itself.
    const int aLoops = theChannel.mIsModule ? 0 : (theChannel.mLooping ? -1 : 0);
    SDL_SetNumberProperty(aOptions, MIX_PROP_PLAY_LOOPS_NUMBER, aLoops);
    MIX_PlayTrack(theChannel.mTrack, aOptions);
    SDL_DestroyProperties(aOptions);
    theChannel.mState = BASS_ACTIVE_PLAYING;
}

void StopTrack(BassChannel& theChannel, bool theRewind)
{
    if (theChannel.mTrack != nullptr)
        MIX_StopTrack(theChannel.mTrack, 0);
    if (theChannel.mIsModule && theChannel.mModule != nullptr)
    {
        SDL_ClearAudioStream(theChannel.mModule->GetStream());
        if (theRewind)
            theChannel.mModule->Rewind();
    }
    theChannel.mState = BASS_ACTIVE_STOPPED;
}

// ---------------------------------------------------------------------------
// BASS shim entry points (signatures must match BassLoader.h).
// ---------------------------------------------------------------------------
DWORD WINAPI Shim_GetVersion()
{
    return 0x02040000; // pretend BASS 2.4 (enables the v2 code paths)
}

BOOL WINAPI Shim_Init(int theDevice, DWORD, DWORD, HWND, GUID*)
{
    (void)theDevice;
    const bool aOk = AndroidAudio::Mixer() != nullptr;
    AndroidAudio::LogInfo("music: BASS_Init -> %s", aOk ? "ok" : "NO AUDIO DEVICE");
    return aOk ? TRUE : FALSE;
}

void WINAPI Shim_Free()
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    MIX_Mixer* aMixer = AndroidAudio::Mixer();
    for (auto& [aHandle, aChannel] : gChannels)
    {
        (void)aHandle;
        if (aChannel->mTrack != nullptr)
            MIX_StopTrack(aChannel->mTrack, 0);
        aChannel->mState = BASS_ACTIVE_STOPPED;
    }
    (void)aMixer;
}

BOOL WINAPI Shim_Stop()
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    for (auto& [aHandle, aChannel] : gChannels)
    {
        (void)aHandle;
        if (aChannel->mTrack != nullptr)
            MIX_StopTrack(aChannel->mTrack, 0);
        aChannel->mState = BASS_ACTIVE_STOPPED;
    }
    return TRUE;
}

BOOL WINAPI Shim_Start()
{
    return TRUE;
}

BOOL WINAPI Shim_SetVolume(DWORD)
{
    return TRUE;
}

BOOL WINAPI Shim_GetVolume()
{
    return TRUE;
}

BOOL WINAPI Shim_GetInfo(BASS_INFO* theInfo)
{
    if (theInfo != nullptr)
        std::memset(theInfo, 0, sizeof(*theInfo));
    return TRUE;
}

DWORD WINAPI Shim_SetConfig(DWORD theOption, DWORD theValue)
{
    if (theOption == BASS_CONFIG_GVOL_MUSIC || theOption == BASS_CONFIG_GVOL_STREAM)
    {
        AndroidAudio::SetMusicGain(static_cast<double>(theValue) / 10000.0);
        ReapplyAllGain();
        AndroidAudio::LogInfo("music: global volume -> %.2f", AndroidAudio::GetMusicGain());
    }
    return theValue;
}

DWORD WINAPI Shim_GetConfig(DWORD theOption)
{
    if (theOption == BASS_CONFIG_GVOL_MUSIC || theOption == BASS_CONFIG_GVOL_STREAM)
        return static_cast<DWORD>(AndroidAudio::GetMusicGain() * 10000.0);
    return 0;
}

BOOL WINAPI Shim_ChannelStop(DWORD theHandle)
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    BassChannel* aChannel = FindChannel(theHandle);
    if (aChannel == nullptr)
        return FALSE;
    ScopedMixerLock aMixerLock(AndroidAudio::Mixer());
    StopTrack(*aChannel, true);
    return TRUE;
}

BOOL WINAPI Shim_ChannelPlay(DWORD theHandle, BOOL theRestart)
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    BassChannel* aChannel = FindChannel(theHandle);
    if (aChannel == nullptr || aChannel->mTrack == nullptr)
        return FALSE;

    ScopedMixerLock aMixerLock(AndroidAudio::Mixer());

    if (theRestart)
    {
        StopTrack(*aChannel, true);
        if (!aChannel->mIsModule && aChannel->mTrack != nullptr)
            MIX_SetTrackPlaybackPosition(aChannel->mTrack, 0);
        StartTrack(*aChannel);
        return TRUE;
    }

    if (aChannel->mState == BASS_ACTIVE_PAUSED)
    {
        MIX_ResumeTrack(aChannel->mTrack);
        aChannel->mState = BASS_ACTIVE_PLAYING;
        return TRUE;
    }
    if (aChannel->mState == BASS_ACTIVE_PLAYING)
        return TRUE;

    StartTrack(*aChannel);
    return TRUE;
}

BOOL WINAPI Shim_ChannelPause(DWORD theHandle)
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    BassChannel* aChannel = FindChannel(theHandle);
    if (aChannel == nullptr || aChannel->mTrack == nullptr)
        return FALSE;
    ScopedMixerLock aMixerLock(AndroidAudio::Mixer());
    MIX_PauseTrack(aChannel->mTrack);
    aChannel->mState = BASS_ACTIVE_PAUSED;
    return TRUE;
}

BOOL WINAPI Shim_ChannelSetAttribute(DWORD theHandle, DWORD theAttrib, float theValue)
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    BassChannel* aChannel = FindChannel(theHandle);
    if (aChannel == nullptr)
        return FALSE;

    if (theAttrib == BASS_ATTRIB_VOL)
    {
        aChannel->mVolume = theValue;
        ApplyGain(*aChannel);
        return TRUE;
    }
    if (theAttrib == BASS_ATTRIB_MUSIC_AMPLIFY)
    {
        aChannel->mAmplify = theValue / 50.0f; // BASS default amplify is 50
        ApplyGain(*aChannel);
        return TRUE;
    }
    if (theAttrib == BASS_ATTRIB_MUSIC_BPM)
    {
        aChannel->mBpm = theValue;
        return TRUE;
    }
    if (theAttrib == BASS_ATTRIB_MUSIC_SPEED)
    {
        aChannel->mSpeed = theValue;
        return TRUE;
    }
    if (theAttrib >= BASS_ATTRIB_MUSIC_VOL_CHAN &&
        theAttrib < BASS_ATTRIB_MUSIC_VOL_CHAN + 256)
    {
        if (aChannel->mIsModule && aChannel->mModule != nullptr)
        {
            ScopedMixerLock aMixerLock(AndroidAudio::Mixer());
            aChannel->mModule->SetChannelVolume(
                static_cast<int>(theAttrib - BASS_ATTRIB_MUSIC_VOL_CHAN), theValue);
        }
        return TRUE;
    }
    // BASS_ATTRIB_MUSIC_PSCALER, BASS_ATTRIB_MUSIC_PANSEP, ... : accepted, no-op.
    return TRUE;
}

BOOL WINAPI Shim_ChannelGetAttribute(DWORD theHandle, DWORD theAttrib, float* theValue)
{
    if (theValue == nullptr)
        return FALSE;
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    BassChannel* aChannel = FindChannel(theHandle);
    if (aChannel == nullptr)
    {
        *theValue = 0.0f;
        return FALSE;
    }
    switch (theAttrib)
    {
    case BASS_ATTRIB_VOL: *theValue = aChannel->mVolume; return TRUE;
    case BASS_ATTRIB_MUSIC_AMPLIFY: *theValue = aChannel->mAmplify * 50.0f; return TRUE;
    case BASS_ATTRIB_MUSIC_BPM: *theValue = aChannel->mBpm; return TRUE;
    case BASS_ATTRIB_MUSIC_SPEED: *theValue = aChannel->mSpeed; return TRUE;
    default: *theValue = 0.0f; return FALSE;
    }
}

BOOL WINAPI Shim_ChannelSetPosition(DWORD theHandle, QWORD thePosition, DWORD theMode)
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    BassChannel* aChannel = FindChannel(theHandle);
    if (aChannel == nullptr)
        return FALSE;

    ScopedMixerLock aMixerLock(AndroidAudio::Mixer());

    if (aChannel->mIsModule && aChannel->mModule != nullptr)
    {
        if (theMode == BASS_POS_MUSIC_ORDER)
        {
            SDL_ClearAudioStream(aChannel->mModule->GetStream());
            aChannel->mModule->JumpToOrder(static_cast<int>(static_cast<uint32_t>(thePosition)));
            return TRUE;
        }
        return FALSE;
    }

    if (theMode == BASS_POS_BYTE && aChannel->mTrack != nullptr && thePosition > 0)
    {
        // f32 stereo: 4 bytes per sample frame in the mixer format.
        MIX_SetTrackPlaybackPosition(aChannel->mTrack, static_cast<Sint64>(thePosition / 4));
        return TRUE;
    }
    return FALSE;
}

QWORD WINAPI Shim_ChannelGetPosition(DWORD theHandle, DWORD theMode)
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    BassChannel* aChannel = FindChannel(theHandle);
    if (aChannel == nullptr)
        return 0;

    if (aChannel->mIsModule && aChannel->mModule != nullptr && theMode == BASS_POS_MUSIC_ORDER)
    {
        ScopedMixerLock aMixerLock(AndroidAudio::Mixer());
        return static_cast<QWORD>(static_cast<uint32_t>(aChannel->mModule->GetOrder()));
    }
    if (!aChannel->mIsModule && aChannel->mTrack != nullptr && theMode == BASS_POS_BYTE)
    {
        Sint64 aFrames = MIX_GetTrackPlaybackPosition(aChannel->mTrack);
        return aFrames > 0 ? static_cast<QWORD>(aFrames * 4) : 0;
    }
    return 0;
}

DWORD WINAPI Shim_ChannelFlags(DWORD theHandle, DWORD theFlags, DWORD theMask)
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    BassChannel* aChannel = FindChannel(theHandle);
    if (aChannel == nullptr)
        return 0;
    DWORD anOld = aChannel->mFlags;
    aChannel->mFlags = (aChannel->mFlags & ~theMask) | (theFlags & theMask);
    aChannel->mLooping = (aChannel->mFlags & BASS_MUSIC_LOOP) != 0;
    return anOld;
}

DWORD WINAPI Shim_ChannelIsActive(DWORD theHandle)
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    BassChannel* aChannel = FindChannel(theHandle);
    if (aChannel == nullptr)
        return BASS_ACTIVE_STOPPED;
    return static_cast<DWORD>(aChannel->mState);
}

BOOL WINAPI Shim_ChannelSlideAttribute(DWORD, DWORD, float, DWORD)
{
    return FALSE;
}

DWORD WINAPI Shim_ChannelIsSliding(DWORD, DWORD)
{
    return 0;
}

DWORD WINAPI Shim_ChannelGetLevel(DWORD)
{
    return 0;
}

HFX WINAPI Shim_ChannelSetFX(DWORD, DWORD, int)
{
    return 0;
}

BOOL WINAPI Shim_ChannelRemoveFX(DWORD, HFX)
{
    return FALSE;
}

QWORD WINAPI Shim_ChannelGetLength(DWORD, DWORD)
{
    return 0;
}

DWORD WINAPI Shim_ChannelGetData(DWORD, void*, DWORD)
{
    return 0;
}

HSYNC WINAPI Shim_ChannelSetSync(DWORD, DWORD, QWORD, SYNCPROC*, void*)
{
    return 0;
}

BOOL WINAPI Shim_ChannelRemoveSync(DWORD, HSYNC)
{
    return FALSE;
}

HMUSIC WINAPI Shim_MusicLoad(DWORD, const void* theFile, QWORD, DWORD theLength, DWORD theFlags, DWORD)
{
    if (theFile == nullptr || theLength == 0)
        return 0;

    MIX_Mixer* aMixer = AndroidAudio::Mixer();
    if (aMixer == nullptr)
        return 0;

    auto aChannel = std::make_unique<BassChannel>();
    aChannel->mIsModule = true;
    aChannel->mModule = std::make_unique<OpenMptMusic>();
    if (!aChannel->mModule->Load(theFile, theLength, AndroidAudio::SampleRate()))
        return 0;

    aChannel->mFlags = theFlags;
    aChannel->mLooping = (theFlags & BASS_MUSIC_LOOP) != 0;
    aChannel->mTrack = MIX_CreateTrack(aMixer);
    if (aChannel->mTrack == nullptr)
        return 0;
    if (!MIX_SetTrackAudioStream(aChannel->mTrack, aChannel->mModule->GetStream()))
    {
        AndroidAudio::LogInfo("music: MIX_SetTrackAudioStream failed: %s", SDL_GetError());
        return 0;
    }

    ApplyGain(*aChannel);
    DWORD aHandle = AddChannel(std::move(aChannel));
    AndroidAudio::LogInfo("music: module loaded, %u bytes -> handle=0x%x (libopenmpt)",
        static_cast<unsigned>(theLength), static_cast<unsigned>(aHandle));
    return aHandle;
}

BOOL WINAPI Shim_MusicFree(HMUSIC theHandle)
{
    std::lock_guard<std::recursive_mutex> aLock(gChannelsMutex);
    auto anItr = gChannels.find(theHandle);
    if (anItr == gChannels.end())
        return FALSE;
    gChannels.erase(anItr);
    AndroidAudio::LogInfo("music: module freed handle=0x%x", static_cast<unsigned>(theHandle));
    return TRUE;
}

HSTREAM WINAPI Shim_StreamCreateFile(BOOL theMem, const void* theFile, QWORD theOffset, QWORD theLength, DWORD theFlags)
{
    (void)theMem;
    if (theFile == nullptr || theLength == 0)
        return 0;

    MIX_Mixer* aMixer = AndroidAudio::Mixer();
    if (aMixer == nullptr)
        return 0;

    const uint8_t* aBytes = static_cast<const uint8_t*>(theFile) + static_cast<size_t>(theOffset);
    const size_t aSize = static_cast<size_t>(theLength);

    // Predecode: the credits OGG is only ~1.6 MB and must not keep a pointer
    // into the game's pak-memory buffer, so decode it once at load time.
    SDL_IOStream* aIO = SDL_IOFromConstMem(aBytes, aSize);
    if (aIO == nullptr)
        return 0;
    MIX_Audio* aAudio = MIX_LoadAudio_IO(aMixer, aIO, true, true);
    if (aAudio == nullptr)
    {
        AndroidAudio::LogInfo("music: cannot decode streamed music: %s", SDL_GetError());
        return 0;
    }

    auto aChannel = std::make_unique<BassChannel>();
    aChannel->mIsModule = false;
    aChannel->mAudio = aAudio;
    aChannel->mFlags = theFlags;
    aChannel->mLooping = (theFlags & BASS_MUSIC_LOOP) != 0;
    aChannel->mTrack = MIX_CreateTrack(aMixer);
    if (aChannel->mTrack == nullptr)
        return 0;
    if (!MIX_SetTrackAudio(aChannel->mTrack, aAudio))
        return 0;

    ApplyGain(*aChannel);
    DWORD aHandle = AddChannel(std::move(aChannel));
    AndroidAudio::LogInfo("music: streamed music loaded, %u bytes -> handle=0x%x",
        static_cast<unsigned>(aSize), static_cast<unsigned>(aHandle));
    return aHandle;
}

BOOL WINAPI Shim_StreamFree(HSTREAM theHandle)
{
    return Shim_MusicFree(theHandle);
}

BOOL WINAPI Shim_FXSetParameters(HFX, const void*)
{
    return FALSE;
}

BOOL WINAPI Shim_FXGetParameters(HFX, void*)
{
    return FALSE;
}

HPLUGIN WINAPI Shim_PluginLoad(char*, DWORD)
{
    return 0;
}

HSAMPLE WINAPI Shim_SampleLoad(BOOL, const void*, QWORD, DWORD, DWORD, DWORD)
{
    return 0;
}

BOOL WINAPI Shim_SampleFree(HSAMPLE)
{
    return FALSE;
}

BOOL WINAPI Shim_SampleSetInfo(HSAMPLE, BASS_SAMPLE*)
{
    return FALSE;
}

BOOL WINAPI Shim_SampleGetInfo(HSAMPLE, BASS_SAMPLE*)
{
    return FALSE;
}

DWORD WINAPI Shim_SampleGetChannel(HSAMPLE, DWORD)
{
    return 0;
}

BOOL WINAPI Shim_SampleStop(HSAMPLE)
{
    return FALSE;
}

int WINAPI Shim_ErrorGetCode()
{
    return 0;
}

} // namespace

// ---------------------------------------------------------------------------
// BASS_INSTANCE: bind the shim above to the same pointer table bass.dll uses.
// ---------------------------------------------------------------------------
namespace Sexy
{

BASS_INSTANCE* gBass = nullptr;

BASS_INSTANCE::BASS_INSTANCE(const char* theDllName)
{
    (void)theDllName;
    mModule = nullptr;
    mVersion2 = true;

    BASS_GetVersion = Shim_GetVersion;
    BASS_Init = Shim_Init;
    BASS_Free = Shim_Free;
    BASS_Stop = Shim_Stop;
    BASS_Start = Shim_Start;
    BASS_SetVolume = Shim_SetVolume;
    BASS_GetVolume = Shim_GetVolume;
    BASS_GetInfo = Shim_GetInfo;
    BASS_SetConfig = Shim_SetConfig;
    BASS_GetConfig = Shim_GetConfig;
    BASS_ChannelStop = Shim_ChannelStop;
    BASS_ChannelPlay = Shim_ChannelPlay;
    BASS_ChannelPause = Shim_ChannelPause;
    BASS_ChannelSetAttribute = Shim_ChannelSetAttribute;
    BASS_ChannelGetAttribute = Shim_ChannelGetAttribute;
    BASS_ChannelSetPosition = Shim_ChannelSetPosition;
    BASS_ChannelGetPosition = Shim_ChannelGetPosition;
    BASS_ChannelFlags = Shim_ChannelFlags;
    BASS_ChannelIsActive = Shim_ChannelIsActive;
    BASS_ChannelSlideAttribute = Shim_ChannelSlideAttribute;
    BASS_ChannelIsSliding = Shim_ChannelIsSliding;
    BASS_ChannelGetLevel = Shim_ChannelGetLevel;
    BASS_ChannelSetFX = Shim_ChannelSetFX;
    BASS_ChannelRemoveFX = Shim_ChannelRemoveFX;
    BASS_ChannelGetLength = Shim_ChannelGetLength;
    BASS_ChannelGetData = Shim_ChannelGetData;
    BASS_ChannelSetSync = Shim_ChannelSetSync;
    BASS_ChannelRemoveSync = Shim_ChannelRemoveSync;
    BASS_MusicLoad = Shim_MusicLoad;
    BASS_MusicFree = Shim_MusicFree;
    BASS_StreamCreateFile = Shim_StreamCreateFile;
    BASS_StreamFree = Shim_StreamFree;
    BASS_FXSetParameters = Shim_FXSetParameters;
    BASS_FXGetParameters = Shim_FXGetParameters;
    BASS_PluginLoad = Shim_PluginLoad;
    BASS_SampleLoad = Shim_SampleLoad;
    BASS_SampleFree = Shim_SampleFree;
    BASS_SampleSetInfo = Shim_SampleSetInfo;
    BASS_SampleGetInfo = Shim_SampleGetInfo;
    BASS_SampleGetChannel = Shim_SampleGetChannel;
    BASS_SampleStop = Shim_SampleStop;
    BASS_ErrorGetCode = Shim_ErrorGetCode;
}

BASS_INSTANCE::~BASS_INSTANCE()
{
}

// The helper member functions from BassLoader.cpp (Windows-only file); on
// Android they simply forward to the shim function pointers.
BOOL BASS_INSTANCE::BASS_MusicSetAmplify(HMUSIC theHandle, DWORD theAmp)
{
    return BASS_ChannelSetAttribute(theHandle, BASS_ATTRIB_MUSIC_AMPLIFY, static_cast<float>(theAmp));
}

BOOL BASS_INSTANCE::BASS_MusicPlay(HMUSIC theHandle)
{
    return BASS_ChannelPlay(theHandle, true);
}

BOOL BASS_INSTANCE::BASS_MusicPlayEx(HMUSIC theHandle, DWORD thePos, int theFlags, BOOL)
{
    BASS_ChannelStop(theHandle);
    BASS_ChannelSetPosition(theHandle, MAKELONG(thePos, 0), BASS_POS_MUSIC_ORDER);
    BASS_ChannelFlags(theHandle, theFlags, static_cast<DWORD>(-1));
    return BASS_ChannelPlay(theHandle, false);
}

BOOL BASS_INSTANCE::BASS_ChannelResume(DWORD theHandle)
{
    return BASS_ChannelPlay(theHandle, false);
}

BOOL BASS_INSTANCE::BASS_StreamPlay(HSTREAM theHandle, BOOL theFlush, DWORD theFlags)
{
    BASS_ChannelFlags(theHandle, theFlags, static_cast<DWORD>(-1));
    return BASS_ChannelPlay(theHandle, theFlush);
}

BASS_INSTANCE* BASS_CreateInstance(char* theDllName)
{
    return new BASS_INSTANCE(theDllName);
}

void BASS_FreeInstance(BASS_INSTANCE* theInstance)
{
    delete theInstance;
}

void LoadBassDLL()
{
    if (gBass == nullptr)
        gBass = new BASS_INSTANCE("bass.dll");
}

void FreeBassDLL()
{
    delete gBass;
    gBass = nullptr;
}

} // namespace Sexy
