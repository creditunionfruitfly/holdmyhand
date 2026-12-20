#pragma once
#include "menu.hpp"
#include "board.hpp"
#include "display.hpp"
#include <engine/device/hud.hpp>
#include <filesystem>

namespace hmh::ui {
class PanelArt {
    engine::gpu::Hud hud;
    std::array<float,style::columns*style::columns> advances{};
    unsigned font = engine::gpu::HudQuad::none;
    float factor{}, height{}, width{};
    using Ink = glm::vec4;
    void box(float x, float y, float w, float h, Ink ink);
    void text(std::string_view value, float x, float y, float size, Ink ink, float anchor=0);
    void foyer(const Menu&,const run::State&);
    void action(const run::Race&);
public:
    engine::render::Scene& install(engine::render::Scene&,const std::filesystem::path&);
    const engine::gpu::Hud& draw(const Menu&,const run::Race&,unsigned w,unsigned h,bool feed=false);
};
} // namespace hmh::ui
