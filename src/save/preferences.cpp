#include "preferences.hpp"
#include "audio-plan.hpp"
#include <algorithm>
#include <array>
#include <iomanip>
#include <limits>

namespace hmh::ui {
namespace {
constexpr std::string_view version = "HoldMyHand-Paris-1";
constexpr std::array<float,3> stops{lens::minimum,lens::base,lens::maximum};
float level(float v,int direction) {
    constexpr auto& marks = audio::level::monitor;
    // A fader stops at the same positions as the performance monitor.
    if (direction < 0) {
        for (auto m : marks) if (m < v) return float(m);
    } else {
        for (auto i = std::size(marks); i; --i) if (marks[i-1] > v) return float(marks[i-1]);
    }
    return v;
}
}

bool Preferences::reduced() const {
    return !(lens.pull || lens.bob || lens.kick || lens.shake || lens.fringe || lens.shutter || vibration);
}

void Preferences::motion(bool reduce) {
    if (reduce) {
        lens.reduce();
        vibration = 0;
    } else {
        const auto fov = lens.fov;
        lens = Comfort{};
        lens.fov = fov;
        vibration = hmh::lens::vibration;
    }
}

void Preferences::adjust(Setting id,int step) {
    switch(id) {
    case Setting::fov: {
        const auto it = std::ranges::find(stops,lens.fov);
        const auto pos = int(it-stops.begin());
        lens.fov = stops[std::clamp(pos+step,0,int(stops.size())-1)];
        break;
    }
    case Setting::pull: lens.pull = level(lens.pull,step); break;
    case Setting::bob: lens.bob = level(lens.bob,step); break;
    case Setting::shake: lens.shake = level(lens.shake,step); break;
    case Setting::kick: lens.kick = level(lens.kick,step); break;
    case Setting::fringe: lens.fringe = !lens.fringe; break;
    case Setting::shutter: lens.shutter = !lens.shutter; break;
    case Setting::vibration: this->vibration = level(this->vibration,step); break;
    case Setting::music: this->music = level(this->music,step); break;
    case Setting::effects: this->effects = level(this->effects,step); break;
    case Setting::voice: this->voice = level(this->voice,step); break;
    case Setting::celebrate: journal.skip=!journal.skip; break;
    case Setting::count: break;
    }
}

float Preferences::value(Setting id) const {
    const std::array<float,unsigned(Setting::count)> values{
        lens.fov,lens.pull,lens.bob,lens.shake,lens.kick,float(lens.fringe),float(lens.shutter),
        vibration,music,effects,voice,float(!journal.skip)};
    return values.at(unsigned(id));
}

bool Preferences::read(std::istream& stream) {
    Preferences p;
    std::string magic;
    auto& c = p.lens;
    stream >> std::setw(int(version.size()+1)) >> magic;
    if (!stream || magic!=version) return false;
    stream >> p.best >> p.right >> p.audible >> c.fov >> c.pull >> c.bob >> c.shake >> c.kick >>
        c.fringe >> c.shutter >> p.vibration >> p.music >> p.effects >> p.voice;
    for (auto& key : p.layout.keys) stream >> std::setw(int(std::string_view("ArrowRight").size()+1)) >> key;
    for (auto& id : p.layout.pad) stream >> id;
    if (!stream || !p.layout.valid() || std::ranges::find(stops,c.fov)==stops.end()) return false;
    for (unsigned i=unsigned(Setting::pull); i<unsigned(Setting::count); ++i) {
        const auto v = p.value(Setting(i));
        if (!(v>=0 && v<=1)) return false;
    }
    // The original preferences end with the controller bindings. Append
    // a versioned map so older saves keep their grip and audio settings.
    stream >> std::ws;
    if (!stream.eof()) {
        std::string marker;
        unsigned places{};
        auto& j=p.journal;
        if (!(stream>>std::setw(sizeof("Journey-1"))>>marker>>places>>j.reached>>j.failed>>j.skip) ||
            marker!="Journey-1" || !places || places>j.records.size() ||
            j.reached>places || j.failed>places || !j.valid()) return false;
        for (unsigned i=0;i<places;++i) if (!(stream>>j.records[i])) return false;
    }
    *this = p;
    return true;
}

void Preferences::save(std::ostream& output) const {
    output << version << '\n' << best << ' ' << right << ' ' << audible << '\n'
           << std::setprecision(std::numeric_limits<float>::max_digits10)
           << lens.fov << ' ' << lens.pull << ' ' << lens.bob << ' ' << lens.shake << ' ' << lens.kick
           << ' ' << lens.fringe << ' ' << lens.shutter << ' ' << vibration << ' ' << music << ' '
           << effects << ' ' << voice << '\n';
    for (const auto& key : layout.keys) output << key << ' ';
    output << '\n';
    for (auto id : layout.pad) output << id << ' ';
    output << "\nJourney-1 " << journal.records.size() << ' ' << journal.reached
           << ' ' << journal.failed << ' ' << journal.skip;
    for (auto score : journal.records) output << ' ' << score;
    output << '\n';
}
} // namespace hmh::ui
