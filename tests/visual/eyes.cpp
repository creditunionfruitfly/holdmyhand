#include "render/review.hpp"
#include "lookdev.hpp"
#include "../sim/journey.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>

using namespace hmh;
using glm::vec3;
namespace {
void check(bool ok, const char* why) {
    if (!ok) throw std::runtime_error(why);
}
}

int main(int argc, char** argv) {
    if (argc < 2) return 1;
    const bool full = argc == 3 && std::string_view(argv[2]) == "--full";
    Track track(false);
    Review stage(track, argv[1],true,true);
    for (bool right : {false,true}) {
        stage.restart(config::seed,right);
        check(stage.race->now.tick == 0 && stage.race->alpha() == .5, "opening phase");
        const auto aspect = float(config::width) / config::height;
        const auto& race = stage.race.value();
        const auto& state = race.now;
        const auto& scene = track.scene;
        const auto transform = [&](const rig::Performer& actor,vec3 v) {
            return vec3(scene.nodes[actor.actor.node].world * glm::vec4(v,1));
        };
        glm::vec2 lo(1), hi(0);
        do {
            const auto input = full ? journey::precision(race) : run::Input{right ? 1. : -1.};
            const auto before = state.tick;
            // Alternate either side of the display period. Replay the
            // whole sequence at the usual cadence in the long check.
            const auto jitter = full ? 0. : (before%2 ? -.25 : .25);
            const auto frame = stage.advance((1.+jitter)/config::hz,input);
            check(state.tick == before+1, "repeated or missed input sample");
            const auto camera = stage.place(frame,{View::eyes,Light::soft,right,true},aspect);
            check(camera.valid() && camera.nearClip == studio::nearPlane, "invalid lens");
            const auto& a = stage.take.her;
            const auto& b = stage.take.runner;
            const auto point = (transform(a,a.joint(right?"hand_l":"hand_r")[3]) +
                                transform(b,b.joint(right?"hand_r":"hand_l")[3])) * .5f;
            check(glm::distance(transform(b,b.eyes()),camera.eye) < config::floorLimit,"eye detached");
            check(glm::distance(stage.grip,point) < config::floorLimit, "grip detached");
            const auto screen = camera.project(stage.grip);
            check(screen && screen->inside,"grip outside view");
            lo = glm::min(lo,screen->uv);
            hi = glm::max(hi,screen->uv);
        } while (full ? state.finish == run::Finish::live : state.tick < run::rules::blend);
        std::cout << "right=" << right << " ticks=" << state.tick << " hand u=" << lo.x << ".."
                  << hi.x << " v=" << lo.y << ".." << hi.y << '\n';
        if (full) check(state.finish == run::Finish::won && state.next == quay::crossings.size(),"route");
        else check(state.tether.tension > config::lookPull, "no steering force");
    }
}
