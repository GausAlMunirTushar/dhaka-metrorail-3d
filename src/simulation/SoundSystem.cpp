#include "simulation/SoundSystem.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

#include "core/Config.h"
#include "render/Camera.h"
#include "utils/MathUtils.h"

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <sapi.h>
#endif

namespace {
constexpr int SR = 22050;
constexpr float INV_SR = 1.0f / static_cast<float>(SR);
constexpr int CHANNELS = 2;
constexpr int NUM_BUFS = 4;
constexpr int BUF_FRAMES = 512;
constexpr float TWO_PI = 2.0f * MathUtils::PI;

struct Stereo { float l = 0.0f, r = 0.0f; };

Stereo spatialize(const Vec3& src, const Vec3& lis, const Vec3& lisRight, float refD, float maxD) {
    const Vec3 d = src - lis;
    const float dist = d.length();
    if (dist >= maxD) return {0.0f, 0.0f};
    const float ratio = dist / refD;
    float att = 1.0f / (1.0f + ratio * ratio);
    if (dist > maxD * 0.72f) {
        att *= std::max(0.0f, 1.0f - (dist - maxD * 0.72f) / (maxD * 0.28f));
    }
    const float pan = dist > 0.4f ? MathUtils::clamp((d * (1.0f / dist)).dot(lisRight), -1.0f, 1.0f) * 0.75f : 0.0f;
    return {att * std::sqrt(0.5f * (1.0f - pan)), att * std::sqrt(0.5f * (1.0f + pan))};
}

struct AudioState {
    float master = 0.0f;
    float trainSpeed = 0.0f;
    bool trainBraking = false;
    bool onTrain = false;
    Stereo trainGain;
    float cityStreetGain = 0.0f;
    float windGain = 0.0f;
};

class Rng {
public:
    float next() {
        s_ ^= s_ << 13;
        s_ ^= s_ >> 17;
        s_ ^= s_ << 5;
        return static_cast<float>(static_cast<int32_t>(s_)) * (1.0f / 2147483648.0f);
    }
private:
    uint32_t s_ = 0x2468ACE1u;
};
} // namespace

struct SoundSystem::Impl {
    std::mutex mutex;
    AudioState state;
    uint32_t trgAfcOk = 0, trgAfcErr = 0, trgTvm = 0, trgDoor = 0, trgArrival = 0;

    // Audio thread DSP state
    Rng rng;
    float smoothMaster = 0.0f;
    Stereo smoothTrain{};
    float vvvfPhase1 = 0.0f, vvvfPhase2 = 0.0f, rollLp = 0.0f, rollHp = 0.0f;
    float cityLp = 0.0f, windLp = 0.0f;

    float afcOkTime = -1.0f, afcErrTime = -1.0f, tvmTime = -1.0f, doorTime = -1.0f, arrivalTime = -1.0f;
    uint32_t seenOk = 0, seenErr = 0, seenTvm = 0, seenDoor = 0, seenArr = 0;

    std::atomic<bool> running{false};
    std::thread thread;

    // Dedicated non-blocking Windows SAPI5 spoken PA announcement worker thread
    std::mutex ttsMutex;
    std::condition_variable ttsCv;
    std::string pendingAnnouncement;
    std::atomic<bool> ttsRunning{false};
    std::atomic<int> ttsVolume{85};
    std::thread ttsThread;

#ifdef _WIN32
    HWAVEOUT hWaveOut = nullptr;
    HANDLE waveEvent = nullptr;
    WAVEHDR headers[NUM_BUFS]{};
    int16_t buffers[NUM_BUFS][BUF_FRAMES * CHANNELS]{};
#endif

    void fill(int16_t* out, int frames) {
        AudioState st;
        uint32_t ok, err, tvm, dr, arr;
        {
            std::lock_guard<std::mutex> lock(mutex);
            st = state;
            ok = trgAfcOk; err = trgAfcErr; tvm = trgTvm; dr = trgDoor; arr = trgArrival;
        }
        if (ok != seenOk) { seenOk = ok; afcOkTime = 0.0f; }
        if (err != seenErr) { seenErr = err; afcErrTime = 0.0f; }
        if (tvm != seenTvm) { seenTvm = tvm; tvmTime = 0.0f; }
        if (dr != seenDoor) { seenDoor = dr; doorTime = 0.0f; }
        if (arr != seenArr) { seenArr = arr; arrivalTime = 0.0f; }

        const float speedNorm = MathUtils::clamp(st.trainSpeed / Config::TRAIN_CRUISE_SPEED, 0.0f, 1.2f);
        // Authentic modern Metro VVVF inverter frequency ramp (rises musically as metro accelerates!)
        const float vvvfFreq = 190.0f + speedNorm * 580.0f + (st.trainBraking ? -40.0f : 35.0f);

        for (int i = 0; i < frames; ++i) {
            smoothMaster += (st.master - smoothMaster) * 0.0025f;
            smoothTrain.l += (st.trainGain.l - smoothTrain.l) * 0.0025f;
            smoothTrain.r += (st.trainGain.r - smoothTrain.r) * 0.0025f;

            if (smoothMaster < 0.0002f) {
                out[i * 2] = 0;
                out[i * 2 + 1] = 0;
                continue;
            }

            float l = 0.0f, r = 0.0f;
            const float w = rng.next();

            // 1. Modern Electric VVVF Metro Traction Motor + Smooth Welded-Rail Viaduct Glide
            if ((smoothTrain.l + smoothTrain.r) > 0.001f && st.trainSpeed > 0.15f) {
                vvvfPhase1 += TWO_PI * vvvfFreq * INV_SR;
                if (vvvfPhase1 >= TWO_PI) vvvfPhase1 -= TWO_PI;
                vvvfPhase2 += TWO_PI * (vvvfFreq * 1.502f) * INV_SR; // fifth harmonic electric hum
                if (vvvfPhase2 >= TWO_PI) vvvfPhase2 -= TWO_PI;

                // Inverter whine strongest during acceleration & regenerative braking (0.5..18 m/s)
                const float invEnv = MathUtils::clamp(st.trainSpeed / 3.0f, 0.0f, 1.0f) *
                                     (st.trainBraking ? 0.95f : (0.55f + 0.45f * (1.0f - speedNorm * 0.45f)));
                const float motor = (std::sin(vvvfPhase1) * 0.55f + std::sin(vvvfPhase2) * 0.25f) * 0.12f * invEnv;

                rollLp += (w - rollLp) * (0.055f + 0.05f * speedNorm);
                rollHp += (rollLp - rollHp) * 0.01f;
                const float glide = (rollLp - rollHp) * 0.36f * speedNorm;

                const float sig = motor + glide;
                l += sig * smoothTrain.l;
                r += sig * smoothTrain.r;
            }

            // 2. Dhaka Street Hum & High-Altitude Drone Wind
            cityLp += (w - cityLp) * 0.035f;
            windLp += (cityLp - windLp) * 0.025f;
            const float amb = cityLp * st.cityStreetGain + windLp * st.windGain;
            l += amb;
            r += amb;

            // 3. AFC Rapid Pass Accept Beep (crisp double-high beep)
            if (afcOkTime >= 0.0f) {
                const float t = afcOkTime;
                afcOkTime += INV_SR;
                const float env = (t < 0.09f || (t > 0.12f && t < 0.22f)) ? 1.0f : 0.0f;
                const float beep = std::sin(TWO_PI * 1760.0f * t) * 0.24f * env;
                l += beep; r += beep;
                if (afcOkTime > 0.25f) afcOkTime = -1.0f;
            }

            // 4. AFC Error Buzz
            if (afcErrTime >= 0.0f) {
                const float t = afcErrTime;
                afcErrTime += INV_SR;
                const float env = std::exp(-5.0f * t);
                const float buzz = std::tanh(std::sin(TWO_PI * 240.0f * t) * 2.2f) * 0.22f * env;
                l += buzz; r += buzz;
                if (afcErrTime > 0.35f) afcErrTime = -1.0f;
            }

            // 5. TVM Button Click
            if (tvmTime >= 0.0f) {
                const float t = tvmTime;
                tvmTime += INV_SR;
                const float click = std::sin(TWO_PI * 1120.0f * t) * std::exp(-35.0f * t) * 0.18f;
                l += click; r += click;
                if (tvmTime > 0.09f) tvmTime = -1.0f;
            }

            // 6. Metro Door-Closing Warning Chime (3 rhythmic beeps)
            if (doorTime >= 0.0f) {
                const float t = doorTime;
                doorTime += INV_SR;
                const float cyc = std::fmod(t, 0.34f);
                const float env = (cyc < 0.15f) ? std::exp(-6.0f * cyc) : 0.0f;
                const float chime = (std::sin(TWO_PI * 987.77f * t) * 0.65f +
                                     std::sin(TWO_PI * 1318.51f * t) * 0.35f) * 0.22f * env;
                l += chime; r += chime;
                if (doorTime > 1.05f) doorTime = -1.0f;
            }

            // 7. Station Arrival 3-Note Jingle (E5 - G#5 - B5)
            if (arrivalTime >= 0.0f) {
                const float t = arrivalTime;
                arrivalTime += INV_SR;
                static constexpr float NOTES[3] = {659.25f, 830.61f, 987.77f};
                static constexpr float STARTS[3] = {0.0f, 0.22f, 0.44f};
                float sum = 0.0f;
                for (int n = 0; n < 3; ++n) {
                    const float dt = t - STARTS[n];
                    if (dt >= 0.0f && dt < 0.9f) {
                        sum += std::sin(TWO_PI * NOTES[n] * dt) * std::min(1.0f, dt / 0.015f) * std::exp(-4.2f * dt);
                    }
                }
                l += sum * 0.18f;
                r += sum * 0.18f;
                if (arrivalTime > 1.45f) arrivalTime = -1.0f;
            }

            const float outL = std::tanh(l * smoothMaster * 1.1f);
            const float outR = std::tanh(r * smoothMaster * 1.1f);
            out[i * 2]     = static_cast<int16_t>(MathUtils::clamp(outL * 32000.0f, -32767.0f, 32767.0f));
            out[i * 2 + 1] = static_cast<int16_t>(MathUtils::clamp(outR * 32000.0f, -32767.0f, 32767.0f));
        }
    }

#ifdef _WIN32
    void ttsLoop() {
        if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return;
        ISpVoice* voice = nullptr;
        const HRESULT hr = CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_ISpVoice,
                                            reinterpret_cast<void**>(&voice));
        if (FAILED(hr) || !voice) {
            CoUninitialize();
            return;
        }

        // Explicitly select a Windows Female voice (e.g. Microsoft Zira Desktop) just like real Dhaka Metro PA!
        ISpObjectTokenCategory* cat = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_SpObjectTokenCategory, nullptr, CLSCTX_ALL,
                                       IID_ISpObjectTokenCategory, reinterpret_cast<void**>(&cat))) && cat) {
            if (SUCCEEDED(cat->SetId(SPCAT_VOICES, FALSE))) {
                IEnumSpObjectTokens* en = nullptr;
                if (SUCCEEDED(cat->EnumTokens(L"Gender=Female", nullptr, &en)) && en) {
                    ISpObjectToken* tok = nullptr;
                    ULONG fetched = 0;
                    if (SUCCEEDED(en->Next(1, &tok, &fetched)) && fetched == 1 && tok) {
                        voice->SetVoice(tok);
                        tok->Release();
                    }
                    en->Release();
                }
            }
            cat->Release();
        }
        voice->SetRate(-1); // calm, clear female Dhaka Metro Rail PA cadence

        while (ttsRunning.load(std::memory_order_relaxed)) {
            std::string phrase;
            {
                std::unique_lock<std::mutex> lock(ttsMutex);
                ttsCv.wait(lock, [this]() {
                    return !ttsRunning.load(std::memory_order_relaxed) || !pendingAnnouncement.empty();
                });
                if (!ttsRunning.load(std::memory_order_relaxed)) break;
                phrase = std::move(pendingAnnouncement);
                pendingAnnouncement.clear();
            }
            if (!phrase.empty()) {
                const int wlen = MultiByteToWideChar(CP_UTF8, 0, phrase.c_str(), -1, nullptr, 0);
                if (wlen > 0) {
                    std::wstring wtext(static_cast<size_t>(wlen), L'\0');
                    MultiByteToWideChar(CP_UTF8, 0, phrase.c_str(), -1, &wtext[0], wlen);
                    voice->SetVolume(static_cast<USHORT>(MathUtils::clamp(ttsVolume.load(), 0, 100)));
                    voice->Speak(wtext.c_str(), SPF_ASYNC | SPF_PURGEBEFORESPEAK | SPF_IS_XML, nullptr);
                }
            }
        }

        voice->Speak(L"", SPF_PURGEBEFORESPEAK, nullptr);
        voice->Release();
        CoUninitialize();
    }

    void loop() {
        while (running.load(std::memory_order_relaxed)) {
            WaitForSingleObject(waveEvent, 35);
            if (!running.load(std::memory_order_relaxed)) break;
            for (int b = 0; b < NUM_BUFS; ++b) {
                if ((headers[b].dwFlags & WHDR_DONE) != 0) {
                    fill(buffers[b], BUF_FRAMES);
                    waveOutWrite(hWaveOut, &headers[b], sizeof(WAVEHDR));
                }
            }
        }
    }
#endif
};

SoundSystem::SoundSystem() : impl_(std::make_unique<Impl>()) {}
SoundSystem::~SoundSystem() { shutdown(); }

void SoundSystem::initialize(bool startMuted) {
    muted_ = startMuted;
#ifdef _WIN32
    impl_->waveEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    if (!impl_->waveEvent) return;
    WAVEFORMATEX wfx{};
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = CHANNELS;
    wfx.nSamplesPerSec = SR;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = static_cast<WORD>(wfx.nChannels * (wfx.wBitsPerSample / 8));
    wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;

    if (waveOutOpen(&impl_->hWaveOut, WAVE_MAPPER, &wfx,
                    reinterpret_cast<DWORD_PTR>(impl_->waveEvent), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        CloseHandle(impl_->waveEvent);
        impl_->waveEvent = nullptr;
        available_ = false;
        return;
    }
    for (int b = 0; b < NUM_BUFS; ++b) {
        std::fill_n(impl_->buffers[b], BUF_FRAMES * CHANNELS, static_cast<int16_t>(0));
        impl_->headers[b] = {};
        impl_->headers[b].lpData = reinterpret_cast<LPSTR>(impl_->buffers[b]);
        impl_->headers[b].dwBufferLength = static_cast<DWORD>(BUF_FRAMES * CHANNELS * sizeof(int16_t));
        waveOutPrepareHeader(impl_->hWaveOut, &impl_->headers[b], sizeof(WAVEHDR));
        waveOutWrite(impl_->hWaveOut, &impl_->headers[b], sizeof(WAVEHDR));
    }
    impl_->running.store(true, std::memory_order_release);
    impl_->thread = std::thread([this]() { impl_->loop(); });
    impl_->ttsRunning.store(true, std::memory_order_release);
    impl_->ttsThread = std::thread([this]() { impl_->ttsLoop(); });
    available_ = true;
#endif
}

void SoundSystem::shutdown() {
#ifdef _WIN32
    if (!impl_) return;
    if (impl_->ttsRunning.exchange(false, std::memory_order_acq_rel)) {
        impl_->ttsCv.notify_all();
        if (impl_->ttsThread.joinable()) impl_->ttsThread.join();
    }
    if (impl_->running.exchange(false, std::memory_order_acq_rel)) {
        if (impl_->waveEvent) SetEvent(impl_->waveEvent);
        if (impl_->thread.joinable()) impl_->thread.join();
    }
    if (impl_->hWaveOut) {
        waveOutReset(impl_->hWaveOut);
        for (int b = 0; b < NUM_BUFS; ++b) {
            if ((impl_->headers[b].dwFlags & WHDR_PREPARED) != 0) {
                waveOutUnprepareHeader(impl_->hWaveOut, &impl_->headers[b], sizeof(WAVEHDR));
            }
        }
        waveOutClose(impl_->hWaveOut);
        impl_->hWaveOut = nullptr;
    }
    if (impl_->waveEvent) {
        CloseHandle(impl_->waveEvent);
        impl_->waveEvent = nullptr;
    }
#endif
    available_ = false;
}

void SoundSystem::toggleMute() { muted_ = !muted_; }

void SoundSystem::adjustVolume(float delta) {
    masterVolume_ = MathUtils::clamp(masterVolume_ + delta, 0.0f, 1.0f);
    if (masterVolume_ > 0.01f) muted_ = false;
}

void SoundSystem::update(const GameManager& game, const Camera& camera, const SoundEvents& events,
                         bool paused, float) {
    if (!available_ || !impl_) return;

    const MetroTrain& tr = game.getFocusTrain();
    const Vec3 camPos = camera.getPosition();
    const Vec3 camRight = camera.getRight();

    AudioState next;
    next.master = (muted_ || paused) ? 0.0f : masterVolume_;
    next.trainSpeed = tr.getSpeed();
    next.trainBraking = tr.isBraking();
    next.onTrain = game.getPlayer().isOnTrain();
    next.trainGain = next.onTrain ? Stereo{0.72f, 0.72f}
                                  : spatialize(tr.getCenterPosition(), camPos, camRight, 55.0f, 380.0f);
    const float streetProximity = MathUtils::clamp(1.0f - camPos.y / 32.0f, 0.0f, 1.0f);
    next.cityStreetGain = 0.045f * streetProximity;
    next.windGain = 0.025f + 0.055f * MathUtils::clamp(camPos.y / 140.0f, 0.0f, 1.0f);

    std::lock_guard<std::mutex> lock(impl_->mutex);
    impl_->state = next;
    if (events.afcBeepOk) ++impl_->trgAfcOk;
    if (events.afcBeepError) ++impl_->trgAfcErr;
    if (events.tvmClick) ++impl_->trgTvm;
    if (events.doorChime) ++impl_->trgDoor;
    if (events.stationArrivalChime) ++impl_->trgArrival;

    if (!events.announcementText.empty() && !muted_ && !paused) {
        impl_->ttsVolume.store(static_cast<int>(masterVolume_ * 100.0f));
        {
            std::lock_guard<std::mutex> tlock(impl_->ttsMutex);
            impl_->pendingAnnouncement = events.announcementText;
        }
        impl_->ttsCv.notify_one();
    }
}
