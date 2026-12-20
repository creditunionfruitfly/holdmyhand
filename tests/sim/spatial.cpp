#include "audio/spatial.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace hmh;
using namespace hmh::audio;
void require(bool condition, const char* text) {
    if (!condition)
        throw std::runtime_error(text);
}

int main(int argc, char** argv) try {
    if (argc != 2)
        return 1;
    const float speed = float(config::takeSpeed);
    const vec3 ahead(0, 0, -1);
    const auto v = ahead * speed;
    const double c = timing::air;
    require(doppler(ahead, {}, v) == float((c + speed) / c), "approaching listener");
    require(doppler(ahead, -v, {}) == float(c / (c - speed)), "approaching source");
    require(doppler(ahead, v, {}) == float(c / (c + speed)), "retreating source");
    require(doppler(ahead, v, v) == 1 && doppler(ahead, v, {}, 0) == 1, "co-motion or vacuum");
    require(doppler({}, v, -v) == 1, "coincident");
    try {
        (void)doppler(ahead, -ahead * float(c), v);
        return 2;
    } catch (const std::invalid_argument&) {
    }

    engine::render::Scene scene;
    rig::Performance take(scene, argv[1]);
    take.sample(config::shockFrame, true);
    const auto eyes = take.runner.eyes();
    const auto grip = take.grip();
    const auto sheet = spotTake();
    for (bool right : {false, true}) {
        const Plan plan(take, right);
        require(take.rightHand && take.runner.eyes() == eyes && take.grip() == grip, "changed active pose");
        require(plan.voices.size() == sheet.size(), "lost a cue");
        require(std::ranges::is_sorted(plan.voices, {}, &Voice::arrival), "arrival order");
        require(!plan.levels.front().master && !plan.levels.back().master, "master ramp");
        require(plan.levels[config::shockFrame].music < gain(level::score), "no reaction dip");
        bool dip = false, pass = false, side = false;
        for (auto levelAt : plan.levels) {
            require(levelAt.master >= 0 && levelAt.master <= 1, "bad master");
            dip |= levelAt.ambience < gain(level::street);
        }
        float lo = 1, hi = 1;
        for (auto& voice : plan.voices) {
            auto& keys = voice.curve;
            require(keys.size() > 1 && keys.front().cursor == 0, "invalid read start");
            const auto delay = glm::length(keys.front().relative) * rate / c;
            const auto matches = [&](const Cue& cue) {
                return voice.sound == cue.sound && std::abs(double(voice.arrival) - cue.sample - delay) <= .5;
            };
            require(std::ranges::any_of(sheet, matches), "travel delay");
            if (voice.sound == Sound::gasp)
                side = right ? keys.front().relative.x > 0 : keys.front().relative.x < 0;
            if (voice.sound == Sound::cask)
                pass |= keys.front().ratio > 1 && keys.back().ratio < 1;
            auto cursor = -1.f;
            for (auto& key : keys) {
                require(key.cursor > cursor && key.amplitude > 0 && std::isfinite(key.amplitude) &&
                            key.ratio > 0 && std::isfinite(key.ratio),
                        "invalid modulation");
                lo = std::min(lo, key.ratio);
                hi = std::max(hi, key.ratio);
                cursor = key.cursor;
            }
            require(cursor >= voice.clip().frames || voice.arrival + (keys.size() - 1) * stride >= duration,
                    "cut off");
        }
        require(dip && pass && side, "duck, barrel pass or hand reflection");
        std::cout << (right ? "right" : "left") << " hand. Ratio " << lo << " to " << hi << '\n';
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 3;
}
