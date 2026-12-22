#include "rig/performance.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace hmh::rig;
using namespace hmh::config;
using engine::render::Scene;
using glm::vec3;

namespace {
void require(bool value, const char* reason) {
    if (!value) throw std::runtime_error(reason);
}

struct Arm {
    glm::mat4 shoulder, elbow, wrist;
    float reach;
    Arm(const Performer& person, bool left, float length)
        : shoulder(person.joint(left ? "upperarm_l" : "upperarm_r")),
          elbow(person.joint(left ? "lowerarm_l" : "lowerarm_r")),
          wrist(person.joint(left ? "hand_l" : "hand_r")),
          reach(glm::distance(vec3(shoulder[3]), vec3(wrist[3])) / length) {
        require(reach > 0 && reach < 1, "overextended or collapsed arm");
    }
};

struct Soles {
    std::vector<unsigned> left, right;
    Soles(const Scene& scene, const Performer& her) {
        const auto& actor = her.actor;
        for (auto i = actor.firstDraw; i < actor.firstDraw + actor.drawCount; ++i) {
            const auto& draw = scene.draws[i];
            if (scene.materials[draw.material].name != "Rubber") continue;
            for (unsigned j = 0; j < draw.indexCount; ++j) {
                const auto v = scene.indices[draw.firstIndex + j];
                (scene.vertices[v].position.x > 0 ? left : right).push_back(v);
            }
        }
        require(!left.empty() && !right.empty(), "missing sole geometry");
    }
    static float height(const Scene& scene, const std::vector<unsigned>& sole) {
        float y = std::numeric_limits<float>::infinity();
        for (auto i : sole) y = std::min(y, scene.vertices[i].position.y);
        return y;
    }
};

// Find the lowest material point at the interval midpoint. Using the same vertex
// twice distinguishes sliding from the intentional heel-to-toe transfer.
struct Contact {
    std::vector<vec3> previous;
    double worst{};
    unsigned frame{};
    double step(unsigned i, const Soles& soles, const Scene& scene) {
        const auto planted = footPlant[i];
        if (!planted) return 0;
        const auto& sole = planted == 1 ? soles.left : soles.right;
        previous.resize(sole.size());
        double slip = 0;
        float minHeight = std::numeric_limits<float>::infinity();
        const auto now = course(i), before = course(double(i) - 1);
        for (size_t j = 0; j < sole.size(); ++j) {
            const auto p = scene.vertices[sole[j]].position;
            const auto q = previous[j];
            previous[j] = p;
            if (!i || footPlant[i - 1] != planted || p.y + q.y >= minHeight) continue;
            minHeight = p.y + q.y;
            slip = glm::length(glm::dvec2{p.x - q.x + now.lane - before.lane,
                                          p.z - q.z + now.metres - before.metres});
        }
        if (slip > worst) {
            worst = slip;
            frame = i;
        }
        return slip;
    }
};

void header(std::ostream& log) {
    log << "hand,frame,seconds,lane_m,travel_m,her_reach,runner_reach,wrists_m,left_sole_m,right_sole_m";
    log << ",plant,slip_m";
    for (auto who : {"her", "runner"})
        for (auto bone : {"shoulder", "elbow", "wrist"})
            for (auto field : {"x","y","z","qx","qy","qz","qw"})
                log << ',' << who << '_' << bone << '_' << field;
    log << ",grip_x,grip_y,grip_z,eye_x,eye_y,eye_z\n";
}
void point(std::ostream& log, vec3 p) {
    log << ',' << p.x << ',' << p.y << ',' << p.z;
}

void test(Performance& take, Scene& scene, const Soles& soles, bool right, std::ofstream& log) {
    float high = 0, low = 1, maxHer = 0, maxRunner = 0, lowest = 0, highest = 0;
    unsigned groundFrame = 0;
    Contact contact;
    auto face = [&](std::string_view name) {
        const auto& morphs = take.her.actor.rig.morphs;
        for (size_t i = 0; i < morphs.size(); ++i)
            if (morphs[i].name == name) return take.her.player.weights()[i];
        throw std::runtime_error("missing expression");
    };
    for (unsigned i = 0; i <= lastFrame; ++i) {
        take.sample(i, right);
        take.publish(scene, glm::mat4(1));
        const Arm a(take.her, right, herReach), b(take.runner, !right, runnerReach);
        const float gap = glm::distance(vec3(a.wrist[3]), vec3(b.wrist[3]));
        require(gap >= minGap && gap <= maxGap, "grip outside fitted range");
        low = std::min(low, gap);
        high = std::max(high, gap);
        maxHer = std::max(maxHer, a.reach);
        maxRunner = std::max(maxRunner, b.reach);
        const float l = Soles::height(scene, soles.left), r = Soles::height(scene, soles.right);
        if (std::min(l, r) < lowest) {
            lowest = std::min(l, r);
            groundFrame = i;
        }
        highest = std::max(highest, std::min(l, r));
        require(std::isfinite(l) && std::isfinite(r), "invalid sole positions");
        require(l >= -floorLimit && r >= -floorLimit, "sole through ground");
        if (footPlant[i])
            require((footPlant[i] == 1 ? l : r) <= floorLimit, "floating foot");
        const auto slip = contact.step(i, soles, scene);
        require(slip <= slipLimit, "slipping foot");
        if (i == shockFrame) require(face("eyeWideLeft") > 0 && face("jawOpen") > 0, "missing shock");
        if (i == panicFrame) require(face("mouthStretchLeft") > 0, "missing panic");
        if (i == joyFrame) require(face("mouthSmileRight") > 0 && face("jawOpen") > 0, "missing exhilaration");
        if (i == smileFrame) require(face("mouthSmileLeft") > face("mouthSmileRight"), "missing amusement");
        if (!log.is_open()) continue;
        const auto [lane, metres] = course(i);
        log << (right ? "right" : "left") << ',' << i << ',' << double(i) / hz << ',' << lane << ','
            << metres << ',' << a.reach << ',' << b.reach << ',' << gap << ',' << l << ',' << r
            << ',' << unsigned(footPlant[i]) << ',' << slip;
        for (const auto& arm : {a, b})
            for (const auto& joint : {arm.shoulder, arm.elbow, arm.wrist}) {
                point(log, joint[3]);
                const auto q = glm::quat_cast(joint);
                log << ',' << q.x << ',' << q.y << ',' << q.z << ',' << q.w;
            }
        point(log, take.grip());
        point(log, take.runner.eyes());
        log << '\n';
    }
    std::cout << (right ? "right" : "left") << " frames=" << lastFrame + 1 << " wrists=" << low << ".."
              << high << " reach=" << maxHer << ',' << maxRunner << " sole=" << lowest << " at "
              << groundFrame << " clearance=" << highest << " slip=" << contact.worst
              << " at " << contact.frame << '\n';
    require(high > low && highest > 0, "static take");
}
} // namespace

int main(int argc, char** argv) try {
    require(argc == 2 || argc == 3, "expected actor folder and optional CSV path");
    std::ofstream log;
    if (argc == 3) {
        log.exceptions(std::ios::failbit | std::ios::badbit);
        log.open(argv[2]);
        log << std::setprecision(9);
        header(log);
    }
    Scene scene;
    Performance take(scene, argv[1]);
    const Soles soles(scene, take.her);
    for (bool right : {false, true}) test(take, scene, soles, right, log);
    take.sample(-1, false);
    require(take.her.player.time() == 0, "failed to rewind");
    take.sample(lastFrame / 2., true);
    require(take.her.player.time() == take.runner.player.time(), "subframe drift");
    if (log.is_open()) log.close();
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
