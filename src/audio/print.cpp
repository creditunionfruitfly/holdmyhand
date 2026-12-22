#include "print.hpp"
#include <bit>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <numbers>
#include <iterator>
#include <stdexcept>
#include <string_view>

namespace hmh::audio {
namespace {
using std::filesystem::path;

std::vector<std::int16_t> load(const path& file, unsigned frames, unsigned channels) {
    static_assert(std::endian::native == std::endian::little);
    std::ifstream in(file, std::ios::binary | std::ios::ate);
    constexpr unsigned head = 44;
    const auto bytes = frames * channels * 2;
    const auto fail = [&] {
        throw std::runtime_error("Expected signed 16-bit PCM in " + file.filename().string());
    };
    if (!in || in.tellg() != std::streamoff(bytes + head))
        fail();
    char header[head];
    if (!in.seekg(0).read(header, head))
        fail();
    const auto u16 = [&](unsigned i) {
        return unsigned(std::uint8_t(header[i])) | unsigned(std::uint8_t(header[i + 1])) << 8;
    };
    const auto u32 = [&](unsigned i) { return u16(i) | (u16(i + 2) << 16); };
    const std::string_view h(header, head);
    if (h.substr(0, 4) != "RIFF" || h.substr(8, 8) != "WAVEfmt " || h.substr(36, 4) != "data" ||
        u32(4) != bytes + head - 8 || u32(16) != 16 || u16(20) != 1 || u16(22) != channels ||
        u32(24) != rate || u32(28) != rate * channels * 2 || u16(32) != channels * 2 || u16(34) != 16 ||
        u32(40) != bytes)
        fail();
    std::vector<std::int16_t> pcm(frames * channels);
    if (!in.read(reinterpret_cast<char*>(pcm.data()), bytes))
        fail();
    return pcm;
}

constexpr float decode = 1.f / 32768;
void add(std::vector<Stereo>& dest, const path& file) {
    const auto pcm = load(file, unsigned(dest.size()), 2);
    for (unsigned i = 0; i < dest.size(); ++i)
        dest[i] += Stereo{pcm[2 * i] * decode, pcm[2 * i + 1] * decode};
}

void reflect(std::vector<Stereo>& samples) {
    // Filter the dry signal once. Reading the late samples back into
    // this delay line would turn the reflections into feedback.
    const float step = 1 - std::exp(-2 * std::numbers::pi_v<float> * float(room::soften) / rate);
    const auto left = pan(float(room::nearSide)) * float(room::nearWeight);
    const auto right = pan(float(room::farSide)) * float(room::farWeight);
    constexpr auto nearTap = unsigned(room::nearTime * rate + .5);
    constexpr auto farTap = unsigned(room::farTime * rate + .5);
    std::vector<float> dry(samples.size());
    float memory = 0;
    for (unsigned i = 0; i < samples.size(); ++i) {
        const auto p = samples[i];
        memory += step * ((p.left + p.right) * .5f - memory);
        dry[i] = memory;
        if (i >= nearTap)
            samples[i] += left * dry[i - nearTap];
        if (i >= farTap)
            samples[i] += right * dry[i - farTap];
    }
}

void place(std::vector<Stereo>& dest, const Voice& v, std::span<const float> bank) {
    const auto& clip = v.clip();
    if (clip.offset > bank.size() || clip.frames > bank.size() - clip.offset)
        throw std::invalid_argument("Missing cue samples");
    auto buffer = bank.subspan(clip.offset, clip.frames);
    for (unsigned t = v.arrival; t < dest.size(); ++t) {
        const auto k = read(v, t - v.arrival);
        const unsigned i = unsigned(k.cursor);
        if (i >= buffer.size())
            break;
        const float f = std::lerp(buffer[i], i + 1 < buffer.size() ? buffer[i + 1] : 0, k.cursor - i);
        const float d = glm::length(k.relative);
        dest[t] += pan(d > 0 ? k.relative.x / d : 0) * (k.amplitude * f);
    }
}
} // namespace

Stereo pan(float x) {
    const auto u = std::clamp(x, -1.f, 1.f) * .5f;
    return {std::sqrt(.5f - u), std::sqrt(.5f + u)};
}

std::vector<Stereo> readStem(const path& file,unsigned frames) {
    std::vector<Stereo> out(frames);
    add(out,file);
    return out;
}

Library::Library(const path& folder,bool journey,bool desert,bool city,bool coast,bool inland,bool river,bool ice,bool finale)
    : bed((journey || desert || city || coast || inland || river || ice || finale) ? lengthFor(journey,desert,city,coast,inland,river,ice,finale) : bedLength) {
    static_assert(bedLength >= duration && journeyLength>bedLength && roadLength>journeyLength && cityLength>roadLength && coastLength>cityLength && creekLength>coastLength && pierLength>creekLength && shelfLength>pierLength && flightLength>shelfLength);
    const auto append=[&](const char* name,unsigned length){
        const auto samples=load(folder/name,length,1);
        std::ranges::transform(samples,std::back_inserter(bank),[](auto n){return n*decode;});
    };
    // Each route uses all preceding cues and scores and just its own
    // stereo print. Keep the mono banks in the generated clip order.
    struct Bank {
        const Tier* music;
        const char *cues, *air;
        unsigned frames;
    };
    constexpr Bank banks[]{
        {tiers,bankFile,bedFile,sharedFrames},
        {templeTiers,lockFile,waterFile,lockFrames},
        {roadTiers,sandFile,windFile,sandFrames},
        {cityTiers,streetFile,rainFile,streetFrames},
        {coastTiers,motionFile,coastFile,motionFrames},
        {creekTiers,crossingFile,bushFile,crossingFrames},
        {pierTiers,riverFile,nightFile,riverFrames},
        {shelfTiers,floeFile,shelfFile,floeFrames},
        // One bank for the full descent. The two later acts change
        // orchestration without fetching or appending any cues twice.
        {skyTiers,chuteFile,breezeFile,chuteFrames},
        {stationTiers,nullptr,breezeFile,0},
        {homeTiers,nullptr,breezeFile,0}
    };
    static_assert(std::size(banks)==arrangements);
    const unsigned count=scoreCount(journey,desert,city,coast,inland,river,ice,finale);
    for(unsigned i=0;i<count;++i) if(banks[i].cues) append(banks[i].cues,banks[i].frames);
    add(bed,folder/banks[count-1].air);
    for(unsigned i=0;i<count*paceCount;++i) {
        const auto& tier=banks[i/paceCount].music[i%paceCount];
        music[i].resize(tier.bar*bars);
        for (const auto name:tier.files) add(music[i],folder/name);
    }
}

Print::Print(const Library& session, const Plan& plan) : effects(duration), voice(duration) {
    for (const auto& v : plan.voices)
        place(v.clip().bus == Bus::voice ? voice : effects, v, session.bank);
    reflect(effects);
    reflect(voice);
    for (unsigned i = 0; i < duration; ++i) {
        const auto m = automation(plan, i);
        effects[i] = (effects[i] + session.bed[i] * m.ambience) * m.master;
        voice[i] = voice[i] * m.master;
    }
}

void renderBar(std::span<Stereo> out, const Library& session, const Bar& bar) {
    if (out.size() != bar.end - bar.first || bar.end > session.bed.size())
        throw std::invalid_argument("Expected one bar of output");
    const auto& current = session.music.at(bar.tier);
    const auto& previous = session.music.at(bar.previous);
    for (unsigned i = 0; i < out.size(); ++i) {
        auto value = current.at(bar.offset() + i);
        if (bar.crossing()) {
            // Both instruments play this bar at the incoming tempo.
            // If tempo changes too, retain the first attack of the old take.
            auto from=session.music.at(bar.outgoing()).at(bar.offset()+i);
            if (bar.previous!=bar.outgoing() && i<overlap) {
                const auto a=float(i)/overlap;
                from=previous.at(bar.former()+i)*(1-a)+from*a;
            }
            const float u=float(i)/bar.fade();
            value=from*std::sqrt(1-u)+value*std::sqrt(u);
        } else if (bar.change() && i < overlap) {
            const float u = glm::smoothstep(0.f, float(overlap), float(i));
            value = previous.at(bar.former() + i) * (1 - u) + value * u;
        }
        out[i] = value;
    }
}

void renderBar(std::span<Stereo> out, const Library& session, const Plan& plan, const Bar& bar) {
    renderBar(out,session,bar);
    for (unsigned i=0;i<out.size();++i) {
        const auto m = automation(plan, bar.first + i);
        out[i] = out[i] * (m.music * m.master);
    }
}
} // namespace hmh::audio
