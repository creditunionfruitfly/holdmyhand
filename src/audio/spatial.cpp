#include "spatial.hpp"
#include "world/paris.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace hmh::audio {
float doppler(vec3 delta, vec3 source, vec3 listener, double air) {
    const auto distance = glm::length(delta);
    if (air == 0 || distance == 0)
        return 1;
    const vec3 axis = delta / distance;
    const double arriving = air + glm::dot(axis, listener);
    const double leaving = air + glm::dot(axis, source);
    if (!(arriving > 0 && leaving > 0))
        throw std::invalid_argument("Expected subsonic motion");
    return float(arriving / leaving);
}

namespace {
using namespace config;
struct Pose {
    vec3 ear, mouth, grip;
    std::array<vec3, 4> foot;
};

std::vector<Pose> trace(rig::Performance& take, bool right) {
    std::vector<Pose> path;
    path.reserve(lastFrame + 1);
    const auto frame = take.her.player.time() * hz;
    const auto hand = take.rightHand;
    for (unsigned f = 0; f <= lastFrame; ++f) {
        take.sample(f, right);
        auto [lane, metres] = rig::course(f);
        const auto world = [&](vec3 v) { return vec3(-lane - v.x, v.y, -metres - v.z); };
        const auto feet = [&](const rig::Performer& actor, const char* name) {
            auto p = world(actor.joint(name)[3]);
            p.y = 0;
            return p;
        };
        path.push_back({world(take.runner.eyes()),
                        world(take.her.joint("jaw")[3]),
                        world(take.grip()),
                        {feet(take.her, "ball_l"), feet(take.her, "ball_r"), feet(take.runner, "ball_l"),
                         feet(take.runner, "ball_r")}});
    }
    // Do not publish skin, change the simulation or leave either actor at the end.
    take.sample(frame, hand);
    return path;
}

vec3 at(const std::vector<Pose>& path, const Cue& cue, unsigned f) {
    const auto& pose = path[f];
    switch (cue.source) {
    case Anchor::hands:
        return pose.grip;
    case Anchor::skid:
        return {pose.ear.x, 0, pose.ear.z - float(spot::skidForward)};
    case Anchor::jaw:
        return pose.mouth;
    case Anchor::obstacle: {
        const auto event = quay::crossings[cue.crossing];
        vec3 p = quay::pose(event, f, 0)[3];
        if (event.prop == quay::Prop::piano)
            p.y += float(quay::lowPoint / 2);
        return p;
    }
    default:
        // The impact rings out on the stone where the sole landed.
        return path[cue.sample / stride].foot.at(unsigned(cue.source));
    }
}

Voice moving(const std::vector<Pose>& path, const Cue& cue) {
    Voice voice{cue.sound, cue.sample, {}};
    double cursor = 0;
    for (unsigned i = 0;; ++i) {
        const unsigned s = cue.sample + i * stride;
        const auto f = std::min(s / stride, lastFrame);
        const auto next = std::min(f + 1, lastFrame);
        const auto prev = f ? f - 1 : f;
        const float t = float(s % stride) / stride;
        const auto current = at(path, cue, f), following = at(path, cue, next);
        const auto p = glm::mix(current, following, t);
        const auto relative = p - glm::mix(path[f].ear, path[next].ear, t);
        const auto scale = float(hz) / (next - prev);
        const auto source = (following - at(path, cue, prev)) * scale;
        const auto listener = (path[next].ear - path[prev].ear) * scale;
        const float ratio = doppler(relative, source, listener);
        const auto distance = glm::length(relative);
        if (!i)
            voice.arrival += unsigned(std::lround(distance * rate / timing::air));
        else
            cursor += stride * .5 * (ratio + voice.curve.back().ratio);
        const float weight = cue.range / std::max(distance, cue.range);
        voice.curve.push_back({relative, cue.level * weight, ratio, float(cursor)});
        if (cursor >= cue.clip().frames || voice.arrival + i * stride >= duration)
            break;
    }
    return voice;
}

double fade(double x, double length, double attack, double release) {
    return glm::smoothstep(0., attack, x) * glm::smoothstep(0., release, length - x);
}

} // namespace

Levels envelope(double t, const std::vector<Cue>& cues, unsigned length) {
    double voice = 0, impact = 0;
    for (const Cue& cue : cues) {
        const double elapsed = t - double(cue.sample) / rate + timing::lead;
        const bool speaks = cue.clip().bus == Bus::voice;
        const bool streak=cue.sound==Sound::streak;
        const bool iceBreak=cue.sound==Sound::cleave || cue.sound==Sound::plunge || cue.sound==Sound::runup;
        if (!speaks && !streak && !iceBreak && cue.sound!=Sound::asteroid && cue.sound!=Sound::hinge && cue.sound != Sound::land && cue.sound != Sound::caught && cue.sound != Sound::fracture &&
            (cue.sound < Sound::case0 || cue.sound > Sound::case3))
            continue;
        const double span = (speaks || streak) ? double(cue.clip().frames) / rate + timing::hold : timing::impact;
        // Let the impacts clear space in the score and ambience alike.
        double& dip = (speaks || streak) ? voice : impact;
        dip = std::max(dip, fade(elapsed, span, timing::attack, timing::tail));
    }
    return {gain(level::score + level::voiceDip * voice + level::musicDip * impact),
            gain(level::street + level::streetDip * impact),
            float(fade(t, double(length) / rate, timing::fadeIn, timing::fadeOut))};
}

Plan::Plan(rig::Performance& take, bool right) {
    auto path = trace(take, right);
    const auto cues = spotTake();
    voices.reserve(cues.size());
    for (const auto& cue : cues)
        voices.push_back(moving(path, cue));
    std::ranges::stable_sort(voices, {}, &Voice::arrival);
    for (unsigned i = 0; i < levels.size(); ++i)
        levels[i] = envelope(double(i) / config::hz, cues);
}
} // namespace hmh::audio
