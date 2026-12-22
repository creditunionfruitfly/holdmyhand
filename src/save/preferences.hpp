#pragma once
#include "input/controls.hpp"
#include "journey.hpp"
#include "render/follower.hpp"
#include <iosfwd>

namespace hmh::ui {
enum class Setting { fov, pull, bob, shake, kick, fringe, shutter, vibration, music, effects, voice, celebrate, count };
struct Preferences {
    input::Layout layout;
    Comfort lens;
    float vibration = hmh::lens::vibration, music = 1, effects = 1, voice = 1;
    bool right{}, audible = true;
    unsigned best{};
    Journey journal;
    bool reduced() const;
    void motion(bool reduce);
    void adjust(Setting id, int direction);
    float value(Setting id) const;
    bool read(std::istream&);
    void save(std::ostream&) const;
};
} // namespace hmh::ui
