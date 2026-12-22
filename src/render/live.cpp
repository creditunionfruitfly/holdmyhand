#include "review.hpp"
#include "input/review.hpp"
#include "rig/hold.hpp"
#include "hair/air.hpp"
#include <glm/gtc/matrix_transform.hpp>

namespace hmh {
void Review::restart(std::uint32_t seed, bool right, bool separate,bool practice,std::optional<run::Route> entry) {
    if (!paris) throw std::logic_error("Live motion requires the quay");
    auto& attempt = finale ? race.emplace(seed,run::Route::returnDive) :
                    ice ? race.emplace(seed,run::Route::polar) :
                    river ? race.emplace(seed,run::Route::neva) :
                    inland ? race.emplace(seed,run::Route::australia) :
                    coast ? race.emplace(seed,run::Route::miami) : race.emplace(seed,journey,desert,city);
    if (practice || entry) input::approach(attempt,entry.value_or(attempt.destination),practice);
    // Sample a display period at its centre. At exactly the step rate,
    // rounded presentation timestamps then have half a tick of tolerance
    // on both sides. Do this once per attempt, never on resume.
    attempt.advance(1. / (2 * config::hz), {});
    hand = right;
    follower.calibrate(take,hand);
    const auto grip = rig::follow(take,run::Pose(attempt,0),right);
    sound.emplace().advance(attempt,take,grip);
    guides.begin(take.her,separate);
    attempt.events.on<run::Advanced>([this](run::Advanced) {
        const auto& a = race->before;
        const auto& b = race->now;
        const auto held = rig::follow(take,run::Pose(*race,1),hand);
        sound->advance(*race,take,held);
        const auto metres = rig::course(b.course).metres;
        guides.step(take.her, b.tether.her.x - a.tether.her.x, metres - rig::course(a.course).metres,
                    journey ? hair::draft(metres,*race) : glm::vec3{});
    });
}

void Review::nextLap() {
    if (!race || !race->nextLap()) throw std::logic_error("Complete the return to Paris first");
    // Preserve the last groom sample, hand choice and camera history.
    race->advance(1. / (2 * config::hz), {});
    const auto grip=rig::follow(take,run::Pose(*race,0),hand);
    sound.emplace().advance(*race,take,grip);
}

double Review::advance(double seconds, run::Input input) {
    if (!race) throw std::logic_error("Run has not started");
    race->advance(seconds,input);
    return run::Pose(*race,race->alpha()).course;
}

void Review::crossings(double frame) {
    using namespace hmh::quay;
    if (!race) return;
    for (auto [node,index] : quay.props) {
        auto& m = stage.scene.nodes[node].local;
        const auto& beat = quay::crossings[index];
        const auto& mark = race->now.marks[index];
        const auto x = race->lateral(index);
        m[3].x = float(x);
        if (mark.result != run::Result::hit || frame <= mark.frame) continue;
        // A struck object yields before it reaches the eye. Swing both
        // ropes with the low beam around the actual fixed pivot.
        const auto elapsed = float((frame-mark.frame) * config::takeSpeed / config::hz);
        const auto release = glm::smoothstep(0.f, float(run::rules::front), elapsed);
        if (beat.prop == Prop::girder) {
            const auto length = float(pivot-lowPoint);
            const auto fixed = glm::vec3(m * glm::vec4(0,length,0,1));
            const auto angle = std::acos(1 - float(config::dodgeMetres)/length);
            auto hinge = glm::translate(glm::mat4(1),fixed);
            hinge = glm::rotate(hinge, -angle * release, glm::vec3(1,0,0));
            m = glm::translate(hinge, glm::vec3(0,-length,0));
        } else {
            const auto sign = x < 0 || (x == 0 && !hand) ? -1.f : 1.f;
            m[3].x += sign * release * config::link;
        }
    }
}
} // namespace hmh
