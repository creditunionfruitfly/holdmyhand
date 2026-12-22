#pragma once
#include "commands.hpp"
#include "run/race.hpp"
#include <bitset>
#include <string>

namespace hmh::input {
constexpr unsigned actions = unsigned(Command::none);
using Pad = std::bitset<std::size(buttons)>;
struct Layout {
    std::array<std::string, std::size(slots)> keys;
    std::array<unsigned, actions> pad = std::to_array(defaults);
    Layout();
    bool valid() const;
    bool key(unsigned index, std::string name);
    void button(Command command, unsigned value);
    const std::string& first(Command c) const;
    bool operator==(const Layout&) const = default;
};

// Both hosts sample the stick outside the same physical dead zone.
double axis(int raw);
std::string label(const std::string& key);

struct Controls {
    Layout layout;
    std::bitset<std::size(slots)> held;
    Pad pressed;
    double stick{}, tap{};
    run::Action edge{};
    void release();
    Command key(const std::string& code, bool down);
    Command button(unsigned id, bool playing) const;
    void trigger(Command action);
    double steer() const;
    run::Input consume();
};
} // namespace hmh::input
