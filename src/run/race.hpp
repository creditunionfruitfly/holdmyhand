#pragma once
#include "core/simulation.hpp"
#include "rig/tether.hpp"
#include "paris-config.hpp"
#include "play.hpp"
#include "temple-config.hpp"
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
    const Mark& mark(unsigned i) const {
        return i<marks.size() ? marks[i] : templeMarks.at(i-marks.size());
    }
    Motion move;
    Turn glance;
    rig::Tether tether;
    double impact{};
    double meter() const { return double(chaos) / marks.size(); }
    unsigned tier() const { return unsigned(std::min<double>(rules::tiers - 1, meter() * rules::tiers)); }
    unsigned multiplier() const { return 1 + tier(); }
    unsigned chainSize() const { return rules::combo + tier(); }
    double speed() const { return 1 + meter() * rules::speedup; }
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
    std::array<bool,temple::gates.size()> flipped{};
    Mark& current() {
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
    const bool mirrored, journey;
    explicit Race(std::uint32_t seed = config::seed, bool through = false);
    static constexpr unsigned boundary = unsigned(quay::crossings.size());
    unsigned count() const { return boundary + (journey ? unsigned(temple::gates.size()) : 0); }
    double finish() const { return journey ? temple::finishFrame : config::lastFrame; }
    double warning(unsigned i) const;
    void release() { remaining = 0; latched = 0; }
    void step(Input input);
    double advance(double seconds, Input input);
    double alpha() const { return now.finish == Finish::live ? fraction : 1.; }
    double eta(unsigned i) const {
        return (i<boundary ? quay::crossings[i].frame : temple::gates.at(i-boundary).frame) - now.course;
    }
    double lateral(unsigned i) const;
    Cue cue(unsigned i) const;
};
} // namespace hmh::run
