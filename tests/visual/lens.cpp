#include "render/follower.hpp"
#include "../sim/journey.hpp"
#include "lookdev.hpp"
#include "core/course.hpp"
#include <iostream>
#include <limits>

using namespace hmh;
using glm::vec3;
namespace {
void check(bool ok, const char* name) {
    if (!ok) throw std::logic_error(name);
}

// Include every vertex driven primarily by the wrist or a finger. The
// follower's material extends to his elbow, so a draw range is too broad.
void measure(const std::filesystem::path& assets, bool right, bool full) {
    engine::render::Scene scene;
    rig::Performance pair(scene,assets);
    std::vector<unsigned> ids, runner;
    for (auto* actor : {&pair.her.actor,&pair.runner.actor}) {
        const bool lead = actor == &pair.her.actor;
        const auto& rig = actor->rig;
        const auto wrist = rig.bone(lead == right ? "hand_l" : "hand_r");
        if (wrist < 0) throw std::logic_error("Missing wrist");
        auto& dest = lead ? ids : runner;
        for (unsigned i = 0; i < rig.influences.size(); ++i) {
            const auto& influence = rig.influences[i];
            float w{};
            for (unsigned j = 0; j < influence.weights.size(); ++j) {
                if (influence.weights[j] <= 0) continue;
                int b = int(rig.bindings[influence.bindings[j]].bone);
                while (b > wrist) b = rig.bones[b].parent;
                if (b == wrist) w += influence.weights[j];
            }
            if (w >= .5f) dest.push_back(actor->firstVertex+i);
        }
    }
    check(!ids.empty() && !runner.empty(),"Missing grip surface");
    run::Race race;
    Follower camera;
    camera.calibrate(pair,right);
    unsigned samples{};
    const auto aspect = float(config::width)/config::height;
    float minimum = 1, maximum = 0, closest = std::numeric_limits<float>::max();
    bool roll = false, speed = false;
    std::vector<vec3> vertices;
    while (race.now.finish == run::Finish::live) {
        race.step(journey::precision(race));
        const run::Pose pose(race,1);
        const auto hold = rig::follow(pair,pose,right);
        const auto eyes = pair.runner.eyes();
        const auto view = [&](Comfort c){ return camera.view(eyes,hold,pose,right,aspect,c); };
        const auto normal = view({});
        check(normal.valid() && normal.eye == eyes+hold.runner,"Eye attachment");
        roll |= normal.up.x != 0;
        speed |= normal.fovY > glm::radians(lens::base);
        const bool surface = full || race.now.tick == 1 || race.now.next != race.before.next;
        if (surface) {
            ++samples;
            pair.publish(scene,glm::mat4(1),true);
            vertices.clear();
            for (auto i : ids) vertices.push_back(scene.vertices.at(i).position);
            for (auto i : runner) vertices.push_back(scene.vertices.at(i).position + hold.runner);
        }
        for (auto fov : {lens::minimum,lens::base,lens::maximum}) {
            Comfort c;
            c.fov = fov;
            for (bool reduced : {false,true}) {
                if (reduced) c.reduce();
                const auto lens = view(c);
                check(lens.valid() && lens.nearClip == studio::nearPlane,"Invalid optics");
                if (reduced) {
                    check(lens.up == vec3(0,1,0) && std::abs(lens.fovY-glm::radians(fov)) <
                          config::floorLimit && !c.shutter && !c.fringe,"Residual comfort effect");
                    if (pose.action.weight == 0)
                        check(lens.eye == camera.steady+vec3(hold.runner.x,0,0),"Residual cadence");
                }
                for (auto p : {pair.her.eyes(),hold.centre}) {
                    const auto q = lens.project(p);
                    check(q && q->inside,"Eye or wrist out of frame");
                }
                if (!surface) continue;
                for (const auto& p : vertices) {
                    const auto q = lens.project(p);
                    if (!q || !q->inside) {
                        std::cerr << "Clipped at tick " << race.now.tick << " right=" << right
                            << " reduced=" << reduced << " lens=" << fov << " v=" << (q?q->uv.y:-1) << '\n';
                        throw std::logic_error("Finger outside frame");
                    }
                    minimum = std::min(minimum,q->uv.y);
                    maximum = std::max(maximum,q->uv.y);
                    closest = std::min(closest,q->depth);
                }
            }
        }
    }
    check(roll && speed && race.now.finish == run::Finish::won,"Missing live response");
    std::cout << "right=" << right << " surfaces=" << ids.size()+runner.size()
              << " samples=" << samples << " v=" << minimum << ".." << maximum
              << " nearest=" << closest << '\n';
}

void returnView(const std::filesystem::path& assets,bool right) {
    engine::render::Scene scene;
    rig::Performance pair(scene,assets);
    run::Race race(config::seed,run::Route::returnDive);
    input::approach(race,run::Route::returnDive,false);
    Follower camera;
    camera.calibrate(pair,right);
    constexpr float aspect=float(config::width)/config::height;
    float top=1,bottom=0;
    unsigned samples=0;
    Comfort still;
    still.reduce();
    while(race.now.finish==run::Finish::live) {
        race.step(journey::clean(race));
        const run::Pose pose(race,1);
        const auto z=distanceAt(pose.course);
        if(z<flight::flare) continue;
        const auto h=rig::follow(pair,pose,right);
        const auto view=camera.view(pair.runner.eyes(),h,pose,right,aspect,{});
        const auto reduced=camera.view(pair.runner.eyes(),h,pose,right,aspect,still);
        check(reduced.up==vec3(0,1,0) && std::abs(reduced.fovY-glm::radians(lens::base)) <
              config::floorLimit && std::abs(reduced.forward.y/reduced.forward.z+studio::quaySlope) <
              config::floorLimit,"Motion in reduced landing");
        for(auto p:{pair.her.eyes(),h.centre}) for(auto& lens:{view,reduced}) {
            const auto q=lens.project(p);
            check(q && q->inside,"Face or grip missing on approach");
        }
        if(z<flight::acting::plant || z>flight::acting::compression) continue;
        top=std::min(top,view.project(pair.her.eyes())->uv.y);
        for(auto bone:{"foot_l","foot_r","ball_l","ball_r"}) {
            const auto q=view.project(vec3(pair.her.joint(bone)[3]));
            check(q && q->inside,"Clipped shoe at touchdown");
            bottom=std::max(bottom,q->uv.y);
        }
        ++samples;
    }
    std::cout<<"Contact frames "<<samples<<" eye "<<top<<" toe "<<bottom<<'\n';
    check(samples>0 && race.now.finish==run::Finish::won,"Missing contact");
}

void impact() {
    run::Race race;
    Follower camera;
    Comfort c;
    c.pull = c.kick = 0;
    c.bob = 1;
    bool moved = false;
    while (race.now.finish == run::Finish::live) {
        race.step({});
        const run::Pose pose(race,1);
        c.shake = 1;
        const auto a = camera.view({}, {}, pose,true,1,c);
        c.shake = 0;
        const auto b = camera.view({}, {}, pose,true,1,c);
        const auto slope = studio::quaySlope;
        check(std::abs(b.forward.y/b.forward.z + slope) < config::floorLimit, "Residual shake");
        moved |= a.forward != b.forward;
    }
    check(moved,"Missing impact");
    c.bob = std::numeric_limits<float>::quiet_NaN();
    check(!c.valid(),"Accepted invalid bob");
}
}

int main(int argc, char** argv) try {
    if (argc < 2) return 1;
    for (bool right : {false,true}) measure(argv[1],right,argc>2);
    for (bool right:{false,true}) returnView(argv[1],right);
    impact();
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
