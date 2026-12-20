#pragma once
#include <engine/render/scene.hpp>

namespace hmh {
// The render mesh has fixed connectivity. Skin and morph the original mesh,
// then update its extra edge points. Collision and the source rig stay intact.
class Contours {
    struct Edge {
        unsigned a, b;
    };
    struct Batch {
        unsigned draw, first, end;
    };
    unsigned offset;
    std::vector<Edge> edges;
    std::vector<Batch> batches;
    void split(engine::render::Scene&);

  public:
    explicit Contours(engine::render::Scene&);
    void update(engine::render::Scene&) const;
    std::size_t size() const { return edges.size(); }
};
} // namespace hmh
