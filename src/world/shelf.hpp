#pragma once
#include "run/race.hpp"
#include <engine/render/scene.hpp>
#include <vector>

namespace hmh::world {
// The eye stays level as the course falls and turns. Use the inverse
// for world-locked lighting, reflections and acoustic emitters.
struct ShelfFrame {
    glm::dvec3 centre{};
    double heading{};
    explicit ShelfFrame(double metres);
    glm::dmat4 view() const;
};

struct Calving {
    // Hinge displacement in the local frame, shared with the reflection bake.
    static glm::dmat4 slab(unsigned leaf,double metres,bool chips=false);
};

class IceShelf {
    enum class Part { fixed, gate, flag, floe, bird, look, wingL, wingR, footL, footR,
                      bank, puff, snow, tumble, tower, splinter, punch, wall, swash, lace };
    struct Mount {
        glm::mat4 basis;
        Part part;
        unsigned id{}, member{};
    };
    std::vector<Mount> mounts;
    unsigned first{};
    static glm::dmat4 gentoo(const Mount&,double metres,double seconds);
    static bool descent(glm::dmat4&,const Mount&,const run::Race&,double metres,double recoil);
    static bool splash(glm::dmat4&,const Mount&,double metres);
public:
    void prepare(engine::render::Scene&,unsigned offset);
    void place(engine::render::Scene&,const run::Race&,double frame) const;
    bool ready() const { return !mounts.empty(); }
    bool contains(unsigned index) const { return index>=first && index-first<mounts.size(); }
};
} // namespace hmh::world
