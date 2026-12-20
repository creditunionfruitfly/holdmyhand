#pragma once
#include "spatial.hpp"
#include <algorithm>
#include <span>

namespace hmh::audio {
consteval unsigned shortestBar() {
    unsigned shortest = duration;
    for (const auto& tier : tiers)
        shortest = std::min(shortest, tier.bar);
    return shortest;
}
inline constexpr unsigned lookahead = unsigned(timing::lookahead * rate / 1000);
inline constexpr unsigned overlap = unsigned(timing::fadeIn * rate);
static_assert(overlap < shortestBar() && overlap > 0);

// Absolute output times. Read the corresponding bar in the score, even
// across a tempo change. The previous print overlaps for one attack.
struct Bar {
    unsigned first, end, number, tier, previous;
    unsigned offset() const { return number * tiers[tier].bar; }
    unsigned former() const { return number * tiers[previous].bar; }
    bool change() const { return previous != tier; }
};

class Clock {
    std::array<Bar, (duration + shortestBar() - 1) / shortestBar()> list{};
    unsigned count = 0;

  public:
    explicit Clock(unsigned tier = takeTier);
    std::span<const Bar> sequence() const { return {list.data(), count}; }
    const Bar& at(unsigned playhead) const;
    // Returns the actual switch sample, or duration if the last downbeat
    // is already queued. Samples before writable can never be rewritten.
    unsigned request(unsigned tier, unsigned writable);
};

// An output voice owns every submitted sample until playback stops.
// Request tempo changes only on bars the device does not own yet.
class Stream {
    Clock clock;
    unsigned queued = 0, wanted = takeTier;

  public:
    void seek(unsigned sample, unsigned tier) {
        queued = sample;
        if (!sample || wanted != tier)
            clock.request(tier, 0);
        wanted = tier;
    }
    template <class Submit> void fill(unsigned now, unsigned tier, Submit submit) {
        if (tier != wanted) {
            clock.request(tier, std::max(now + lookahead, queued));
            wanted = tier;
        }
        queued = std::max(queued, now);
        while (queued < duration && queued < now + lookahead) {
            const auto& bar = clock.at(queued);
            submit(bar, queued);
            queued = bar.end;
        }
    }
};

Knot read(const Voice& voice, unsigned age);
Levels automation(const Plan& plan, unsigned playhead);
} // namespace hmh::audio
