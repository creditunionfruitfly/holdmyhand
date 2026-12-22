#include "clock.hpp"
#include <stdexcept>
#include <cmath>

namespace hmh::audio {
Clock::Clock(unsigned tier,bool journey,bool desert,bool city,bool coast,bool inland,bool river,bool ice,bool finale)
    : length(lengthFor(journey,desert,city,coast,inland,river,ice,finale)),available(paceCount*scoreCount(journey,desert,city,coast,inland,river,ice,finale)) {
    request(tier, 0);
}

unsigned Clock::request(unsigned tier, unsigned writable) {
    if (tier >= available)
        throw std::out_of_range("No such score tier");
    unsigned i = 0;
    while (i < count && list[i].first < writable)
        ++i;
    const unsigned start = i ? list[i - 1].end : 0;
    if (start >= length)
        return length;
    unsigned cursor = start;
    while (cursor < length) {
        const unsigned end = std::min(cursor + tiers[tier%paceCount].bar, length);
        list[i] = {cursor, end, i % bars, tier, i ? list[i - 1].tier : tier};
        cursor = end;
        ++i;
    }
    count = i;
    return start;
}

const Bar& Clock::at(unsigned playhead) const {
    if (playhead >= length)
        throw std::out_of_range("Score finished");
    auto i = std::ranges::upper_bound(sequence(), playhead, {}, &Bar::first);
    return *std::prev(i);
}

Knot read(const Voice& voice, unsigned age) {
    if (voice.curve.empty())
        throw std::invalid_argument("Missing source trajectory");
    const auto index = age / stride;
    if (index >= voice.curve.size() - 1)
        return voice.curve.back();
    const auto& a = voice.curve[index];
    const auto& b = voice.curve[index + 1];
    const auto n = age % stride;
    const float t = float(n) / stride;
    // Integrate the pitch ramp. Interpolating cursor positions instead
    // would give each segment a constant rate and step at every knot.
    const float ratio = std::lerp(a.ratio, b.ratio, t);
    return {glm::mix(a.relative, b.relative, t), std::lerp(a.amplitude, b.amplitude, t), ratio,
            a.cursor + n * .5f * (a.ratio + ratio)};
}

Levels automation(const Plan& plan, unsigned sample) {
    if (sample >= duration)
        return plan.levels.back();
    const auto index = sample / stride;
    const auto& a = plan.levels[index];
    const auto& b = plan.levels[index + 1];
    const float t = float(sample % stride) / stride;
    return {std::lerp(a.music, b.music, t), std::lerp(a.ambience, b.ambience, t),
            std::lerp(a.master, b.master, t)};
}
} // namespace hmh::audio
