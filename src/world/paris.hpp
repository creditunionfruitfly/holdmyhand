#pragma once
#include "paris-config.hpp"
#include <engine/render/scene.hpp>
#include <filesystem>

namespace hmh::quay {
// The authored take is sampled independently of the gameplay simulation.
struct Paris {
    struct Attachment {
        unsigned node, crossing;
    };
    std::vector<float> authoredZ,authoredY;
    std::vector<Attachment> props;
    int sky = -1;
    void load(engine::render::Scene& scene, const std::filesystem::path& file);
    void place(engine::render::Scene& scene, double frame, glm::vec2 below = {}) const;
};
glm::mat4 pose(Crossing event, double frame, double distance);
} // namespace hmh::quay
