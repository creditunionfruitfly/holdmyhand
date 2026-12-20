#include "controls.hpp"
#include <utility>
#include <string_view>
#include <stdexcept>

namespace hmh::input {
using enum Command;
double axis(int raw) {
    raw = std::clamp(raw,-range,range);
    return (raw - std::clamp(raw,-dead,dead)) / double(range-dead);
}

std::string label(const std::string& key) {
    for (auto prefix : {std::string_view("Key"), std::string_view("Digit"), std::string_view("Arrow")})
        if (key.starts_with(prefix)) return key.substr(prefix.size());
    return key == "Escape" ? "Esc" : key;
}

Layout::Layout() {
    for (unsigned i = 0; i < keys.size(); ++i) keys[i] = slots[i].name;
}

bool Layout::valid() const {
    for (auto& name : keys) {
        if (std::ranges::count(keys,name) != 1) return false;
        if (name.size() == 4 && name.starts_with("Key") && name.back() >= 'A' && name.back() <= 'Z') continue;
        if (name.size() == 6 && name.starts_with("Digit") && name.back() >= '0' && name.back() <= '9') continue;
        if (!std::ranges::any_of(slots,[&](Slot slot){ return slot.name == name; })) return false;
    }
    for (unsigned i = 0; i < pad.size(); ++i) {
        if (pad[i] >= std::size(buttons)) return false;
        for (unsigned j = 0; j < i; ++j) {
            if (pad[i] != pad[j]) continue;
            if (!((Command(i) == start && Command(j) == jump) ||
                (Command(i) == jump && Command(j) == start))) return false;
        }
    }
    return true;
}

bool Layout::key(unsigned index, std::string name) {
    if (index >= keys.size()) return false;
    auto previous = keys;
    auto it = std::ranges::find(keys,name);
    if (it != keys.end()) std::swap(*it,keys[index]);
    else keys[index] = std::move(name);
    if (valid()) return true;
    keys = std::move(previous);
    return false;
}

void Layout::button(Command command, unsigned value) {
    if (value >= std::size(buttons) || command == none) return;
    const auto old = pad[unsigned(command)];
    auto copy = pad;
    pad[unsigned(command)] = value;
    if (valid()) return;
    // Move a shared Start and Jump as one when swapping with a third action.
    for (auto& id : copy) {
        if (id == old) id = value;
        else if (id == value) id = old;
    }
    pad = copy;
}

const std::string& Layout::first(Command command) const {
    for (unsigned i = 0; i < keys.size(); ++i)
        if (slots[i].command == command) return keys[i];
    throw std::out_of_range("No such command");
}

void Controls::release() {
    tap = stick = 0;
    held.reset();
    pressed.reset();
    edge = {};
}

Command Controls::key(const std::string& code, bool down) {
    const auto it = std::ranges::find(layout.keys,code);
    if (it == layout.keys.end()) return none;
    const auto i = it-layout.keys.begin();
    const bool repeat = held[i];
    held[i] = down;
    return down && !repeat ? slots[i].command : none;
}

Command Controls::button(unsigned id, bool playing) const {
    const auto& pad = layout.pad;
    if (!playing && pad[unsigned(start)] == id) return start;
    for (unsigned i = 0; i < pad.size(); ++i)
        if (Command(i) != start && pad[i] == id) return Command(i);
    return none;
}

void Controls::trigger(Command c) {
    if (c == left || c == right) tap = steer();
    if (c == jump) edge = run::Action::jump;
    if (c == slide) edge = run::Action::slide;
}

double Controls::steer() const {
    const auto down = [&](Command c) {
        if (pressed[layout.pad[unsigned(c)]]) return true;
        for (unsigned i = 0; i < held.size(); ++i)
            if (slots[i].command == c && held[i]) return true;
        return false;
    };
    const bool l = down(left), r = down(right);
    return l || r ? int(r)-int(l) : stick;
}

run::Input Controls::consume() {
    return {steer(), std::exchange(edge,{}), std::exchange(tap,0.)};
}
} // namespace hmh::input
