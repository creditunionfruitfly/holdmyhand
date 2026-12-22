#pragma once
#include "core/simulation.hpp"
#include "rig/tether.hpp"
#include "paris-config.hpp"
#include "play.hpp"
#include "temple-config.hpp"
#include "sahara-config.hpp"
#include "tokyo-config.hpp"
#include "miami-config.hpp"
#include "australia-config.hpp"
#include "neva-config.hpp"
#include "polar-config.hpp"
#include "flight-config.hpp"
#include <algorithm>

namespace hmh::run {
using rules::Cue;
enum class Action { stride, jump, slide };
enum class Result { ahead, clear, nearMiss, hit };
enum class Reaction { shock, panic, exhilaration, amusement, forward };
struct Turn {
    Reaction kind{Reaction::forward};
    double start{};
};
enum class Route { paris, temple, sahara, tokyo, miami, australia, neva, polar, sky, station, returnDive };
enum class Finish { live, lost, won };

struct Input {
    double steer{};
    Action press{}; // edge, never a held key
    double tap{};   // a digital direction pressed since the last sample
};
struct Motion {
    Action kind{};
    double frame{}, rate{1};
    const rules::Move& clip() const { return kind == Action::jump ? rules::leap : rules::duck; }
};
struct Mark {
    Result result{};
    double frame{};
    double gap{config::link};
};
struct State {
    double course{};
    unsigned tick{}, next{}, hearts{rules::hearts}, chaos{rules::initial};
    unsigned streak{}, best{}, chain{}, chains{}, score{}, narrow{};
    Finish finish{};
    std::array<Mark, quay::crossings.size()> marks{};
    std::array<Mark, temple::gates.size()> templeMarks{};
    std::array<Mark, sahara::gates.size()> desertMarks{};
    std::array<Mark, tokyo::gates.size()> streetMarks{};
    std::array<Mark, miami::gates.size()> beachMarks{};
    std::array<Mark, australia::gates.size()> creekMarks{};
    std::array<Mark, neva::gates.size()> pierMarks{};
    std::array<Mark, polar::gates.size()> shelfMarks{};
    std::array<Mark, flight::gates.size()> airMarks{};
    unsigned stuck{};
    const Mark& mark(unsigned i) const {
        if (i < marks.size()) return marks[i];
        i -= unsigned(marks.size());
        if (i < templeMarks.size()) return templeMarks[i];
        i -= unsigned(templeMarks.size());
        if (i < desertMarks.size()) return desertMarks[i];
        i -= unsigned(desertMarks.size());
        if (i < streetMarks.size()) return streetMarks[i];
        i -= unsigned(streetMarks.size());
        if (i < beachMarks.size()) return beachMarks[i];
        i -= unsigned(beachMarks.size());
        if (i < creekMarks.size()) return creekMarks[i];
        i -= unsigned(creekMarks.size());
        if (i < pierMarks.size()) return pierMarks[i];
        i -= unsigned(pierMarks.size());
        if (i < shelfMarks.size()) return shelfMarks[i];
        return airMarks.at(i - shelfMarks.size());
    }
    Motion move;
    Turn glance;
    rig::Tether tether;
    double impact{};
    double meter() const { return double(chaos) / marks.size(); }
    unsigned tier() const { return unsigned(std::min<double>(rules::tiers - 1, meter() * rules::tiers)); }
    unsigned multiplier() const { return 1 + tier(); }
    unsigned chainSize() const { return rules::combo + tier(); }
    double speed() const {
        const auto travel = 1 + meter() * rules::speedup;
        if (!stuck) return travel;
        if (stuck > sahara::release) return 0.;
        const auto t = double(sahara::release + 1 - stuck) / sahara::release;
        return travel * (t*t*(3-2*t));
    }
};

struct Approach { unsigned index; };
struct Passed { unsigned index; Result result; unsigned bonus; bool chain; };
struct Pull { double tension; };
struct Level { unsigned tier; };
struct End { Finish outcome; };
struct Advanced {};

class Race {
    unsigned warned{}, remaining{};
    double fraction{};
    Action queued{};
    double latched{};
    std::array<bool,temple::gates.size()+sahara::gates.size()+tokyo::gates.size()+miami::gates.size()+
                    australia::gates.size()+neva::gates.size()+polar::gates.size()+flight::gates.size()> flipped{};
    Mark& current() {
        if (now.next>=sky) return now.airMarks.at(now.next-sky);
        if (now.next>=shelf) return now.shelfMarks.at(now.next-shelf);
        if (now.next>=pier) return now.pierMarks.at(now.next-pier);
        if (now.next>=creek) return now.creekMarks.at(now.next-creek);
        if (now.next>=shore) return now.beachMarks.at(now.next-shore);
        if (now.next>=streets) return now.streetMarks.at(now.next-streets);
        if (now.next>=dunes) return now.desertMarks.at(now.next-dunes);
        return now.next<now.marks.size() ? now.marks[now.next] :
                                         now.templeMarks.at(now.next-now.marks.size());
    }
    void mechanism(unsigned i);
    void act(double delta);
    void check();
    void react();
    Reaction pending{Reaction::forward}, previous{Reaction::forward};
    unsigned lastLook{};
    void resolve(Result result);
public:
    EventBus<Approach, Passed, Pull, Level, End, Advanced> events;
    State before, now;
    const bool mirrored, journey, desert, city, coast, inland, river, ice;
    const Route destination;
    Route origin{Route::paris};
    bool practice{};
    unsigned laps{};
    explicit Race(std::uint32_t seed = config::seed, bool through = false, bool toSahara = false, bool toTokyo = false)
        : Race(seed,toTokyo ? Route::tokyo : toSahara ? Route::sahara : through ? Route::temple : Route::paris) {}
    Race(std::uint32_t seed, Route destination);
    static constexpr unsigned boundary = unsigned(quay::crossings.size());
    static constexpr unsigned dunes = boundary + unsigned(temple::gates.size());
    static constexpr unsigned streets = dunes + unsigned(sahara::gates.size());
    static constexpr unsigned shore = streets + unsigned(tokyo::gates.size());
    static constexpr unsigned creek = shore + unsigned(miami::gates.size());
    static constexpr unsigned pier = creek + unsigned(australia::gates.size());
    static constexpr unsigned shelf = pier + unsigned(neva::gates.size());
    static constexpr unsigned sky = shelf + unsigned(polar::gates.size());
    static constexpr unsigned station = sky+flight::first, returnDive = station+flight::second;
    static constexpr std::array boundaries{0u,boundary,dunes,streets,shore,creek,pier,shelf,sky,station,
                                           returnDive,returnDive+flight::encore};
    static_assert(boundaries.back()==sky+flight::gates.size());
    static constexpr std::array<double,boundaries.size()-1> finishes{
        config::lastFrame,temple::finishFrame,sahara::finishFrame,tokyo::finishFrame,miami::finishFrame,
        australia::finishFrame,neva::finishFrame,polar::finishFrame,
        flight::skyFrame,flight::dockFrame,flight::finishFrame};
    static constexpr unsigned stages = unsigned(finishes.size());
    // Re-entry is a separate retry but never a numbered arrival on the map.
    static constexpr unsigned places = unsigned(Route::station)+1;
    bool finale() const { return destination==Route::returnDive; }
    bool nextLap();
    Route end() const { return practice ? origin : destination; }
    unsigned count() const { return boundaries.at(unsigned(end())+1); }
    unsigned firstGate() const { return laps ? 0u : boundaries.at(unsigned(origin)); }
    double finish() const { return finishes.at(unsigned(end())); }
    double at(unsigned i) const {
        if (i>=sky) return flight::gates.at(i-sky).frame;
        if (i>=shelf) return polar::gates.at(i-shelf).frame;
        if (i>=pier) return neva::gates.at(i-pier).frame;
        if (i>=creek) return australia::gates.at(i-creek).frame;
        if (i>=shore) return miami::gates.at(i-shore).frame;
        if (i>=streets) return tokyo::gates.at(i-streets).frame;
        if (i>=dunes) return sahara::gates.at(i-dunes).frame;
        return i<boundary ? quay::crossings[i].frame : temple::gates.at(i-boundary).frame;
    }
    double warning(unsigned i) const;
    void release() { remaining = 0; latched = 0; }
    void step(Input input);
    double advance(double seconds, Input input);
    double alpha() const { return now.finish == Finish::live ? fraction : 1.; }
    double eta(unsigned i) const {
        return at(i) - now.course;
    }
    double lateral(unsigned i) const;
    Cue cue(unsigned i) const;
};
} // namespace hmh::run
