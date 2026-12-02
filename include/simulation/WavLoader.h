#pragma once

#include <string>
#include <vector>

struct AudioClip {
    std::vector<float> samples; // Mono float PCM in [-1, 1] resampled to targetRate
    int sampleRate = 22050;
    bool loaded() const { return !samples.empty(); }
};

// Lightweight zero-dependency RIFF/WAV loader (8-bit, 16-bit PCM & 32-bit float, mono/stereo)
// with linear resampling to the mixer sample rate.
class WavLoader {
public:
    static bool loadWav(const std::string& relativePath, int targetSampleRate, AudioClip& outClip);
    static std::string resolveAssetPath(const std::string& relativePath);
};
