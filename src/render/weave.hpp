#pragma once
#include <engine/render/scene.hpp>

namespace hmh {
// Woven cotton on both players. Project in metres before skinning so a
// thread follows a bent elbow. Only UV seams need duplicate vertices.
class Weave {
    struct Point {
        unsigned source, id;
        glm::vec2 uv;
    };
    std::vector<Point> points;

  public:
    explicit Weave(engine::render::Scene&);
    void update(engine::render::Scene&) const;
};
} // namespace hmh
