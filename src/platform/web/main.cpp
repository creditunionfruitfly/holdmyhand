#include "render/pipeline.hpp"
#include "audio/clock.hpp"
#include <emscripten/emscripten.h>

namespace {
std::unique_ptr<hmh::Player> player;
std::string adapter, failure;
glm::vec2 hand;

EM_JS(void, startJob, (const void* pose, unsigned bytes, void* vertices, unsigned size,
                       void* lo, void* hi, unsigned stride, void* shadow, unsigned count), {
    Module['send'](pose, bytes, vertices, size, lo, hi, stride, shadow, count);
});

void send(hmh::hair::Job job) {
    static hmh::hair::Packet packet;
    packet.capture(job);
    startJob(&packet, sizeof(packet), job.vertices.data(), job.vertices.size_bytes(),
             &job.draw.minimum, &job.draw.maximum, sizeof(glm::vec3), job.shadow.data(), job.shadow.size());
}
}

// Copy from Wasm memory. Later asset uploads can invalidate any view of the heap.
EM_JS(void, beginTake, (const float* p, unsigned count), {
    Module['soundData'] = { levels: HEAPF32.slice(p>>2, (p>>2)+count), voices: [] };
});
EM_JS(void, sourcePath, (unsigned id, unsigned at, const float* p, unsigned count), {
    Module['soundData'].voices.push({ id, at, curve: HEAPF32.slice(p>>2, (p>>2)+count) });
});
EM_JS(void, publishBars, (const unsigned* p, unsigned count), {
    Module['scoreData'] = HEAPU32.slice(p>>2, (p>>2)+count);
});

extern "C" {
EMSCRIPTEN_KEEPALIVE int soundPlan(int right) try {
    using namespace hmh::audio;
    static_assert(sizeof(Knot) == 6 * sizeof(float) && sizeof(Levels) == 3 * sizeof(float));
    if (!player || !player->parisTake())
        return -1;
    const Plan plan(*player->parisTake(), right != 0);
    beginTake(&plan.levels[0].music, plan.levels.size() * 3);
    for (const auto& v : plan.voices)
        sourcePath(unsigned(v.sound), v.arrival, &v.curve.front().relative.x, v.curve.size() * 6);
    return int(plan.voices.size());
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE int tempo(unsigned tier, unsigned writable) try {
    using namespace hmh::audio;
    static Clock music;
    static_assert(sizeof(Bar) == 5 * sizeof(unsigned));
    const auto start = music.request(tier, writable);
    publishBars(&music.sequence()[0].first, music.sequence().size() * 5);
    return int(start);
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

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

EMSCRIPTEN_KEEPALIVE int queueTake(double frame, unsigned width, unsigned height, unsigned view,
                                  unsigned light, int right, int cut, int separate) try {
    if (view > unsigned(hmh::View::angle) || light > unsigned(hmh::Light::edge))
        throw std::invalid_argument("Invalid review selection");
    player->prepare(frame, width, height, {hmh::View(view), hmh::Light(light), right != 0},
                    cut != 0, separate ? send : nullptr);
    return 0;
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE int showTake() try {
    hand = player->present();
#ifdef HMH_GPU_TIMING
    const auto& times = player->cpuTimes();
    EM_ASM({ Module['cpuTimes'] = HEAPF64.slice($0 >> 3, ($0 >> 3) + $1); }, times.ms.data(), times.ms.size());
#endif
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
