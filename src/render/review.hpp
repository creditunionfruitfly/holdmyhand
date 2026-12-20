#pragma once
#include "hair/cards.hpp"
#include "visibility.hpp"
#include "timings.hpp"
#include "contours.hpp"
#include "contact.hpp"
#include "feature.hpp"
#include "lids.hpp"
#include "weave.hpp"
#include "gi/grids.hpp"
#include "ground.hpp"
#include "world/paris.hpp"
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
    bool paris;
    quay::Paris quay;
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
    glm::vec3 grip{};
    Review(Track& track, const std::filesystem::path& folder, bool paris);
    void stationary();
    engine::render::Perspective place(double frame, const ReviewOptions& options, float aspect,
                                      hair::Dispatch send = nullptr);
    void finish();
};
} // namespace hmh
