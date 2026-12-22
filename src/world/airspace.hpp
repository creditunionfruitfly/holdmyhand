#pragma once
#include "run/race.hpp"
#include <engine/render/scene.hpp>
#include <vector>

namespace hmh::world {
// Distinct formations share a route, material set and camera.
// Fixed node IDs survive both pressure transitions and the lap rewind.
class Airspace {
    enum class Part { hull, spine, crown, bearing, wing, iris, shuttle, compass,
                      cargo, helmet, gloveL, gloveR, bootL, bootR, foil };
    enum class Leg { ascent, station, returnDive };
    struct Rig {
        glm::mat4 base;
        Part part;
        Leg leg;
        unsigned index;
    };
    std::vector<Rig> rigs;
    unsigned firstNode{};
    static bool stage(glm::dmat4&,const Rig&,double metres,double seconds);
    static bool approach(glm::dmat4&,const Rig&,const run::Race&,double frame,double metres);
public:
    void prepare(engine::render::Scene&,unsigned offset);
    void place(engine::render::Scene&,const run::Race&,double frame) const;
    bool ready() const { return !rigs.empty(); }
    bool contains(unsigned node) const { return node>=firstNode && node-firstNode<rigs.size(); }
    bool station(unsigned node) const {
        return contains(node) && rigs[node-firstNode].leg==Leg::station;
    }
    bool moving(unsigned node) const {
        return contains(node) && rigs[node-firstNode].part>=Part::cargo;
    }
};
} // namespace hmh::world
