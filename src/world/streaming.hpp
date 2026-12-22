#pragma once
#include "run/race.hpp"
#include "river.hpp"
#include "shelf.hpp"
#include "airspace.hpp"
#include <engine/world/coordinates.hpp>
#include <engine/render/scene.hpp>
#include <filesystem>

namespace hmh::world {
// All requested stages are decoded before the Pipeline receives the scene.
// No scene topology or asset IO changes between finish lines.
class Passage {
    enum class Part { stone, mechanism, regulator, orbit, streamer, train, person, shoe, animal, crown, flag, launch, trail, sail, gum, pump };
    enum class Set { clock, canyon, district, strand, inland };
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
    unsigned far{}, limit{}, horizon{}, ridge{};
    River river;
    IceShelf shelf;
    Airspace skies;
    bool arrived{};
    void stage(engine::render::Scene&,engine::render::Scene&,Set);
public:
    void prepare(engine::render::Scene&, const std::filesystem::path& file);
    void prepareSand(engine::render::Scene&, const std::filesystem::path& file);
    void prepareCity(engine::render::Scene&, const std::filesystem::path& file);
    void prepareBeach(engine::render::Scene&, const std::filesystem::path& file);
    void prepareCreek(engine::render::Scene&, const std::filesystem::path& file);
    void prepareNeva(engine::render::Scene&, const std::filesystem::path& file);
    void prepareIce(engine::render::Scene&, const std::filesystem::path& file);
    void prepareFlight(engine::render::Scene&, const std::filesystem::path& file);
    const Airspace& air() const { return skies; }
    void place(engine::render::Scene&,const run::Race&,double frame);
    bool resident() const { return end>begin; }
    bool incoming(unsigned node) const { return node>=begin && node<end; }
    bool three() const { return far>end; }
    bool sand(unsigned node) const { return node>=end && node<far; }
    bool four() const { return limit>far; }
    bool city(unsigned node) const { return node>=far && node<limit; }
    bool five() const { return horizon>limit; }
    bool beach(unsigned node) const { return node>=limit && node<horizon; }
    bool six() const { return ridge>horizon; }
    bool bush(unsigned node) const { return node>=horizon && node<ridge; }
    bool seven() const { return river.ready(); }
    bool onNeva(unsigned node) const { return river.contains(node); }
    bool eight() const { return shelf.ready(); }
    bool onIce(unsigned node) const { return shelf.contains(node); }
    static glm::mat4 creek(const run::Race&,unsigned gate,double frame);
    static glm::mat4 gust(const run::Race&,unsigned gate,double frame);
    static glm::mat4 launch(unsigned number,double frame,bool foam=false);
    static glm::mat4 street(const run::Race&,unsigned gate,double frame);
    static glm::vec3 express(double frame);
    static glm::mat4 crossing(const run::Race&,unsigned gate,double frame);
    static glm::mat4 mechanism(const run::Race&,unsigned gate,unsigned flight,double frame);
};
} // namespace hmh::world
