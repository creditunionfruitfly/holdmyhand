#pragma once
#include "palette.hpp"
#include "flash.hpp"
#include <engine/device/pipeline.hpp>
#include <memory>
#include <optional>

namespace hmh {
namespace ui { class PanelArt; struct Menu; }
class Player {
    Track track;
    Simulation run;
    std::unique_ptr<Review> review;
    engine::gpu::Pipeline pipeline;
    engine::render::Perspective reviewCamera{};
    double lastSample = -1;
    struct Sample {
        double frame, pose;
        ReviewOptions options;
        bool cut, deferred;
    };
    std::optional<Sample> pending;
    std::optional<engine::gpu::RenderTarget> target;
    FlashGuard flashes;
    FlashGuard::Print print{};
    bool moving = false;
    paint::Palette palette;
    unsigned width, height;
    void resize(unsigned w, unsigned h);

public:
    using PrepareScene = void(*)(engine::render::Scene&);
    Player(const engine::gpu::Config& device, std::uint32_t seed, bool lookdev = false, bool paris = false,
           bool measure = false, bool live = false, unsigned stride = hair::cfg::guideStride,
           unsigned samples = studio::stillSamples, ui::PanelArt* panel = nullptr, bool journey = false, bool desert = false, bool city = false,
           bool coast = false, bool inland = false, bool river = false, bool ice = false, bool finale = false,
           PrepareScene prepare = nullptr, Review::Consumed consumed = nullptr);
    glm::vec2 composite(ui::PanelArt&,const ui::Menu&,unsigned ceiling);
    void comfort(Comfort value) {
        if (!value.valid() || !review || pending) throw std::logic_error("Invalid camera controls");
        review->comfort = value;
        lastSample = -1;
    }
    void restart(std::uint32_t seed, bool right, bool separate = false,bool practice = false,
                 std::optional<hmh::run::Route> entry = {});
    void play(double seconds, hmh::run::Input input, unsigned w, unsigned h, hmh::View view,
              bool cut, hair::Dispatch send = nullptr);
    void release() { if (review && review->race) review->race->release(); }
    const audio::Live& mix() const { return review->sound.value(); }
    bool city() const { return review && review->city; }
    void nextLap();
    bool finale() const { return review && review->finale; }
    bool ice() const { return review && review->ice; }
    bool river() const { return review && review->river; }
    bool inland() const { return review && review->inland; }
    bool coast() const { return review && review->coast; }
    bool desert() const { return review && review->desert; }
    bool journey() const { return review && review->journey; }
    const hmh::run::Race& race() const { return review->race.value(); }
    void prepare(double frame, unsigned w, unsigned h, ReviewOptions options, bool cut, hair::Dispatch);
    glm::vec2 present();
    glm::vec2 inspect(double frame, unsigned w, unsigned h, ReviewOptions options, bool cut);
    void frame(double seconds, unsigned w, unsigned h);
#ifdef HMH_GPU_TIMING
    const FrameTimes& cpuTimes() const { return review->timings; }
#endif
#ifdef ENGINE_STUDIO_BENCHMARK
    engine::gpu::BenchmarkSample stamps() const { return pipeline.benchmarkSample(); }
#endif
    rig::Performance* parisTake() { return review && review->paris ? &review->take : nullptr; }
    const Step& state() const { return run.current; }
    std::string adapter() const { return pipeline.adapter(); }
    bool tracing() const { return pipeline.tracing(); }
};
} // namespace hmh
