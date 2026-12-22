#pragma once
#include "hair/cards.hpp"
#include "audio/live.hpp"
#include "run/pose.hpp"
#include "follower.hpp"
#include <optional>
#include "visibility.hpp"
#include "timings.hpp"
#include "contours.hpp"
#include "contact.hpp"
#include "feature.hpp"
#include "lids.hpp"
#include "weave.hpp"
#include "gi/grids.hpp"
#include "ground.hpp"
#include "walkers.hpp"
#include "world/paris.hpp"
#include "world/streaming.hpp"
#include "world/track.hpp"
#include <engine/render/camera.hpp>

namespace hmh {
enum class View { eyes, front, side, rear, face, grip, palm, angle };
enum class Light { soft, low, edge };
struct ReviewOptions {
    View view{};
    Light light{};
    bool right{}, paris{};
};
struct Review {
    FrameTimes timings;
    Track& stage;
    bool paris, journey, desert, city, coast, inland, river, ice, finale;
    unsigned solar{}, dry{}, quayLight{}, shelfLight{}, planet{}, landmark{};
    float faceShade{}, gripShade{};
    std::vector<std::uint8_t> orbitalShadows;
    quay::Paris quay;
    world::Passage passage;
    gi::grid::Environment field;
    GroundLight ground;
    rig::Performance take;
    Visibility visibility;
    ContactLight contact;
    iris::Adaptation pupil;
    FeatureNormals details;
    Lids lids;
    Weave weave;
    Contours contours;
    hair::Guides guides;
    hair::Cards cards;
    Walkers walkers;
    Mobs mobs;
    glm::vec3 grip{};
    std::optional<run::Race> race;
    std::optional<audio::Live> sound;
    bool hand{};
    Comfort comfort;
    Follower follower;
    // Optional host notification. The file's bytes are no longer needed.
    using Consumed = void(*)(const char* name);
    Review(Track& track, const std::filesystem::path& folder, bool paris, bool live = false,
           unsigned stride = hair::cfg::guideStride, bool through = false, bool toSahara = false, bool toTokyo = false,
           bool toBeach = false, bool toCreek = false, bool toNeva = false, bool toIce = false, bool toSpace = false,
           Consumed consumed = nullptr);
    void restart(std::uint32_t seed, bool right, bool separate = false,bool practice = false,
                 std::optional<run::Route> entry = {});
    void nextLap();
    void crossings(double frame);
    double advance(double seconds, run::Input input);
    void stationary();
    engine::render::Perspective place(double frame, const ReviewOptions& options, float aspect,
                                      hair::Dispatch send = nullptr);
    void finish();
};
} // namespace hmh
