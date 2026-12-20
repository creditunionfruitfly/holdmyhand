#pragma once
#include "groom.hpp"
#include <memory>
#include "rig/performance.hpp"

namespace hmh::hair {
using Strand = std::array<glm::vec3, cfg::points>;

// CPU reference for the scripted review. Never queried by simulation.
class Record;
class Guides {
    struct State {
        Strand rest, current, previous, velocity{};
        std::array<float, cfg::points> length{}, pin{}, pull{};
    };
    struct Shape {
        glm::vec3 a, b;
        float radius;
    };
    struct Pose {
        glm::mat4 head;
        std::array<Shape, std::size(cfg::colliders) + 6> body;
        glm::vec3 force;
    };
    std::shared_ptr<Record> recording;
    Pose last{};
    std::vector<State> curves;
    std::vector<std::array<glm::vec3, 3>> roots;
    int tick = -1;
    bool right{};
    float blend{};
    Pose pose(const rig::Performer& her, unsigned frame) const;
    void solve(const Pose& to);

public:
    explicit Guides(const std::filesystem::path& file, unsigned stride = cfg::guideStride);
    const glm::mat4& scalp() const { return last.head; }
    void load(const std::filesystem::path& path);
    void seek(rig::Performance& take, double frame, bool rightHand);
    std::size_t size() const { return curves.size(); }
    // All guide roots first, then the exposed temple bindings.
    const auto& parting() const { return roots; }
    const Strand& rest(unsigned i) const { return curves[i].rest; }
    glm::vec3 point(unsigned i, unsigned k) const {
        const auto& s = curves[i];
        if (recording) return s.current[k];
        return glm::mix(s.previous[k], s.current[k], blend);
    }
};
} // namespace hmh::hair
