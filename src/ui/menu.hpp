#pragma once
#include "save/preferences.hpp"

namespace hmh::ui {
enum class Screen { ready, running, paused, won, lost };
enum class Panel { home, settings, bindings, map };
enum class Row { run, skip, retry, map, practice, home, grip, reduce, sound, settings, keys, quit, count };
enum class Intent { none, play, restart, swap, exit, home, lap };
enum class Nav { up, down, left, right, accept, back };
struct Menu {
    Preferences prefs;
    Screen screen{};
    Panel panel{};
    unsigned row{}, column{};
    bool binding{}, clean{}, connected{}, muted{};
    unsigned entry{1}, last{1};
    bool review{}, practice{}, finale{};
    unsigned stops() const { return std::min(last,run::Race::places); }
    bool victory() const { return finale && screen==Screen::won && !practice; }
    bool active() const { return screen == Screen::running; }
    void show(Screen next);
    bool available(Row id) const;
    unsigned bindingSlots() const;
    unsigned slot() const;
    bool pad() const;
    Intent navigate(Nav key);
};
} // namespace hmh::ui
