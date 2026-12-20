#include "pipeline.hpp"
#include "lookdev.hpp"

namespace hmh {
using namespace config;
namespace gpu = engine::gpu;

Player::Player(const gpu::Config& device, std::uint32_t seed, bool lookdev, bool paris)
    : track(!lookdev), run(seed),
      review(lookdev ? std::make_unique<Review>(track,
          device.shaderDirectory.parent_path() / "assets" / "character", paris) : nullptr),
      pipeline(track.scene, device,
          {.shadowResolution = shadowSize, .tracing = gpu::Tracing::raster, .sceneSamples = lookdev ? studio::stillSamples : samples,
           .photometric = true, .reversedDepth = true, .differentialMotion = lookdev}),
      width(device.width), height(device.height) {}

void Player::resize(unsigned w, unsigned h) {
    if (w != width || h != height) {
        pipeline.resize(w, h);
        width = w;
        height = h;
    }
}

glm::vec2 Player::inspect(double frame, unsigned w, unsigned h, ReviewOptions options, bool cut) {
    if (!review) throw std::logic_error("Review scene is inactive");
    cut |= w != width || h != height;
    resize(w, h);
    if (frame != lastSample || cut) reviewCamera = review->place(frame, options, float(w) / h);
    // A paused sample reuses the mesh. Publish zero motion once after a seek
    // or the first repeated frame, then leave the upload revision alone.
    if (cut || (frame == lastSample && moving)) review->stationary();
    moving = !cut && frame != lastSample;
    lastSample = frame;
    const auto& camera = reviewCamera;
    const engine::render::ViewInput view{.camera = camera, .width = w, .height = h,
        .time = float(frame / hz), .sampling = engine::render::Sampling::temporal, .cut = cut};
    gpu::Lighting sun;
    sun.direction = options.light == Light::edge ? studio::edge :
        options.light == Light::low ? studio::low : studio::diffuse;
    sun.radiance *= options.light == Light::edge ? studio::edgeTint :
        options.light == Light::low ? studio::lowTint : studio::diffuseTint;
    sun.exposure = exposure;
    sun.clear = {sky.r, sky.g, sky.b, 1};
    sun.fogColor = glm::vec3(sun.clear);
    sun.fogDensity = review->paris ? haze : 0;
    gpu::Effects effects;
    // Effects are part of the pipeline's history key. Keep its centre fixed
    // in the runner's moving coordinate system, including through the leap.
    effects.center = {0, studio::aimHeight, 0};
    effects.packedMotion = true;
    effects.indirect = 0;
    effects.extent = studio::studioRadius / 2;
    effects.reflections = 0;
    effects.preciseShadowDepth = true;
    effects.filterNormals = true;
    pipeline.draw(view, sun, effects);
    const auto hand = camera.project(review->grip);
    return hand ? hand->uv : glm::vec2(-1);
}

void Player::frame(double seconds, unsigned w, unsigned h) {
    resize(w, h);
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
