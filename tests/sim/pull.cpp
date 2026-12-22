#include "rig/tether.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace hmh::config;
using namespace hmh::rig;
namespace {
void check(bool condition) {
    if (!condition) throw std::runtime_error("Incorrect wrist response");
}
double norm(Wrist a, Wrist b) {
    const double x = b.x - a.x, y = b.y - a.y, z = b.z - a.z;
    return std::sqrt(x*x + y*y + z*z);
}
}

int main() {
    for (double interval : {1./hz, 1./(hz*tetherSteps)}) {
        Wrist a{}, b{0,0,neutralGap};
        check(constrain(a, b, interval).force == 0 && norm(a,b) == neutralGap);
        b.z = (restGap + rigidGap) / 2;
        const auto soft = constrain(a,b,interval);
        check(soft.gap > restGap && soft.gap < rigidGap && !soft.limited);
        check(std::abs(soft.force * compliance - (norm(a,b) - restGap)) < floorLimit);
        check(soft.force == soft.lambda / (interval * interval));
        a = {0,herReach,0};
        b = {runnerReach,0,neutralGap};
        const auto hard = constrain(a,b,interval);
        check(hard.limited && hard.pull == 1 && std::abs(norm(a,b) - rigidGap) < floorLimit);
        check(std::abs(a.x + b.x - runnerReach) < floorLimit);
        check(std::abs(a.y + b.y - herReach) < floorLimit);
    }
    Tether left, right;
    double peak = 0, wide = 0;
    bool rigid = false;
    for (unsigned i = 0; i <= lastFrame; ++i) {
        const double turn = i < hz ? 1 : i < 2*hz ? -1 : 0;
        const double lift = i < hz ? 1 : 0;
        left.step(-turn, lift);
        right.step(turn, lift);
        const auto& a = left.her;
        const auto& b = left.his;
        check(a.x == -right.her.x && b.x == -right.his.x && left.tension == right.tension);
        check(std::max(std::abs(a.x),std::abs(b.x)) <= dodgeMetres);
        check(norm(a,b) <= rigidGap + floorLimit && left.tension >= 0 && left.tension <= 1);
        check(std::abs(left.load.gap - norm(a,b)) <= floorLimit);
        peak = std::max(peak, left.tension);
        wide = std::max(wide, b.x);
        rigid |= left.load.limited;
    }
    std::cout << "tension=" << peak << " strafe=" << wide << " rigid=" << rigid << '\n';
    check(peak > lookPull && wide == dodgeMetres && rigid);
    check(left.tension < floorLimit && std::abs(left.her.x-left.his.x) < floorLimit);
}
