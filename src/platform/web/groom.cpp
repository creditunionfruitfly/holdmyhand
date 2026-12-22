#include "hair/cards.hpp"
#include <emscripten/emscripten.h>
#include <type_traits>

using namespace hmh::hair;
namespace {
engine::render::Scene scene;
std::unique_ptr<Guides> groom;
std::unique_ptr<Cards> cards;
Packet pose;
Guides::Motion motion;
static_assert(std::is_trivially_copyable_v<Guides::Motion>);
std::array<glm::vec3, 2> box;
static_assert(std::is_trivially_copyable_v<Packet> && std::is_trivially_copyable_v<engine::render::Vertex>);
} // namespace

extern "C" {
EMSCRIPTEN_KEEPALIVE void startGroom(unsigned stride) {
    groom = std::make_unique<Guides>("her.hair.bin",stride);
    cards = std::make_unique<Cards>(scene, *groom, 0);
}

EMSCRIPTEN_KEEPALIVE unsigned maxParts() { return cfg::guideStride; }
EMSCRIPTEN_KEEPALIVE void startSolver(unsigned index, unsigned count, unsigned stride) {
    groom = std::make_unique<Guides>("her.hair.bin",stride);
    groom->partition(index,count);
}
EMSCRIPTEN_KEEPALIVE Guides::Motion* motionPlan() { return &motion; }
EMSCRIPTEN_KEEPALIVE unsigned motionBytes() { return sizeof(motion); }
EMSCRIPTEN_KEEPALIVE const Strand* runPlan() { return groom->apply(motion).data(); }
EMSCRIPTEN_KEEPALIVE unsigned pointBytes() { return groom->size() * sizeof(Strand); }
EMSCRIPTEN_KEEPALIVE Strand* packetPoints() { return pose.points.data(); }

EMSCRIPTEN_KEEPALIVE Packet* packet() { return &pose; }
EMSCRIPTEN_KEEPALIVE unsigned packetBytes() { return pose.bytes(*groom); }
EMSCRIPTEN_KEEPALIVE unsigned vertexBytes() { return scene.vertices.size() * sizeof(engine::render::Vertex); }
EMSCRIPTEN_KEEPALIVE const std::byte* grid() { return cards->opacity().shadow().data(); }
EMSCRIPTEN_KEEPALIVE unsigned gridBytes() { return cards->opacity().shadow().size(); }
EMSCRIPTEN_KEEPALIVE const glm::vec3* limits() { return box.data(); }
EMSCRIPTEN_KEEPALIVE unsigned boxBytes() { return sizeof(box); }

EMSCRIPTEN_KEEPALIVE const engine::render::Vertex* build() {
    groom->restore(pose.head, pose.active(*groom));
    cards->update(scene, *groom, pose.eye, pose.sun);
    const auto& draw = scene.draws.front();
    box = {draw.minimum, draw.maximum};
    return scene.vertices.data();
}
}
