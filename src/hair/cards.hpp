#pragma once
#include "guides.hpp"
#include "opacity.hpp"

namespace hmh::hair {
// Read the pose during dispatch. Fill the three destinations before
// Review::finish. The scene keeps ownership of all output storage.
struct Job {
    Guides& groom;
    glm::vec3 eye, sun;
    std::span<engine::render::Vertex> vertices;
    engine::render::Draw& draw;
    std::span<std::byte> shadow;
};
using Dispatch = void (*)(Job);

struct Packet {
    glm::mat4 head;
    glm::vec3 eye, sun;
    std::array<Strand, cfg::guides / cfg::guideStride> points;
    void capture(Job job) {
        if (points.size() != job.groom.size()) throw std::logic_error("Unexpected guide count");
        head = job.groom.scalp();
        eye = job.eye;
        sun = job.sun;
        if (job.groom.streaming()) return;
        for (unsigned i = 0; i < points.size(); ++i)
            for (unsigned j = 0; j < cfg::points; ++j)
                points[i][j] = job.groom.point(i, j);
    }
};

class Cards {
    unsigned vertex, batch;
    struct Lock {
        unsigned pigment;
        glm::vec2 turn;
        std::array<glm::vec3, cfg::points> drift;
    };
    std::vector<Lock> locks;
    Opacity light;
    unsigned count;

  public:
    const Opacity& opacity() const { return light; }
    Cards(engine::render::Scene& scene, const Guides& groom, unsigned headNode);
    void dispatch(Dispatch send, engine::render::Scene& scene, Guides& groom, glm::vec3 eye,
                  glm::vec3 sun) {
        const auto scalp = glm::vec3(groom.scalp() * glm::vec4(cfg::colliders[0].b, 1));
        send({groom, eye, sun, std::span(scene.vertices).subspan(vertex, count), scene.draws[batch],
              light.receive(scalp, sun)});
    }
    void update(engine::render::Scene& scene, const Guides& groom, glm::vec3 eye, glm::vec3 source);
};
} // namespace hmh::hair
