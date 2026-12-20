#include "input/controls.hpp"
#include <stdexcept>
using namespace hmh;

static void check(bool ok) {
    if (!ok) throw std::runtime_error("Control mapping failed");
}
int main() {
    using namespace hmh::input;
    using enum Command;
    check(axis(-range-1) == -1 && axis(range)==1);
    check(!axis(0) && !axis(-dead) && !axis(dead));
    check(axis(dead+1) > 0 && axis(-dead-1) == -axis(dead+1));
    Controls c;
    const Layout initial;
    check(initial.valid());
    check(c.button(0,true) == jump && c.button(0,false) == start);
    for (unsigned i = 0; i < actions; ++i)
        for (unsigned j = 0; j < std::size(buttons); ++j) {
            auto layout = initial;
            layout.button(Command(i),j);
            check(layout.pad[i] == j && layout.valid());
        }
    check(c.layout.key(0,initial.first(right)) && c.layout.first(right)==initial.first(left));
    check(c.layout.key(0,"KeyQ") && c.layout.valid());
    check(!c.layout.key(0,"") && !c.layout.key(0,"Key_"));
    c.trigger(c.key("KeyQ",true));
    check(c.key("KeyQ",true)==none);
    c.key("KeyQ",false);
    c.trigger(c.button(0,true));
    run::Race race;
    race.advance(0,c.consume());
    race.advance(1./config::hz,c.consume());
    check(race.now.move.kind==run::Action::jump && race.now.tether.his.x < 0);
    c.stick = 1;
    c.pressed.set(c.layout.pad[unsigned(left)]);
    check(c.steer()==-1);
    c.pressed.set(c.layout.pad[unsigned(right)]);
    check(!c.steer());
    c.trigger(slide);
    c.release();
    auto idle = c.consume();
    check(!idle.steer && !idle.tap && idle.press==run::Action::stride);
    check(label("Escape")=="Esc" && label("ArrowUp")=="Up" && label("Digit0")=="0");
    c.layout.pad[unsigned(left)]=c.layout.pad[unsigned(start)];
    check(!c.layout.valid());
}
