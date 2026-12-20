#pragma once
#include "audio/print.hpp"
#include <windows.h>
#include <objbase.h>
#include <wrl/client.h>
#include <mmreg.h>
#include <xaudio2.h>
#include <climits>
#include <cmath>
#include <stdexcept>
#include <atomic>
#include <thread>
#include <chrono>
#include <iostream>
#include <memory>

namespace hmh::audio {
namespace win {
inline void check(HRESULT hr) {
    if (FAILED(hr))
        throw std::runtime_error("XAudio2 error " + std::to_string(hr));
}
struct Apartment {
    Apartment() { check(CoInitializeEx(nullptr, COINIT_MULTITHREADED)); }
    ~Apartment() { CoUninitialize(); }
};
struct Destroy {
    void operator()(IXAudio2Voice* voice) const { voice->DestroyVoice(); }
};
using Channel = std::unique_ptr<IXAudio2SourceVoice, Destroy>;

struct Take {
    Plan plan;
    Print stereo;
    Take(const Library& lib, rig::Performance& actors, bool right) : plan(actors, right), stereo(lib, plan) {}
};
} // namespace win

// Only used by the opt-in, recorded Paris performance. Keep every PCM
// buffer alive until its source voice is gone. The score owns a separate
// voice so the next bar can still be changed after the take has started.
class Playback final : private IXAudio2EngineCallback {
    win::Apartment com;
    Microsoft::WRL::ComPtr<IXAudio2> device;
    std::unique_ptr<IXAudio2MasteringVoice, win::Destroy> output;
    Library session;
    std::unique_ptr<win::Take> takes[2];
    win::Take* take = nullptr;
    std::vector<Stereo> music;
    std::array<std::array<Stereo, overlap>, 3> attacks;
    std::array<unsigned, 3> volumes{};
    std::array<win::Channel, 3> sources;
    unsigned first = 0;
    std::atomic<unsigned> tier{takeTier};
    std::atomic<HRESULT> failure{S_OK};
    Stream score;
    std::jthread writer;
    void STDMETHODCALLTYPE OnProcessingPassStart() override {}
    void STDMETHODCALLTYPE OnProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnCriticalError(HRESULT hr) override { failure = hr; }
    static constexpr unsigned index(Bus bus) { return static_cast<unsigned>(bus); }

    unsigned position() const {
        XAUDIO2_VOICE_STATE state{};
        sources[index(Bus::effects)]->GetState(&state);
        // END_OF_STREAM clears the hardware counter when the queue empties.
        return state.BuffersQueued ? std::min(duration, first + unsigned(state.SamplesPlayed)) : duration;
    }
    void submit(Bus bus, std::span<const Stereo> data, unsigned from, unsigned end) {
        const auto slot = index(bus);
        auto send = [&](std::span<const Stereo> input, bool last) {
            XAUDIO2_BUFFER buffer{};
            buffer.AudioBytes = UINT32(input.size_bytes());
            buffer.pAudioData = reinterpret_cast<const BYTE*>(input.data());
            if (last)
                buffer.Flags = XAUDIO2_END_OF_STREAM;
            win::check(sources[slot]->SubmitSourceBuffer(&buffer));
        };
        if (from < first + overlap && first) {
            const auto until = std::min(first + overlap, end);
            for (unsigned n = from; n < until; ++n)
                attacks[slot][n - first] = data[n] * (float(n - first) / overlap);
            send(std::span(attacks[slot]).subspan(from - first, until - from), until == duration);
            from = until;
        }
        if (from < end)
            send(data.subspan(from, end - from), end == duration);
    }
    void fill(unsigned now) {
        score.fill(now, tier.load(), [&](const Bar& bar, unsigned start) {
            renderBar(std::span(music).subspan(bar.first, bar.end - bar.first), session, take->plan, bar);
            submit(Bus::score, music, start, bar.end);
        });
    }
    void stream(std::stop_token stop) noexcept {
        try {
            while (!stop.stop_requested() && SUCCEEDED(failure.load())) {
                const unsigned now = position();
                if (now >= duration)
                    break;
                fill(now);
                std::this_thread::sleep_for(std::chrono::duration<double, std::milli>(timing::interval));
            }
        } catch (...) {
            failure = E_FAIL;
        }
    }
    void volume(unsigned slot) {
        if (sources[slot])
            win::check(sources[slot]->SetVolume(float(level::monitor[volumes[slot]])));
    }

  public:
    explicit Playback(const std::filesystem::path& assets) : session(assets), music(duration) {
        win::check(XAudio2Create(device.GetAddressOf()));
        IXAudio2MasteringVoice* master = nullptr;
        win::check(device->CreateMasteringVoice(&master));
        output.reset(master);
        win::check(device->RegisterForCallbacks(this));
    }
    ~Playback() {
        stop();
        device->UnregisterForCallbacks(this);
    }
    void stop() {
        writer = std::jthread{};
        for (auto& channel : sources)
            channel.reset();
    }
    void play(rig::Performance& actors, bool right, double frame) {
        stop();
        win::check(failure.load());
        first = std::min(duration - 1, unsigned(std::round(frame * stride)));
        if (!takes[right])
            takes[right] = std::make_unique<win::Take>(session, actors, right);
        take = takes[right].get();

        WAVEFORMATEX format{};
        format.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
        format.nChannels = sizeof(Stereo) / sizeof(float);
        format.nSamplesPerSec = rate;
        format.nAvgBytesPerSec = rate * sizeof(Stereo);
        format.nBlockAlign = sizeof(Stereo);
        format.wBitsPerSample = sizeof(float) * CHAR_BIT;
        for (unsigned i = 0; i < sources.size(); ++i) {
            IXAudio2SourceVoice* voice = nullptr;
            win::check(device->CreateSourceVoice(&voice, &format, XAUDIO2_VOICE_NOPITCH));
            sources[i].reset(voice);
            volume(i);
        }
        score.seek(first, tier.load());
        submit(Bus::effects, take->stereo.effects, first, duration);
        submit(Bus::voice, take->stereo.voice, first, duration);
        fill(first);
        // One operation set guarantees all three voices share sample zero.
        constexpr UINT32 together = XAUDIO2_COMMIT_NOW + 1;
        for (auto& channel : sources)
            win::check(channel->Start(0, together));
        win::check(device->CommitChanges(together));
        writer = std::jthread([this](std::stop_token token) { stream(token); });
    }
    double frame() const {
        win::check(failure.load());
        return double(position()) / stride;
    }
    void tempo() {
        const auto next = unsigned((tier.load() + 1) % std::size(tiers));
        tier = next;
        std::cout << "Requested tempo tier " << next << std::endl;
    }
    void adjust(unsigned slot) {
        auto& value = volumes.at(slot);
        value = unsigned((value + 1) % std::size(level::monitor));
        volume(slot);
        constexpr const char* names[]{"Effects", "Voice", "Music"};
        std::cout << names[slot] << " level " << level::monitor[value] << std::endl;
    }
};
} // namespace hmh::audio
