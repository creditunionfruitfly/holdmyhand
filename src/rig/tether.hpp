#pragma once
#include "config.hpp"

namespace hmh::rig {
// A wrist pair in the co-moving run frame. X is across the quay, Y follows
// changes in elevation and Z is free travel along the line of the grip.
struct Wrist {
    double x{}, y{}, z{};
};
struct Load {
    double gap{}, lambda{}, force{}, pull{};
    bool limited{};
};

// Equal unit effective masses. A positive load pulls the wrists together.
Load constrain(Wrist& lead, Wrist& runner, double h);

struct Tether {
    Wrist her{0, 0, config::neutralGap / 2}, his{0, 0, -config::neutralGap / 2};
    double herSpeed{}, hisSpeed{}, tension{};
    Load load{config::neutralGap};

    // One 60 Hz tick. Tilt and impulse are signed elevation and a forward
    // jolt respectively, in units of the fitted wrist travel.
    void step(double steer, double tilt = 0, double impulse = 0);
};
} // namespace hmh::rig
