#include "render/flash.hpp"
#include <iostream>

using namespace hmh;
int main() {
    FlashGuard guard;
    for (unsigned i=0; i<config::smokeTicks; ++i) {
        const double t = double(i)/config::hz;
        unsigned admitted = 0;
        FlashGuard copy = guard;
        for (unsigned j=0; j<=config::hz; ++j)
            admitted += copy.permit(t+double(j)/config::hz);
        if (admitted > lens::flashLimit) return 1;
        guard.permit(t);
    }
    if (guard.permit(0) || guard.permit(std::numeric_limits<double>::infinity())) return 2;
    run::Race race;
    run::Pose pose(race,1);
    Comfort c;
    c.fringe = c.shutter = true;
    pose.chaos = pose.impact = 1;
    const double t = config::smokeTicks / config::hz + 1.;
    const auto test = guard.frame(t,true,pose,c);
    if (test.edge != 1 || test.smear != lens::open || test.fringe != lens::split) return 3;
    if (guard.frame(t,true,pose,c).edge != 0) return 4;
    c.reduce();
    const auto none = guard.frame(t+1,true,pose,c);
    if (none.edge || none.smear || none.fringe) return 5;
    std::cout << "Checked every one-second window of " << config::smokeTicks
              << " attempted pulses, backward time, duplicate hits and reduced motion\n";
}
