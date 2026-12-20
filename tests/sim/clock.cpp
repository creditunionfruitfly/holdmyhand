#include "audio/clock.hpp"
#include <iostream>
#include <stdexcept>
#include <limits>
#include <cmath>
using namespace hmh::audio;

namespace {
void require(bool test, const char* message) {
    if (!test)
        throw std::runtime_error(message);
}

void validate(const Clock& clock) {
    unsigned position = 0, number = 0;
    for (const auto& bar : clock.sequence()) {
        require(bar.first == position && bar.first < bar.end, "missed a sample");
        require(bar.number == number % bars, "musical phrase restarted");
        require(&bar == &clock.at(bar.first) && &bar == &clock.at(bar.end - 1), "seek to bar");
        require(bar.offset() + bar.end - bar.first <= tiers[bar.tier].bar * bars, "overread");
        require(bar.former() + overlap <= tiers[bar.previous].bar * bars, "overread on switch");
        position = bar.end;
        ++number;
    }
    require(position == duration, "missing last bar");
}
} // namespace

int main() try {
    for (unsigned i = 0; i < std::size(tiers); ++i) {
        Clock clock(i);
        validate(clock);
        const auto first = tiers[i].bar;
        const auto next = (i + 1) % std::size(tiers);
        // The last sample that can change the next bar, then a late request.
        require(clock.request(next, first) == first && clock.at(first).change(), "late switch");
        const auto boundary = first + tiers[next].bar;
        require(clock.request(i, first + 1) == boundary, "replaced queued audio");
        require(clock.at(boundary).former() == 2 * tiers[next].bar, "wrong outgoing bar");
        require(clock.at(boundary).offset() == 2 * tiers[i].bar, "wrong incoming bar");
        validate(clock);
        const auto tail = clock.sequence().back();
        require(clock.request(next, tail.first + 1) == duration, "changed trailing partial bar");
        validate(clock);
        try {
            (void)clock.at(duration);
            return 2;
        } catch (const std::out_of_range&) {
        }
    }
    Clock clock;
    // Feed an irregular audio clock with stalls longer than lookahead.
    // A delayed poll must never drag a downbeat to the update time.
    unsigned requests = 0;
    for (unsigned t = 0; t < duration; t += lookahead * (1 + requests % 3) + 1) {
        auto target = t + lookahead;
        auto start = clock.request(++requests % std::size(tiers), target);
        require(start >= target || start == duration, "request crossed lookahead");
        validate(clock);
    }
    // One glissando knot, then a constant rate. Test every possible
    // position of a mid-cue seek against a direct trapezoid integral.
    Voice voice{
        Sound::skid,
        0,
        {{{1, 0, 0}, 1, 1, 0}, {{0, 1, 0}, 0, .5f, stride * .75f}, {{0, 0, 1}, 1, .5f, stride * 1.25f}}};
    double total = 0;
    float previous = 1;
    for (unsigned i = 0; i <= 2 * stride; ++i) {
        const auto point = read(voice, i);
        if (i)
            total += (point.ratio + previous) * .5;
        require(std::abs(total - point.cursor) < std::numeric_limits<float>::epsilon() * stride * 2,
                "seek drift");
        previous = point.ratio;
    }
    std::cout << requests << " score requests at " << rate << " Hz\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
