#pragma once
#include "audio-plan.hpp"
#include "config.hpp"
#include <vector>

namespace hmh::audio {
static_assert(rate % config::hz == 0);
constexpr unsigned stride = rate / config::hz;
constexpr unsigned duration = stride * (config::lastFrame + 1);

enum class Anchor { herLeft, herRight, hisLeft, hisRight, hands, skid, jaw, obstacle };
struct Cue {
    Sound sound;
    Anchor source;
    unsigned sample;
    float level;
    float range;
    unsigned crossing;
    unsigned flight{};

    const Clip& clip() const { return clips[unsigned(sound)]; }
};

unsigned sampleAt(double seconds);
float gain(double db);
Sound cycle(Sound first, Sound last, unsigned n);
enum class Footing { paving, sand, water, boards, gravel, granite, jetty, firn, glass };
void stepPair(std::vector<Cue>& result, unsigned sample, unsigned foot, unsigned step,
              bool landing, bool rising,Footing ground=Footing::paving);
std::vector<Cue> spotTake();
} // namespace hmh::audio
