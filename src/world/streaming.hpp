#pragma once
#include "run/race.hpp"
#include <engine/world/coordinates.hpp>
#include <engine/render/scene.hpp>
#include <filesystem>

namespace hmh::world {
// Both review stages are decoded before the Pipeline receives the scene.
// No scene topology or asset IO changes between the two finish lines.
class Passage {
    enum class Part { stone, mechanism, regulator, orbit };
    struct Attachment {
        unsigned node;
        Part part;
        unsigned number{}, lane{};
        glm::mat4 local{1};
    };
    struct Chunk {
        engine::world::Position origin;
        std::vector<Attachment> parts;
    };
    engine::world::Grid grid{config::chunkMetres};
    std::vector<Chunk> chunks;
    std::vector<unsigned> outgoing;
    unsigned begin{}, end{};
    bool arrived{};
public:
    void prepare(engine::render::Scene&, const std::filesystem::path& file);
    void place(engine::render::Scene&,const run::Race&,double frame);
    bool resident() const { return end>begin; }
    bool incoming(unsigned node) const { return node>=begin && node<end; }
    static glm::mat4 mechanism(const run::Race&,unsigned gate,unsigned flight,double frame);
};
} // namespace hmh::world
