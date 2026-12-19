#include "pipeline.hpp"

namespace hmh {
using namespace config;
namespace gpu = engine::gpu;

Player::Player(const gpu::Config& device, std::uint32_t seed)
    : run(seed), pipeline(track.scene, device,
          {.shadowResolution = shadowSize, .tracing = gpu::Tracing::raster, .sceneSamples = samples,
           .photometric = true, .reversedDepth = true}),
      width(device.width), height(device.height) {}

void Player::frame(double seconds, unsigned w, unsigned h) {
    if (w != width || h != height) {
        pipeline.resize(w, h);
        width = w;
        height = h;
    }
    const float z = track.place(run, run.advance(seconds));
    const glm::vec3 eye{0, eyeHeight, z};
    const auto forward = glm::normalize(glm::vec3{0, (shoulder - eyeHeight) / 2, -link});
    engine::render::ViewInput view{
        .camera = {eye, forward, glm::radians(fov), float(w) / float(h), nearClip, farClip},
        .width = w, .height = h, .sampling = engine::render::Sampling::temporal};
    gpu::Lighting sun;
    sun.direction = {sunX, sunY, sunZ};
    sun.exposure = exposure;
    sun.clear = glm::vec4(sky.r, sky.g, sky.b, 1);
    sun.fogColor = glm::vec3(sun.clear);
    sun.fogDensity = haze;
    gpu::Effects effects;
    effects.center = eye;
    effects.reflections = 0;
    pipeline.draw(view, sun, effects);
}
} // namespace hmh
