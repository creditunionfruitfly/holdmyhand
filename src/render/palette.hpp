#pragma once
#include "review.hpp"
#include <engine/render/renderer.hpp>
#include <span>
#include <vector>

namespace hmh::paint {
namespace r=engine::render;

// RaySynapse configures every draw, including hidden stages, to preserve
// motion history. Resolve names, stage membership and shadow policy once.
// Keep the contact volumes and the light reaching the actors live.
struct Brush {
    enum class Light : unsigned char { material, constant, face, grip };
    float shader{}, tag{};
    Light light{};
    bool receiver{}, shadow{};

    Brush(const r::Scene& scene, unsigned index, bool single, const GroundLight* ground,
          const world::Passage* passage, bool airborne);
};

struct Palette {
    std::vector<Brush> ground, air;
    void prepare(const Review& review,bool single);
};

struct Style : r::ScenePolicy {
    const Review& review;
    std::span<const Brush> brushes;
    float travel;

    void configure(unsigned index,const r::Material&,r::DrawStyle& out) const {
        const auto& b=brushes[index];
        const auto& scene=review.stage.scene;
        out.detail.x=b.shader;
        out.detail.y=travel;
        if (b.light==Brush::Light::constant) out.detail.z=b.tag;
        else if (b.light!=Brush::Light::material && travel>=miami::start)
            out.detail.z=b.light==Brush::Light::grip ? review.gripShade : review.faceShade;
        if (b.receiver && out.detail.w==0)
            out.detail.w=-float(review.ground.mask(scene,scene.draws[index]));
        if (travel>=0 && index<scene.deform.firstDraw) out.castsShadow=b.shadow;
    }
};
} // namespace hmh::paint
