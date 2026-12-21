#pragma once
#include "run/race.hpp"
#include <engine/render/scene.hpp>
#include <vector>

namespace hmh::world {
// The simulation stays in longitudinal metres. This rigid frame moves
// the surveyed banks around the pair, preserving the grip, roll and input.
struct PierFrame {
    glm::dvec3 centre{};
    double heading{};
    explicit PierFrame(double metres);
    glm::dmat4 view() const;
};

// Longitudinal cue stations and the position in the fixed riverside
// frame. The sound and the moving copper use one flight.
struct Copper {
    static double releaseAt();
    static double splashAt();
    static glm::dvec3 point(double metres);
};

class River {
    enum class Part { fixed, gate, camera, paw, dimple, leaf, hull, face, hands, tree,
                      stone, tail, spray, jet, wash, comb, spraySide, deck, rail, rope };
    struct Mount {
        glm::mat4 basis;
        Part part;
        int id;
    };
    std::vector<Mount> mounts;
    unsigned first{};
public:
    void prepare(engine::render::Scene& set,unsigned start);
    void place(engine::render::Scene&,const run::Race&,double frame) const;
    bool ready() const { return !mounts.empty(); }
    bool contains(unsigned index) const { return index>=first && index-first<mounts.size(); }
};
} // namespace hmh::world
