#include "pose.hpp"
#include "core/course.hpp"
#include <cmath>

namespace hmh::run {
namespace {
double ease(double x) {
    x = std::clamp(x, 0., 1.);
    return x*x*(3-2*x);
}
double fade(double frame, double first, double last) {
    return ease(std::min(frame - first, last - frame) / rules::blend);
}
}

Pose::Pose(const Race& race, double alpha) : mirrored(race.mirrored) {
    const auto& a = race.before;
    const auto& b = race.now;
    const auto mix = [alpha](double x, double y) { return interpolate(x,y,alpha); };
    course = mix(a.course, b.course);
    her = mix(a.tether.her.x, b.tether.her.x);
    his = mix(a.tether.his.x, b.tether.his.x);
    gap = mix(a.tether.load.gap, b.tether.load.gap);
    tension = mix(a.tether.tension, b.tether.tension);
    impact = mix(a.impact,b.impact);
    chaos = mix(a.meter(),b.meter());

    // Keep the recorded acceleration. Match the right plant to the two
    // unbroken neutral strides, wrapping with an overlap of one stance.
    constexpr auto ramp = config::rampSteps * rules::beat;
    constexpr auto stride = 2 * rules::beat;
    const double age = course - ramp - rules::blend;
    if (age < 0) {
        gait = {course, 1};
        wrap = {rules::loop + age, ease((course-ramp) / rules::blend)};
    } else {
        const auto phase = std::fmod(age, stride);
        gait = {rules::loop + phase, 1};
        if (age >= stride)
            wrap = {gait.frame + stride, 1-ease(phase / rules::blend)};
    }
    if (b.glance.kind != Reaction::forward) {
        const auto& key = rules::turns[unsigned(b.glance.kind)];
        reaction = b.glance.kind;
        const double start = key.first - rules::blend;
        const auto time = course - b.glance.start + start;
        face = {std::max(start,time), fade(time, start, key.last + rules::blend)};
    }
    if (b.move.kind != Action::stride) {
        move = b.move.kind;
        const auto& clip = b.move.clip();
        const auto start = a.move.kind == move ? a.move.frame : double(clip.first);
        const auto frame = mix(start, b.move.frame);
        action = {frame, fade(frame, clip.first, clip.last)};
    }
    if (race.destination<Route::sky) return;
    using namespace hmh::flight;
    const double z=distanceAt(course);
    if (z<=start) return;
    // Indices stay in course time. Neither the renderer nor the camera
    // contributes to steering, transitions or the score.
    const auto pass=[z](double a,double b){ return ease((z-a)/(b-a)); };
    flight.still=pass(start,end);
    flight.air=flight.still*(1-pass(acting::brake,acting::upright));
    flight.orbit=pass(dock,orbit)-pass(entry,clouds);
    flight.brake=pass(flare,acting::brake);
    flight.settle=pass(acting::plant,acting::compression)-pass(acting::compression,acting::settle);
    if (move!=Action::stride) {
        const auto& clip=b.move.clip();
        const auto strength=ease(std::min((action.frame-clip.first)/(clip.clear-double(clip.first)),
                                    (clip.last-action.frame)/(clip.last-double(clip.lastClear))));
        (move==Action::jump ? flight.flare : flight.dive)=strength*(1-flight.brake);
    }
}

const Layer& Pose::dominant() const {
    if (action.weight > .5) return action;
    if (face.weight > .5) return face;
    return wrap.weight > .5 ? wrap : gait;
}
} // namespace hmh::run
