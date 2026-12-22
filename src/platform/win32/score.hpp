#pragma once
#include "sound.hpp"
#include "audio/live.hpp"
#include "save/preferences.hpp"
#include <algorithm>
#include <utility>

namespace hmh::audio {
// Reuse the same PCM library, bar queue and operation-set semantics as
// the recorded take. Effects and voice follow live world-space knots.
class StageSound final : private IXAudio2EngineCallback {
    using Channel = win::Channel;
    struct Spot {
        Channel source;
        unsigned serial{};
    };
    win::Apartment com;
    Microsoft::WRL::ComPtr<IXAudio2> device;
    std::unique_ptr<IXAudio2MasteringVoice,win::Destroy> master;
    Library session;
    std::vector<Stereo> music;
    Channel street, score;
    std::vector<Spot> pool;
    std::atomic<HRESULT> failure{S_OK};
    std::atomic<unsigned> tier{};
    Stream clock;
    unsigned first{}, last{};
    std::jthread writer;

    void STDMETHODCALLTYPE OnProcessingPassStart() override {}
    void STDMETHODCALLTYPE OnProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnCriticalError(HRESULT hr) override { failure=hr; }

    Channel make(WORD channels) {
        WAVEFORMATEX format{};
        format.wFormatTag=WAVE_FORMAT_IEEE_FLOAT;
        format.nChannels=channels;
        format.nSamplesPerSec=rate;
        format.wBitsPerSample=sizeof(float)*CHAR_BIT;
        format.nBlockAlign=WORD(sizeof(float)*channels);
        format.nAvgBytesPerSec=rate*format.nBlockAlign;
        IXAudio2SourceVoice* voice=nullptr;
        win::check(device->CreateSourceVoice(&voice,&format));
        return Channel(voice);
    }

    template <class T> void send(const Channel& channel,std::span<const T> data,bool final) {
        if (data.empty()) return;
        XAUDIO2_BUFFER buffer{};
        buffer.AudioBytes=UINT32(data.size_bytes());
        buffer.pAudioData=reinterpret_cast<const BYTE*>(data.data());
        if (final) buffer.Flags=XAUDIO2_END_OF_STREAM;
        win::check(channel->SubmitSourceBuffer(&buffer));
    }

    void fill(unsigned playhead) {
        clock.fill(playhead,tier.load(),[&](const Bar& bar,unsigned start){
            renderBar(std::span(music).subspan(bar.first,bar.end-bar.first),session,bar);
            send(score,std::span<const Stereo>(music).subspan(start,bar.end-start),bar.end==music.size());
        });
    }

    void stream(std::stop_token stop) noexcept {
        try {
            while (!stop.stop_requested() && SUCCEEDED(failure.load())) {
                XAUDIO2_VOICE_STATE state{};
                street->GetState(&state);
                if (!state.BuffersQueued) break;
                fill(first+unsigned(state.SamplesPlayed));
                std::this_thread::sleep_for(std::chrono::duration<double,std::milli>(timing::interval));
            }
        } catch (...) { failure=E_FAIL; }
    }

    void start(const Live& mix) {
        first=mix.sample;
        last=0;
        clock.seek(first,mix.tier);
        street=make(2);
        score=make(2);
        send(street,std::span<const Stereo>(session.bed).subspan(first,music.size()-first),true);
        fill(first);
    }

    Spot& freeSpot() {
        for (auto& spot:pool) {
            XAUDIO2_VOICE_STATE state{};
            spot.source->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if (!state.BuffersQueued) return spot;
        }
        return pool.emplace_back(Spot{make(1)});
    }

    void sound(const Point& point,unsigned sample,const ui::Preferences& mix,UINT32 group) {
        const auto& k=point.knot;
        const auto clip=clips[unsigned(point.sound)];
        const bool create=point.serial>last;
        const auto found=std::ranges::find(pool,point.serial,&Spot::serial);
        if (!create && found==pool.end()) return;
        Spot& slot=create ? freeSpot() : *found;
        const auto& node=slot.source;
        const auto d=glm::length(k.relative);
        const auto gains=pan(d>0 ? k.relative.x/d : 0);
        const float matrix[]{gains.left,gains.right};
        const auto level=clip.bus==Bus::voice ? mix.voice : mix.effects;
        if (create) {
            win::check(node->Stop());
            // Silence and the isolated sample share a source. Never carry
            // pitch changes across two adjacent clips in the mono bank.
            static constexpr float silence[lookahead]{};
            if (point.arrival>sample) {
                auto delay=point.arrival-sample;
                while (delay) {
                    const auto n=std::min(lookahead,delay);
                    send(node,std::span<const float>(silence,n),false);
                    delay-=n;
                }
            }
            const auto skip=unsigned(k.cursor);
            send(node,std::span<const float>(session.bank).subspan(clip.offset+skip,clip.frames-skip),true);
            slot.serial=last=point.serial;
        }
        win::check(node->SetVolume(level*k.amplitude,group));
        win::check(node->SetFrequencyRatio(k.ratio,group));
        win::check(node->SetOutputMatrix(master.get(),1,2,matrix,group));
        if (create) win::check(node->Start(0,group));
    }

public:
    explicit StageSound(const std::filesystem::path& folder,bool journey,bool desert,bool city,bool coast,bool inland,bool river,bool ice,bool finale)
        :session(folder,journey,desert,city,coast,inland,river,ice,finale),music(lengthFor(journey,desert,city,coast,inland,river,ice,finale)),clock(journey,desert,city,coast,inland,river,ice,finale) {
        win::check(XAudio2Create(device.GetAddressOf()));
        IXAudio2MasteringVoice* voice=nullptr;
        win::check(device->CreateMasteringVoice(&voice,2,rate));
        master.reset(voice);
        pool.reserve(std::size(clips));
        for (const auto& clip:clips) pool.push_back(Spot{make(1)});
        win::check(device->RegisterForCallbacks(this));
    }
    ~StageSound() {
        stop();
        device->UnregisterForCallbacks(this);
    }
    void stop() {
        writer=std::jthread{};
        street.reset();
        score.reset();
        for (auto& slot:pool) if (slot.serial) {
            slot.source->Stop();
            slot.source->FlushSourceBuffers();
            slot.serial=0;
        }
    }
    void update(const Live& mix,const ui::Preferences& prefs) {
        win::check(failure.load());
        const bool begin=!street;
        tier=mix.tier;
        if (begin) start(mix);
        constexpr UINT32 group=XAUDIO2_COMMIT_NOW+1;
        const auto levels=mix.levels;
        win::check(street->SetVolume(prefs.effects*levels.ambience,group));
        win::check(score->SetVolume(prefs.music*levels.music,group));
        win::check(master->SetVolume(levels.master,group));
        for (const auto& point:mix.points) sound(point,mix.sample,prefs,group);
        if (begin) {
            win::check(street->Start(0,group));
            win::check(score->Start(0,group));
        }
        win::check(device->CommitChanges(group));
        if (begin) writer=std::jthread([this](std::stop_token token){stream(token);});
    }
};
} // namespace hmh::audio
