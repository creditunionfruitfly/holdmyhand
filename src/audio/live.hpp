#pragma once
#include "clock.hpp"
#include "rig/hold.hpp"

namespace hmh::audio {
struct Rumble {
    float low, high;
};
Rumble haptics(double tension, double impact, double strength);

// Snapshot consumed by both output backends. Ids last for one run.
// A future arrival has zero cursor, a late start can skip to cursor.
struct Point {
    unsigned serial;
    Sound sound;
    unsigned arrival;
    Knot knot;
};

class Live {
    struct Active {
        Cue cue;
        vec3 anchor;
        Point state;
    };
    std::vector<Cue> scheduled, history;
    std::vector<Active> active;
    vec3 listener{};
    unsigned index{}, serial{}, foot{}, step{}, cuff{}, lastPull{}, air{};
    run::Action airborne{};
    double face{};
    bool tight{},started{};
    void contacts(const run::Race&, const run::Pose&);

  public:
    unsigned sample{}, tier{};
    Levels levels{};
    std::vector<Point> points;
    Live();
    // Call once on the opening pose, then once after every fixed IK solve.
    void advance(const run::Race&, const rig::Performance&, const rig::Hold&);
};
} // namespace hmh::audio
