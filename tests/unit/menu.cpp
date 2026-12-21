#include "ui/menu.hpp"
#include "../sim/starts.hpp"
#include "audio-plan.hpp"
#include <sstream>
#include <stdexcept>

using namespace hmh::ui;
void check(bool ok) {
    if (!ok) throw std::runtime_error("Unexpected menu state");
}
int main() {
    hmh::starts::verify();
    using enum Nav;
    Menu m;
    auto& p = m.prefs;
    check(m.navigate(accept)==Intent::play);
    m.navigate(down);
    check(m.navigate(accept)==Intent::swap);
    m.navigate(down);
    m.navigate(accept);
    check(p.reduced());
    m.navigate(down);
    m.navigate(accept);
    check(!p.audible);
    m.navigate(down);
    m.navigate(accept);
    check(m.panel==Panel::settings);
    m.navigate(left);
    check(p.lens.fov==hmh::lens::minimum);
    p.motion(false);
    for (unsigned i=1; i<unsigned(Setting::count); ++i) {
        m.navigate(down);
        if (i==unsigned(Setting::fringe) || i==unsigned(Setting::shutter)) m.navigate(right);
        for (unsigned n=0; n<std::size(hmh::audio::level::monitor) && p.value(Setting(i)); ++n) m.navigate(left);
        check(!p.value(Setting(i)));
    }
    check(p.reduced());
    m.navigate(back);
    m.navigate(down);
    m.navigate(accept);
    check(m.panel==Panel::bindings);
    m.navigate(left);
    check(m.pad());
    m.navigate(down);
    check(m.pad());
    m.navigate(accept);
    check(m.binding);
    m.navigate(back);
    check(!m.binding);
    m.navigate(right);
    check(!m.pad() && p.layout.key(m.slot(),"KeyT"));
    m.navigate(back);
    m.show(Screen::paused);
    check(m.navigate(back)==Intent::play);
    m.navigate(down);
    check(m.navigate(accept)==Intent::restart);
    m.navigate(down);
    check(m.row==unsigned(Row::reduce));
    p.right = true;
    p.best = 2100;
    std::stringstream stream;
    p.save(stream);
    Preferences again;
    check(again.read(stream) && again.right && again.reduced() && again.best==p.best);
    check(again.layout==p.layout && !again.audible && again.effects==p.effects);
    std::stringstream invalid(stream.str().substr(0,stream.str().size()/2));
    check(!again.read(invalid) && again.layout==p.layout && again.right);
    m.show(Screen::running);
    check(m.navigate(accept)==Intent::none);
}
