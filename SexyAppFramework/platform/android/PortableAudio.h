// Declarations for the Android platform-layer audio replacements.
#pragma once

namespace Sexy
{
class SoundManager;

// Silent SoundManager implemented in platform/android/PortableAudio.cpp.
SoundManager* AndroidCreateSoundManager();
} // namespace Sexy
