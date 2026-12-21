#include "menu.hpp"

namespace hmh::ui {
void Menu::show(Screen next) {
    screen = next;
    panel = Panel::home;
    row = column = 0;
    clean = binding = false;
}

bool Menu::available(Row id) const {
    if (id == Row::map) return last>1 && screen!=Screen::paused;
    if (id == Row::practice) return !practice && screen!=Screen::paused && prefs.journal.canPractice(last,review);
    if (id == Row::home) return last>1 && (screen!=Screen::ready || entry!=1 || practice) && !(screen==Screen::won && practice);
    if (id == Row::skip) return victory();
    if (id == Row::retry) return screen == Screen::paused;
    if (id == Row::grip) return screen != Screen::paused && !victory();
    return id < Row::count;
}

unsigned Menu::bindingSlots() const {
    return 1 + unsigned(std::ranges::count(input::slots,input::Command(row),&input::Slot::command));
}

unsigned Menu::slot() const {
    const auto it = std::ranges::find(input::slots,input::Command(row),&input::Slot::command);
    return unsigned(it-std::begin(input::slots))+column;
}

bool Menu::pad() const { return column+1 == bindingSlots(); }

Intent Menu::navigate(Nav key) {
    using enum Nav;
    if (active()) return {};
    if (binding) {
        if (key==back) binding = false;
        return {};
    }
    if (key==back) {
        if (panel==Panel::home) return screen==Screen::paused ? Intent::play : Intent::none;
        row = panel==Panel::settings ? unsigned(Row::settings) : panel==Panel::map ? unsigned(Row::map) : unsigned(Row::keys);
        column=0;
        panel=Panel::home;
        return {};
    }
    if (key==up || key==down) {
        const unsigned size = panel==Panel::settings ? unsigned(Setting::count) :
                              panel==Panel::bindings ? input::actions : panel==Panel::map ? stops() : unsigned(Row::count);
        const bool last = panel==Panel::bindings && pad();
        do { row=(row+(key==up ? size-1 : 1))%size; }
        while (panel==Panel::home && !available(Row(row)));
        if (panel==Panel::bindings) column = last ? bindingSlots()-1 : std::min(column,bindingSlots()-2);
        return {};
    }
    if (panel==Panel::map) {
        if (key!=accept || !prefs.journal.open(row+1,stops(),review)) return {};
        entry=row+1;
        practice=false;
        return Intent::restart;
    }
    if (panel==Panel::settings) {
        prefs.adjust(Setting(row),key==left ? -1 : 1);
        return {};
    }
    if (panel==Panel::bindings) {
        if (key==accept) binding = true;
        else column = (column + (key==left ? bindingSlots()-1 : 1)) % bindingSlots();
        return {};
    }
    if (key!=accept && Row(row)!=Row::grip && Row(row)!=Row::sound && Row(row)!=Row::reduce &&
        Row(row)!=Row::skip) return {};
    switch (Row(row)) {
    case Row::run:
        if (victory()) return Intent::lap;
        if (screen==Screen::won && practice) return Intent::home;
        return Intent::play;
    case Row::map: panel=Panel::map; row=std::min(entry,stops())-1; break;
    case Row::practice:
        if (available(Row::practice)) {
            entry=prefs.journal.failed;
            practice=true;
            return Intent::restart;
        }
        break;
    case Row::home: return Intent::home;
    case Row::skip: prefs.journal.skip=!prefs.journal.skip; break;
    case Row::retry: return Intent::restart;
    case Row::grip: return Intent::swap;
    case Row::reduce: prefs.motion(!prefs.reduced()); break;
    case Row::sound: prefs.audible = !prefs.audible; break;
    case Row::settings: panel = Panel::settings; row = 0; break;
    case Row::keys: panel = Panel::bindings; row = 0; break;
    case Row::quit: return Intent::exit;
    default: break;
    }
    return {};
}
} // namespace hmh::ui
