#pragma once

#include <memory>

#include "simulation/GameManager.h"

class Camera;

// File-First Hybrid 3D Stereo Audio System for Dhaka Metro Rail (Windows, zero extra DLLs):
// 1. Loads real .wav files from assets/audio/sfx/ and assets/audio/ambience/ and mixes them
//    in real time with 3D stereo panning & speed-based pitch shifting (falls back to synthesis).
// 2. Plays real .mp3 / .wav PA announcements from assets/audio/announcements/ via Windows MCI
//    (falls back to Windows Female SAPI5 bilingual Bangla + English voice if file is absent).
class SoundSystem {
public:
    SoundSystem();
    ~SoundSystem();

    SoundSystem(const SoundSystem&) = delete;
    SoundSystem& operator=(const SoundSystem&) = delete;

    void initialize(bool startMuted = false);
    void shutdown();
    void update(const GameManager& game, const Camera& camera, const SoundEvents& events,
                bool paused, float simSpeed);

    void toggleMute();
    void adjustVolume(float delta);
    bool isMuted() const { return muted_; }
    float getMasterVolume() const { return masterVolume_; }
    bool isAvailable() const { return available_; }
    bool hasRealAudioFiles() const { return realAudioLoaded_; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    bool available_ = false;
    bool realAudioLoaded_ = false;
    bool muted_ = false;
    float masterVolume_ = 0.82f;
};
