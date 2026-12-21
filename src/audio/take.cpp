#include "take.hpp"
#include "world/paris.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace hmh::audio {
using namespace config;

unsigned sampleAt(double seconds) {
    if (!(seconds >= 0 && std::round(rate * seconds) < duration))
        throw std::invalid_argument("Sound lies outside the take");
    return unsigned(std::lround(rate * seconds));
}

float gain(double db) {
    return float(std::pow(10., db / 20));
}

Sound cycle(Sound first, Sound last, unsigned n) {
    return Sound(unsigned(first) + n % (unsigned(last) - unsigned(first) + 1));
}

void stepPair(std::vector<Cue>& result, unsigned sample, unsigned foot, unsigned step,
              bool landing, bool rising,Footing ground) {
    using enum Anchor;
    const auto her = foot == 1 ? herLeft : herRight;
    const auto him = foot == 1 ? hisLeft : hisRight;
    const auto variant = step + step / steps::advance;
    double accent = steps::dynamics[step % std::size(steps::dynamics)];
    if (landing)
        accent += steps::spring;
    if (rising)
        accent += steps::rise;
    const auto add = [&](Sound sound, Anchor where, double level) {
        result.push_back({sound, where, sample, gain(level), float(config::link), 0});
    };
    struct Pair { Sound him, lastHim, her, lastHer; };
    constexpr Pair banks[]{
        {Sound::heel0,Sound::heel5,Sound::rubber0,Sound::rubber5},
        {Sound::track0,Sound::track5,Sound::grain0,Sound::grain5},
        {Sound::splash0,Sound::splash5,Sound::drip0,Sound::drip5},
        {Sound::shell0,Sound::shell5,Sound::coral0,Sound::coral5},
        {Sound::grit0,Sound::grit5,Sound::clay0,Sound::clay5},
        {Sound::sole0,Sound::sole5,Sound::slab0,Sound::slab5},
        {Sound::deck0,Sound::deck5,Sound::jetty0,Sound::jetty5},
        {Sound::snow0,Sound::snow5,Sound::firn0,Sound::firn5},
        {Sound::steel0,Sound::steel5,Sound::mirror0,Sound::mirror5}
    };
    const auto& bank=banks[unsigned(ground)];
    add(cycle(bank.him,bank.lastHim,variant+steps::offsetHim),him,level::heel+accent);
    add(cycle(bank.her,bank.lastHer,variant+steps::offsetHer),her,level::rubber+accent);
    if (landing)
        add(Sound::land, her, level::landing);
}

std::vector<Cue> spotTake() {
    std::vector<Cue> result;
    const auto add = [&](Sound id, Anchor where, unsigned first, double db, double radius = link,
                         unsigned crossing = 0) {
        result.push_back({id, where, first, gain(db), float(radius), crossing});
    };
    using enum Anchor;
    // Both shoes are already down when the take opens. Only genuine
    // contact transitions get an onset, excluding the very last endpoint.
    unsigned step = 0, previous = 0;
    for (unsigned f = 1; f < lastFrame; ++f) {
        const auto foot = footPlant[f];
        if (!foot || foot == footPlant[f - 1])
            continue;
        const bool landing = previous < leapFrame && f > leapFrame;
        const bool rising = previous < slideFrame && f > slideFrame;
        previous = f;
        stepPair(result, f * stride, foot, step++, landing, rising);
    }
    add(Sound::land, hisRight, spot::skid * stride, level::sit);
    add(Sound::skid, skid, spot::skid * stride, level::skid);
    unsigned cuff = 0;
    for (auto f : cuffs::peaks) {
        const bool tug = std::ranges::find(cuffs::strong, f) != std::end(cuffs::strong);
        add(cycle(Sound::sleeve0, Sound::sleeve3, cuff++), hands, sampleAt(double(f) / hz - cuffs::offset),
            tug ? level::grip : level::cuff);
    }
    add(Sound::gasp, jaw, spot::intake * stride, level::intake);
    add(Sound::startle, jaw, spot::alarm * stride, level::alarm);
    add(Sound::laugh, jaw, spot::laugh * stride, level::laugh);
    add(Sound::smile, jaw, spot::exhale * stride, level::exhale);
    unsigned impactIndex = 0;
    for (unsigned i = 0; i < quay::crossings.size(); ++i) {
        using enum quay::Prop;
        const auto event = quay::crossings[i];
        const double at = double(event.frame) / hz;
        const double radius = spot::propLinks * link;
        switch (event.prop) {
        case quay::Prop::piano: {
            const double contact = at - quay::leadSteps / cadence;
            const unsigned hit = sampleAt(contact);
            const auto ratchet = clips[unsigned(Sound::snap)].frames;
            if (hit < ratchet)
                throw std::invalid_argument("No time for the hoist");
            add(Sound::snap, obstacle, hit - ratchet, level::release, radius, i);
            add(cycle(Sound::case0, Sound::case3, impactIndex++), obstacle, hit, level::impact, radius, i);
            break;
        }
        case barrel:
        case keg: {
            const double roll = radius / (takeSpeed * quay::rollFraction);
            const bool large = event.prop == barrel;
            add(large ? Sound::cask : Sound::keg, obstacle, sampleAt(at - roll),
                large ? level::large : level::small, link, i);
            break;
        }
        case girder:
            add(event.pass ? Sound::swing : Sound::beam, obstacle,
                sampleAt(at + link / takeSpeed - spot::beamCentre),
                event.pass ? level::highBeam : level::lowBeam, spot::beamLinks * link, i);
            break;
        }
    }
    std::stable_sort(result.begin(), result.end(),
                     [](const Cue& a, const Cue& b) { return a.sample < b.sample; });
    return result;
}
} // namespace hmh::audio
