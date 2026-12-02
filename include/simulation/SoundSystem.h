#pragma once

#include <memory>

#include "simulation/GameManager.h"

class Camera;

// Real-time procedural 3D stereo audio for Dhaka Metro Rail (Windows winmm, zero external files).
// Synthesizes modern Kawasaki/Mitsubishi VVVF electric traction motor whine, smooth viaduct glide,
// door-closing chimes, station arrival jingles, Rapid Pass AFC beeps, and Dhaka city ambience.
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

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    bool available_ = false;
    bool muted_ = false;
    float masterVolume_ = 0.78f;
};
