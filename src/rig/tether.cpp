#include "tether.hpp"
#include <algorithm>
#include <cmath>

namespace hmh::rig {
using namespace config;

Load constrain(Wrist& a, Wrist& b, double h) {
    const double x = b.x - a.x, y = b.y - a.y, z = b.z - a.z;
    // IEEE square root, a basic rounded operation in the replay.
    const double d = std::sqrt(x*x + y*y + z*z);
    if (d <= restGap) return {d};
    // XPBD eqs. 18–19. One isolated distance, freshly predicted endpoints,
    // lambda initially zero. A second projection handles the hard stop.
    const double elastic = (d - restGap) / (2 + compliance / (h*h));
    const double hard = std::max(0., (d - 2*elastic - rigidGap) / 2);
    const double lambda = elastic + hard;
    const double s = lambda / d;
    a.x += x*s; a.y += y*s; a.z += z*s;
    b.x -= x*s; b.y -= y*s; b.z -= z*s;
    const double force = lambda / (h*h);
    constexpr double limit = (rigidGap - restGap) / compliance;
    return {d - 2*lambda, lambda, force, std::min(1., force / limit), hard > 0};
}

void Tether::step(double steer, double tilt, double impulse) {
    constexpr double h = 1. / (tetherSteps * hz);
    constexpr double travel = rigidGap - neutralGap;
    const double speed = std::clamp(steer, -1., 1.) * strafeSpeed;
    const double y = std::clamp(tilt, -1., 1.) * std::sqrt(rigidGap*rigidGap - neutralGap*neutralGap);
    const double z = neutralGap + std::clamp(impulse, 0., 1.) * travel;
    for (unsigned i = 0; i < tetherSteps; ++i) {
        const double a = her.x, b = his.x;
        const auto advance = [](double x, double v, double target) {
            return std::clamp(x + h * (v + (target - v) * (h / recoil)), -dodgeMetres, dodgeMetres);
        };
        his.x = advance(b, hisSpeed, speed);
        her.x = advance(a, herSpeed, (b - a) / follow);
        // Driven anchors can give under load. Reintroduce the unresolved
        // arm displacement over the same response period as lateral drive.
        her.y += (y / 2 - her.y) * (h / recoil);
        her.z += (z / 2 - her.z) * (h / recoil);
        his.y = -her.y;
        his.z = -her.z;
        load = constrain(her, his, h);
        herSpeed = (her.x - a) / h;
        hisSpeed = (his.x - b) / h;
        tension += (load.pull - tension) * (h / recoil);
    }
}
} // namespace hmh::rig
