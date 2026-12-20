#include "render/pipeline.hpp"
#include <emscripten/emscripten.h>

namespace {
std::unique_ptr<hmh::Player> player;
std::string adapter, failure;
glm::vec2 hand;
}

extern "C" {
EMSCRIPTEN_KEEPALIVE int startRun(unsigned width, unsigned height, std::uint32_t seed,
                                  int review, int paris) try {
    player = std::make_unique<hmh::Player>(
        engine::gpu::Config{.width = width, .height = height, .shaderDirectory = "/shaders",
                            .canvas = "#view"}, seed, review != 0, paris != 0);
    adapter = player->adapter();
    return 0;
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE double drawRun(double seconds, unsigned width, unsigned height) try {
    player->frame(seconds, width, height);
    return double(player->state().tick);
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE int showTake(double frame, unsigned width, unsigned height, unsigned view,
                                 unsigned light, int right, int cut) try {
    if (view > unsigned(hmh::View::angle) || light > unsigned(hmh::Light::edge))
        throw std::invalid_argument("Invalid review selection");
    hand = player->inspect(frame, width, height, {hmh::View(view), hmh::Light(light), right != 0}, cut != 0);
    return 0;
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE double gripX() { return hand.x; }
EMSCRIPTEN_KEEPALIVE double gripY() { return hand.y; }
EMSCRIPTEN_KEEPALIVE int samplesPerStill() { return int(engine::render::ViewInput{}.period); }
EMSCRIPTEN_KEEPALIVE double metres() { return player->state().metres; }
EMSCRIPTEN_KEEPALIVE const char* gpuAdapter() { return adapter.c_str(); }
EMSCRIPTEN_KEEPALIVE int gpuTracing() { return player->tracing(); }
EMSCRIPTEN_KEEPALIVE const char* runError() { return failure.c_str(); }
}
