#include "pipeline.hpp"
#include "ui/panel.hpp"
#include <engine/device/pacing.hpp>
#include <chrono>
#include "lookdev.hpp"
#include "daylight.hpp"
#include "gi/day.hpp"
#include "gi/descent.hpp"
#include <numbers>
#include <cmath>

namespace hmh {
using namespace config;
namespace gpu = engine::gpu;

Player::Player(const gpu::Config& device, std::uint32_t seed, bool lookdev, bool paris,
               [[maybe_unused]] bool measure, bool live, unsigned stride, unsigned coverage,
               ui::PanelArt* panel, bool journey, bool desert, bool city, bool coast, bool inland, bool river, bool ice, bool finale, PrepareScene prepare, Review::Consumed consumed)
    : track(!lookdev), run(seed),
      review(lookdev ? std::make_unique<Review>(track,
          device.shaderDirectory.parent_path() / "assets" / "character", paris, live, stride, journey, desert, city, coast, inland, river, ice, finale, consumed) : nullptr),
      pipeline([&]() -> engine::render::Scene& {
          if (panel) panel->install(track.scene,device.shaderDirectory.parent_path() / "assets/ui/lettering.pack");
          if (prepare) prepare(track.scene);
          return track.scene;
      }(), device,
          {.shadowResolution = shadowSize, .tracing = gpu::Tracing::raster, .sceneSamples = lookdev ? coverage : samples,
           .photometric = true, .reversedDepth = true,
           .environment = lookdev && paris ? &review->field : nullptr,
#ifdef ENGINE_STUDIO_BENCHMARK
           .benchmark = measure,
#endif
           .differentialMotion = lookdev}),
      width(device.width), height(device.height) {
    if (review) {
        review->field = {};
        palette.prepare(*review,coverage==1);
    }
}

void Player::restart(std::uint32_t seed, bool right, bool separate,bool practice,std::optional<hmh::run::Route> entry) {
    if (!review || pending) throw std::logic_error("Invalid restart");
    flashes.enabled = false;
    review->restart(seed,right,separate,practice,entry);
    lastSample = -1;
}

void Player::nextLap() {
    if (!review || pending) throw std::logic_error("Unexpected lap");
    review->nextLap();
}

void Player::play(double seconds, hmh::run::Input input, unsigned w, unsigned h, hmh::View view,
                  bool cut, hair::Dispatch send) {
    if (!review || !review->race || pending) throw std::logic_error("Invalid play request");
    review->timings.begin();
    const auto hearts = review->race->now.hearts;
    const auto frame = review->advance(seconds,input);
    const auto& race = *review->race;
    // Presentation time never flows into the replay.
    const auto clock = std::chrono::steady_clock::now().time_since_epoch();
    print = flashes.frame(std::chrono::duration<double>(clock).count(),race.now.hearts < hearts,
                          run::Pose(race,race.alpha()),review->comfort);
    prepare(frame,w,h,{view,Light::soft,review->hand,true},cut || lastSample < 0,send);
}

void Player::resize(unsigned w, unsigned h) {
    if (w != width || h != height) {
        pipeline.resize(w, h);
        width = w;
        height = h;
    }
}

glm::vec2 Player::inspect(double frame, unsigned w, unsigned h, ReviewOptions options, bool cut) {
    prepare(frame, w, h, options, cut, nullptr);
    return present();
}

void Player::prepare(double frame, unsigned w, unsigned h, ReviewOptions options, bool cut,
                     hair::Dispatch send) {
    if (!review || pending) throw std::logic_error("Unexpected review request");
    if (!review->race) review->timings.begin();
    cut |= w != width || h != height;
    resize(w, h);
    // Wet sand stops forward travel while the hands, impact and hair
    // still advance. Consume every live pose even at the same course
    // position. A real pause freezes both clocks and reuses the mesh.
    const auto pose = review->race ? review->race->now.tick + review->race->alpha() : frame;
    const bool sample = pose != lastSample || cut;
    if (sample) reviewCamera = review->place(frame, options, float(w) / h, send);
    pending = Sample{frame, pose, options, cut, sample && send};
}

glm::vec2 Player::composite(ui::PanelArt& panel, const ui::Menu& menu, unsigned ceiling) {
    const auto area = double(ceiling)*ceiling*config::height/config::width;
    const auto scale = float(std::min(1.,std::sqrt(area/(double(width)*height))));
    auto next = gpu::scaledTarget(width,height,scale);
    if (next && next->width==width && next->height==height) next.reset();
    if (target!=next) {
        target=next;
        if (target) {
            pipeline.setHud({});
            pipeline.setTargets({&*target,1});
        } else pipeline.setTargets({});
    }
    const auto& hud = panel.draw(menu,race(),width,height,target.has_value());
    if (!target) pipeline.setHud(hud);
    auto grip=present();
    if (target) {
        pipeline.present(hud);
        review->timings.lap(FrameTimes::submit);
    }
    return grip;
}

glm::vec2 Player::present() {
    if (!pending) throw std::logic_error("Missing review request");
    const auto [frame, pose, options, cut, deferred] = *pending;
    pending.reset();
    if (deferred) review->finish();
    const auto w = target ? target->width : width, h = target ? target->height : height;
    // A paused sample reuses the mesh. Publish zero motion once after a seek
    // or the first repeated frame, then leave the upload revision alone.
    if (cut || (pose == lastSample && moving)) review->stationary();
    moving = !cut && pose != lastSample;
    lastSample = pose;
    const auto& camera = reviewCamera;
    const auto distance=review->paris ? float(rig::course(frame).metres) : -1.f;
    const bool home=review->finale && distance>=flight::acting::plant;
    const engine::render::ViewInput view{.camera = camera, .width = w, .height = h,
        .time = review->finale && distance>=flight::flare ? 0.f : float(frame / hz), .sampling = engine::render::Sampling::temporal, .cut = cut};
    gpu::Lighting sun;
    sun.direction = options.light == Light::edge ? studio::edge :
        options.light == Light::low ? studio::low : studio::diffuse;
    sun.radiance *= options.light == Light::edge ? studio::edgeTint :
        options.light == Light::low ? studio::lowTint : studio::diffuseTint;
    sun.exposure = exposure;
    sun.clear = {sky.r, sky.g, sky.b, 1};
    sun.fogColor = glm::vec3(sun.clear);
    if (review->paris) {
        sun.direction = gi::sunlight();
        sun.radiance = gi::day::direct;
        sun.exposure = std::exp2(gi::day::ev);
        sun.fogDensity = std::log(2.f) / gi::day::hazeDistance;
        sun.fogColor = gi::day::diffuse / std::numbers::pi_v<float>;
    }
    gpu::Effects effects;
    // Effects are part of the pipeline's history key. Keep its centre fixed
    // in the runner's moving coordinate system, including through the leap.
    effects.center = {0, studio::aimHeight, 0};
    effects.packedMotion = true;
    // Identical views can integrate every subpixel, including silhouettes.
    // Transitioning between this and motion resets the pipeline history.
    effects.recenter = !moving;
    effects.indirect = 0;
    effects.extent = studio::studioRadius / (review->paris ? 1 : 2);
    effects.extendSunReceivers = review->paris;
    effects.reflections = 0;
    effects.preciseShadowDepth = true;
    effects.filterNormals = true;
    effects.finish.filmic = true;
    if (review->race) {
        // Paris interprets the lens spread as lateral colour, and uses
        // the bloom channel to admit a bounded neutral impact vignette.
        effects.finish.shutter = moving ? print.smear : 0;
        effects.finish.defocus = print.fringe;
        effects.finish.maxBlurPixels = lens::blurRadius;
        effects.finish.bloom = print.edge;
    }
    const float travel = home ? 0.f : distance;
    if (review->desert) {
        effects.continuousLighting=true;
        sun.direction=gi::erg::key(travel);
        sun.radiance=glm::mix(sun.radiance,gi::erg::direct,gi::erg::phase(travel));
    }
    if (review->city) {
        sun.direction=gi::neon::key(travel);
        sun.radiance=glm::mix(sun.radiance,gi::neon::direct,gi::neon::phase(travel));
    }
    if(review->coast && travel>=miami::start) {
        sun.direction=gi::tide::key(travel);
        sun.radiance=glm::mix(sun.radiance,gi::tide::direct,gi::tide::phase(travel));
    }
    if(review->inland && travel>=australia::start) {
        sun.direction=gi::ember::key(travel);
        sun.radiance=glm::mix(sun.radiance,gi::ember::direct,gi::ember::phase(travel));
    }
    if(review->river && travel>=neva::start) {
        sun.direction=gi::night::key(travel);
        sun.radiance=glm::mix(sun.radiance,gi::night::direct,gi::night::phase(travel));
    }
    const bool air=review->finale && travel>=flight::start;
    if(air) {
        const gi::arc::Light light(travel);
        sun.direction=light.direction;
        sun.radiance=light.radiance;
    } else if(review->ice && travel>=polar::start) {
        sun.direction=gi::frost::key(travel);
        sun.radiance=glm::mix(sun.radiance,gi::frost::direct,gi::frost::phase(travel));
    }
    const paint::Style style{{},*review,air ? palette.air : palette.ground,travel};
    if (target) pipeline.renderTo(0,view,sun,effects,style);
    else pipeline.draw(view,sun,effects,style);
    review->timings.lap(FrameTimes::submit);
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
