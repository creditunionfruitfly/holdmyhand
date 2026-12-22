#pragma once
#include "take.hpp"
#include "rig/performance.hpp"
#include <array>

namespace hmh::audio {
using glm::vec3;

float doppler(vec3 relative, vec3 sourceVelocity, vec3 listenerVelocity, double soundSpeed = timing::air);

// Coordinates relative to the runner's eye, looking down negative Z.
// All knots are one simulation step apart. The cursor counts mono PCM
// frames consumed at the knot, so seeking can resume inside a sound.
struct Knot {
    vec3 relative;
    float amplitude, ratio, cursor;
};
struct Voice {
    Sound sound;
    unsigned arrival;
    std::vector<Knot> curve;
    const Clip& clip() const { return clips[unsigned(sound)]; }
};
struct Levels {
    float music, ambience, master;
};
Levels envelope(double t, const std::vector<Cue>& cues, unsigned length=duration);
struct Plan {
    std::vector<Voice> voices;
    std::array<Levels, config::lastFrame + 2> levels;
    explicit Plan(rig::Performance& take, bool right);
};
} // namespace hmh::audio
