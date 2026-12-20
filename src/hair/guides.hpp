#pragma once
#include "groom.hpp"
#include "config.hpp"
#include <optional>
#include <memory>
#include <span>
#include <stdexcept>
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
public:
    struct Shape {
        glm::vec3 a, b;
        float radius;
    };
    struct Pose {
        glm::mat4 head;
        std::array<Shape, std::size(cfg::colliders) + 6> body;
        glm::vec3 force;
    };
    // One clamped frame of input plus the optional initial pose. Each
    // strip of independent curves consumes the same uninterrupted stream.
    struct Motion {
        glm::mat4 head;
        float blend;
        unsigned reset{}, count{};
        std::array<Pose, 1 + unsigned(config::hz * config::maxFrame)> ticks;
        void append(const Pose& state) { ticks.at(count++) = state; }
    };
private:
    std::optional<Motion> batch;
    std::shared_ptr<Record> recording;
    Pose last{};
    glm::mat4 currentHead{1};
    glm::vec3 wind{};
    std::vector<Strand> output;
    std::vector<State> curves;
    std::vector<std::array<glm::vec3, 3>> roots;
    int tick = -1;
    bool right{};
    float blend{};
    Pose pose(const rig::Performer& her, unsigned frame) const;
    void solve(const Pose& to);
    void settleAt(const Pose&);
    void interpolate();

public:
    explicit Guides(const std::filesystem::path& file, unsigned stride = cfg::guideStride);
    const glm::mat4& scalp() const { return output.empty() ? last.head : currentHead; }
    // Physical updates follow fixed ticks. Project intermediate points onto
    // the interpolated scalp without feeding them back into the next tick.
    void begin(const rig::Performer& her, bool separate = false);
    bool streaming() const { return batch.has_value(); }
    template<class F> void consume(F submit) {
        auto& input = batch.value();
        submit(input, std::span(output));
        input.reset = input.count = 0;
    }
    // Workers own disjoint ranges and retain velocity between messages.
    void partition(unsigned id, unsigned count);
    std::span<const Strand> apply(const Motion&);
    void step(const rig::Performer& her, double rightMetres, double forwardMetres,
              glm::vec3 air = {});
    void sample(const rig::Performer& her, float alpha);
    void load(const std::filesystem::path& path);
    // An isolated renderer receives the solved points, including any
    // subframe interpolation. Never mix them with another motion source.
    void restore(const glm::mat4& head, std::span<const Strand> controls) {
        if (controls.size() != size() || recording || tick >= 0)
            throw std::logic_error("Unexpected external groom pose");
        last.head = head;
        for (unsigned i = 0; i < size(); ++i)
            curves[i].current = controls[i];
        blend = 1;
    }
    void seek(rig::Performance& take, double frame, bool rightHand);
    std::size_t size() const { return curves.size(); }
    // All guide roots first, then the exposed temple bindings.
    const auto& parting() const { return roots; }
    const Strand& rest(unsigned i) const { return curves[i].rest; }
    glm::vec3 point(unsigned i, unsigned k) const {
        if (!output.empty()) return output[i][k];
        const auto& s = curves[i];
        if (recording || blend == 1) return s.current[k];
        return glm::mix(s.previous[k], s.current[k], blend);
    }
};
} // namespace hmh::hair
