#include "audio/take.hpp"
#include "world/paris.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace hmh;
using namespace hmh::audio;
int main() {
    const auto plan = spotTake();
    if (!std::ranges::is_sorted(plan, {}, &Cue::sample))
        return 1;
    std::array<unsigned, config::lastFrame + 1> landings{};
    std::array<unsigned, quay::crossings.size()> events{};
    std::array<bool, std::size(clips)> used{};
    for (const auto& cue : plan) {
        if (cue.sample >= duration || !(cue.level > 0 && cue.range > 0))
            return 2;
        used[unsigned(cue.sound)] = true;
        const bool foot = cue.source <= Anchor::hisRight;
        if (foot && cue.sound != Sound::land) {
            const auto frame = cue.sample / stride;
            const bool left = cue.source == Anchor::herLeft || cue.source == Anchor::hisLeft;
            if (cue.sample % stride || config::footPlant[frame] != (left ? 1 : 2))
                return 3;
            landings[frame] |= cue.source >= Anchor::hisLeft ? 1 : 2;
        }
        if ((cue.source == Anchor::jaw) != (cue.clip().bus == Bus::voice))
            return 4;
        if (cue.source != Anchor::obstacle)
            continue;
        const auto event = quay::crossings.at(cue.crossing);
        ++events[cue.crossing];
        if (event.prop == quay::Prop::piano) {
            // Both the end of the ratchet and the case onset meet the wheels.
            const double landing = double(event.frame) / config::hz - quay::leadSteps / config::cadence;
            const auto hit = cue.sample + (cue.sound == Sound::snap ? cue.clip().frames : 0);
            if (std::abs(landing * rate - hit) > .5)
                return 5;
        } else if (event.prop == quay::Prop::girder) {
            const double sweep = double(cue.sample) / rate + spot::beamCentre;
            const double ear = double(event.frame) / config::hz + config::link / config::takeSpeed;
            if (std::abs(sweep - ear) * rate > .5)
                return 6;
        } else if (cue.sample + cue.clip().frames / 2 != event.frame * stride)
            return 7;
    }
    for (unsigned i = 0; i < events.size(); ++i)
        if (events[i] != (quay::crossings[i].prop == quay::Prop::piano ? 2u : 1u))
            return 8;
    for (unsigned f = 1; f < config::lastFrame; ++f) {
        const bool plant = config::footPlant[f] && config::footPlant[f] != config::footPlant[f - 1];
        if (landings[f] != (plant ? 3u : 0u))
            return 9;
    }
    if (!std::ranges::all_of(used, [](bool covered) { return covered; }))
        return 10;
    std::cout << plan.size() << " cues for " << duration << " output frames at " << rate << " Hz\n";
}
