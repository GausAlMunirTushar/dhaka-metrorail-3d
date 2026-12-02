#include "simulation/WavLoader.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>

namespace {
uint16_t rd16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0] | (static_cast<uint16_t>(p[1]) << 8));
}
uint32_t rd32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}
} // namespace

std::string WavLoader::resolveAssetPath(const std::string& relativePath) {
    const std::string candidates[] = {
        relativePath,
        "../" + relativePath,
        "../../" + relativePath
    };
    std::error_code ec;
    for (const auto& c : candidates) {
        if (std::filesystem::exists(c, ec) && std::filesystem::is_regular_file(c, ec)) {
            return std::filesystem::absolute(c, ec).string();
        }
    }
    return {};
}

bool WavLoader::loadWav(const std::string& relativePath, int targetSampleRate, AudioClip& outClip) {
    outClip.samples.clear();
    outClip.sampleRate = targetSampleRate;

    const std::string fullPath = resolveAssetPath(relativePath);
    if (fullPath.empty()) return false;

    std::ifstream f(fullPath, std::ios::binary | std::ios::ate);
    if (!f.is_open()) return false;
    const std::streamsize fileSize = f.tellg();
    if (fileSize < 44) return false;
    f.seekg(0, std::ios::beg);

    std::vector<uint8_t> buf(static_cast<size_t>(fileSize));
    if (!f.read(reinterpret_cast<char*>(buf.data()), fileSize)) return false;

    if (std::memcmp(buf.data(), "RIFF", 4) != 0 || std::memcmp(buf.data() + 8, "WAVE", 4) != 0) {
        return false;
    }

    uint16_t audioFmt = 0, numChannels = 0, bitsPerSample = 0;
    uint32_t srcRate = 0;
    const uint8_t* dataPtr = nullptr;
    uint32_t dataSize = 0;

    size_t pos = 12;
    while (pos + 8 <= buf.size()) {
        const uint32_t chunkSize = rd32(buf.data() + pos + 4);
        if (pos + 8 + chunkSize > buf.size()) break;

        if (std::memcmp(buf.data() + pos, "fmt ", 4) == 0 && chunkSize >= 16) {
            const uint8_t* p = buf.data() + pos + 8;
            audioFmt = rd16(p + 0);
            numChannels = rd16(p + 2);
            srcRate = rd32(p + 4);
            bitsPerSample = rd16(p + 14);
        } else if (std::memcmp(buf.data() + pos, "data", 4) == 0) {
            dataPtr = buf.data() + pos + 8;
            dataSize = chunkSize;
        }
        pos += 8 + chunkSize + (chunkSize & 1u);
    }

    if (!dataPtr || dataSize == 0 || numChannels == 0 || srcRate == 0) return false;
    if (audioFmt != 1 && audioFmt != 3) return false; // PCM or IEEE float

    const size_t bytesPerSample = bitsPerSample / 8;
    const size_t frameBytes = bytesPerSample * numChannels;
    if (frameBytes == 0) return false;
    const size_t numFrames = dataSize / frameBytes;
    if (numFrames == 0) return false;

    std::vector<float> mono(numFrames, 0.0f);
    for (size_t i = 0; i < numFrames; ++i) {
        float acc = 0.0f;
        for (uint16_t ch = 0; ch < numChannels; ++ch) {
            const uint8_t* sp = dataPtr + i * frameBytes + ch * bytesPerSample;
            if (audioFmt == 1 && bitsPerSample == 16) {
                const int16_t s = static_cast<int16_t>(rd16(sp));
                acc += static_cast<float>(s) / 32768.0f;
            } else if (audioFmt == 1 && bitsPerSample == 8) {
                acc += (static_cast<float>(sp[0]) - 128.0f) / 128.0f;
            } else if (audioFmt == 3 && bitsPerSample == 32) {
                float fv = 0.0f;
                std::memcpy(&fv, sp, sizeof(float));
                acc += fv;
            }
        }
        mono[i] = acc / static_cast<float>(numChannels);
    }

    if (static_cast<int>(srcRate) == targetSampleRate) {
        outClip.samples = std::move(mono);
        return true;
    }

    // Linear resample to targetSampleRate
    const double ratio = static_cast<double>(srcRate) / static_cast<double>(targetSampleRate);
    const size_t outFrames = static_cast<size_t>(static_cast<double>(numFrames) / ratio);
    if (outFrames == 0) return false;
    outClip.samples.resize(outFrames);
    for (size_t i = 0; i < outFrames; ++i) {
        const double srcPos = static_cast<double>(i) * ratio;
        const size_t idx0 = std::min(numFrames - 1, static_cast<size_t>(srcPos));
        const size_t idx1 = std::min(numFrames - 1, idx0 + 1);
        const float frac = static_cast<float>(srcPos - static_cast<double>(idx0));
        outClip.samples[i] = mono[idx0] + (mono[idx1] - mono[idx0]) * frac;
    }
    return true;
}
