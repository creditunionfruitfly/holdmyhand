#include "render/pipeline.hpp"
#include <emscripten/emscripten.h>

namespace {
std::unique_ptr<hmh::Player> player;
std::string adapter, failure;
}

extern "C" {
EMSCRIPTEN_KEEPALIVE int startRun(unsigned width, unsigned height, std::uint32_t seed) try {
    player = std::make_unique<hmh::Player>(
        engine::gpu::Config{.width = width, .height = height, .shaderDirectory = "/shaders",
                            .canvas = "#view"}, seed);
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

EMSCRIPTEN_KEEPALIVE double metres() { return player->state().metres; }
EMSCRIPTEN_KEEPALIVE const char* gpuAdapter() { return adapter.c_str(); }
EMSCRIPTEN_KEEPALIVE int gpuTracing() { return player->tracing(); }
EMSCRIPTEN_KEEPALIVE const char* runError() { return failure.c_str(); }
}
