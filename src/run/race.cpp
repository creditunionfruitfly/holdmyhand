#include "race.hpp"
#include <cmath>

namespace hmh::run {
using namespace config;
using namespace quay;
using namespace rules;

Race::Race(std::uint32_t value, Route last)
    : mirrored(((Sfc32(value).next() ^ Sfc32(seed).next()) & 1) != 0),
      journey(last>=Route::temple), desert(last>=Route::sahara),
      city(last>=Route::tokyo), coast(last>=Route::miami),
      inland(last>=Route::australia), river(last>=Route::neva), ice(last>=Route::polar),
      destination(last) {
    if (!journey) return;
    // Derive each chunk independently. Skipping a draw or reordering a
    // load can never consume the next chamber's random value.
    for (unsigned i=0;i<count()-boundary;++i) {
        const auto j=i+boundary;
        const auto chunk = j<dunes ? temple::gates[i].chunk :
                           j<streets ? sahara::gates[j-dunes].chunk :
                           j<shore ? tokyo::gates[j-streets].chunk :
                           j<creek ? miami::gates[j-shore].chunk :
                           j<pier ? australia::gates[j-creek].chunk :
                           j<shelf ? neva::gates[j-pier].chunk :
                           j<sky ? polar::gates[j-shelf].chunk : flight::gates[j-sky].chunk;
        flipped[i] = ((Sfc32(value^chunk).next() ^ Sfc32(seed^chunk).next()) & 1) != 0;
    }
}

double Race::lateral(unsigned i) const {
    if (i<boundary) return crossings[i].x * (mirrored ? -1 : 1);
    const auto lane = i<dunes ? temple::gates.at(i-boundary).x :
                      i<streets ? sahara::gates.at(i-dunes).x :
                      i<shore ? tokyo::gates.at(i-streets).x :
                      i<creek ? miami::gates.at(i-shore).x :
                      i<pier ? australia::gates.at(i-creek).x :
                      i<shelf ? neva::gates.at(i-pier).x :
                      i<sky ? polar::gates.at(i-shelf).x : flight::gates.at(i-sky).x;
    return lane * (flipped.at(i-boundary) ? -1 : 1);
}

double Race::warning(unsigned i) const {
    if (i>=sky) return flight::gates.at(i-sky).signal.frames;
    if (i>=shelf) return polar::gates.at(i-shelf).signal.frames;
    if (i>=pier) return neva::gates.at(i-pier).signal.frames;
    if (i>=creek) return australia::gates.at(i-creek).signal.frames;
    if (i>=shore) return miami::gates.at(i-shore).signal.frames;
    if (i>=streets) return tokyo::gates.at(i-streets).signal.frames;
    if (i>=dunes) return sahara::gates.at(i-dunes).signal.frames;
    return i<boundary ? signals[i].frames : temple::gates.at(i-boundary).signal.frames;
}

Cue Race::cue(unsigned i) const {
    const auto value = i<boundary ? signals[i].cue : i<dunes ?
                       temple::gates.at(i-boundary).signal.cue : i<streets ?
                       sahara::gates.at(i-dunes).signal.cue : i<shore ?
                       tokyo::gates.at(i-streets).signal.cue : i<creek ?
                       miami::gates.at(i-shore).signal.cue : i<pier ?
                       australia::gates.at(i-creek).signal.cue : i<shelf ?
                       neva::gates.at(i-pier).signal.cue : i<sky ?
                       polar::gates.at(i-shelf).signal.cue : flight::gates.at(i-sky).signal.cue;
    if (!(i<boundary ? mirrored : flipped.at(i-boundary))) return value;
    return value == Cue::left ? Cue::right : value == Cue::right ? Cue::left : value;
}

void Race::act(double delta) {
    auto& motion = now.move;
    if (remaining && motion.kind == Action::stride) {
        const bool jumping = queued == Action::jump;
        const auto& clip = jumping ? leap : duck;
        const double windup = clip.peak - clip.first;
        double left = windup;
        // Begin the plant on the first tick that accepts the press.
        // Stretch only the anticipation when the cue arrives early. The
        // flight and recovery retain their fitted cadence.
        for (unsigned i = now.next; i < count(); ++i) {
            if (eta(i) > windup + assist) break;
            if (eta(i) >= 0 && cue(i) == (jumping ? Cue::jump : Cue::slide))
                left = eta(i);
        }
        const double plant = clip.clear - clip.first;
        const double lead = left > windup ? plant / (plant + left - windup) :
                            windup / std::max(plant,left);
        motion = {queued,double(clip.first),lead};
        remaining = 0;
    }
    if (remaining) --remaining;
    if (motion.kind == Action::stride) return;
    const auto& clip = motion.clip();
    // Keep late presses within the measured clearance window. A step
    // straddling the boundary returns to normal speed partway through.
    const auto end = motion.rate < 1 ? clip.clear : clip.peak;
    const double adjusted = std::min(delta,std::max(0.,(end-motion.frame)/motion.rate));
    motion.frame += delta + adjusted * (motion.rate - 1);
    if (motion.frame >= clip.last) motion = {};
}

void Race::resolve(Result result) {
    auto& s = now;
    auto& mark = current();
    const auto i = s.next++, tier = s.tier();
    mark.result = result;
    mark.frame = s.course;
    unsigned bonus = 0;
    bool complete = false;
    if (result == Result::hit) {
        pending = Reaction::panic;
        --s.hearts;
        s.chaos = s.chain = s.streak = 0;
        s.impact = 1;
    } else {
        const bool precision = result == Result::nearMiss;
        s.narrow += precision;
        const auto earned = precision ? nearUnits : 1u;
        complete = ++s.chain >= s.chainSize();
        s.best = std::max(s.best, ++s.streak);
        bonus = s.multiplier() * points * (earned + unsigned(complete));
        s.score += bonus;
        if (complete) {
            ++s.chains;
            s.chain = 0;
        }
        if (precision) pending = Reaction::exhilaration;
        else if (complete && pending == Reaction::forward) pending = Reaction::amusement;
        // The little splash earns a look of its own, even after a chain.
        if (i>=pier && i<shelf && neva::gates.at(i-pier).hazard==neva::Hazard::ball) {
            pending=Reaction::amusement;
            previous=Reaction::forward;
        }
        if (s.streak > 1 || precision)
            s.chaos = std::min(unsigned(s.marks.size()), s.chaos + earned);
    }
    events.emit(Passed{i, result, bonus, complete});
    if (s.tier() != tier) events.emit(Level{s.tier()});
}

void Race::mechanism(unsigned i) {
    const bool urban=i>=streets;
    const bool outside = i>=dunes && !urban;
    const bool rolls = i>=pier ? false : i>=creek ? australia::gates[i-creek].hazard==australia::Hazard::stone :
                       urban ? false : outside ? sahara::gates[i-dunes].hazard==sahara::Hazard::tumble :
                                 temple::gates[i-boundary].trap==temple::Trap::boulder;
    const bool jumps = cue(i)==Cue::jump;
    const auto span = i>=sky ? flight::gates[i-sky].halfWidth :
                      i>=shelf ? polar::gates[i-shelf].halfWidth :
                      i>=pier ? neva::gates[i-pier].halfWidth :
                      i>=creek ? australia::gates[i-creek].halfWidth :
                      i>=shore ? miami::gates[i-shore].halfWidth : urban ? tokyo::gates[i-streets].halfWidth :
                      outside ? sahara::stoneRadius : temple::stoneRadius;
    const auto& move = now.move;
    const auto clears = [&](Action action) {
        return move.kind==action && move.frame>=move.clip().clear && move.frame<=move.clip().lastClear;
    };
    // The stone advances into the run. The hanging blade, dart sockets
    // and hinges on the falling blocks stay fixed in their cross sections.
    const auto band = outside ? sahara::wetDepth : temple::breakDepth;
    // Use the swept depth of the landed prop or the rolling diameter.
    const auto depth = i>=sky ? flight::gates[i-sky].halfDepth :
                       i>=shelf ? polar::gates[i-shelf].halfDepth :
                       i>=pier ? neva::gates[i-pier].halfDepth :
                       i>=creek ? australia::gates[i-creek].halfDepth :
                       i>=shore ? miami::gates[i-shore].halfDepth : urban ? tokyo::gates[i-streets].halfDepth :
                       rolls ? span : jumps ? band/2 : beamWidth/2;
    const auto dz = eta(i)*takeSpeed/hz*(rolls ? 1+rollFraction : 1);
    if (dz>front+depth) return;
    auto& m = current();
    if (rolls || (urban && lateral(i)!=0)) {
        const auto& t = now.tether;
        const auto gap = [&](double x) { return std::abs(x-lateral(i))-span-radius; };
        m.gap = std::min({m.gap,gap(t.his.x),gap(t.her.x)});
    } else if (jumps) {
        // The pair jumps together on the lead plant. Test the soles
        // across the break while it is under that stride.
        if (dz>=-depth && !clears(Action::jump)) m.gap = -depth;
    } else if (!clears(Action::slide)) m.gap = -depth;
    if (m.gap<0) {
        if (outside && jumps) now.stuck=sahara::hold+sahara::release;
        resolve(Result::hit);
    } else if (dz < -config::link-depth)
        resolve(m.gap<closeGap ? Result::nearMiss : Result::clear);
}

void Race::check() {
    auto& s = now;
    if (s.next == count()) return;
    const auto i = s.next;
    if (i >= boundary) return mechanism(i);
    const auto prop = crossings[i].prop;
    const bool beam = prop == Prop::girder, small = prop == Prop::keg;
    const bool rolls = prop == Prop::barrel || small;
    const double depth = beam ? beamWidth/2 : small ? kegRadius : rolls ? barrelRadius : caseDepth/2;
    const double dz = eta(i) * takeSpeed / hz * (rolls ? 1 + rollFraction : 1);
    if (dz > front + depth) return;
    const double span = beam ? config::link : small ? kegLength/2 : rolls ? barrelLength/2 : caseWidth/2;
    // Sweep the whole pair. Once the lead has cleared, keep the following
    // shoulder in the test until the trailing plane passes the prop.
    const auto& t = s.tether;
    const auto gap = [&](double x) { return std::abs(x - lateral(i)) - span - radius; };
    double margin = std::min(gap(t.her.x), gap(t.his.x));
    const auto& m = s.move;
    const auto clears = [&](Action kind) {
        return m.kind == kind && m.frame >= m.clip().clear && m.frame <= m.clip().lastClear;
    };
    const bool above = small && clears(Action::jump);
    const bool below = beam && (crossings[i].pass ? !clears(Action::jump) : clears(Action::slide));
    // The shoe and beam checks use the measured interval at the leading
    // body. The trailing hands pass above a keg even in the lowest stance.
    if (above || below || (small && dz < -depth)) margin = config::link;
    auto& mark = s.marks[i];
    mark.gap = std::min(mark.gap, margin);
    if (mark.gap < 0) resolve(Result::hit);
    else if (dz < -config::link - depth)
        resolve(mark.gap < closeGap ? Result::nearMiss : Result::clear);
}

void Race::react() {
    auto& s = now;
    auto& turn = s.glance;
    if (turn.kind != Reaction::forward) {
        const auto& range = turns[unsigned(turn.kind)];
        if (s.course < turn.start + range.last - range.first + 2 * blend) return;
        turn.kind = Reaction::forward;
    }
    if (s.move.kind != Action::stride || s.impact > 0) return;
    const bool close = s.next < count() && eta(s.next) <= warning(s.next);
    const auto task = close ? cue(s.next) : Cue::pass;
    if (task == Cue::jump || task == Cue::slide) return;
    const bool dodge = task == Cue::left || task == Cue::right;
    const auto& t = s.tether;
    const bool hard = t.load.limited && t.her.x * t.hisSpeed < 0;
    // Keep the eyes ahead during the wind-up. A hard reversal takes
    // priority over celebrating a chain. Never restart a held turn.
    // Preserve the last reaction on shorter routes until their original finish.
    const bool coda = (s.next==shore && s.course<=tokyo::finishFrame) ||
                      (s.next==creek && s.course<=miami::finishFrame) ||
                      (s.next==pier && s.course<=australia::finishFrame) ||
                      (s.next==shelf && s.course<=neva::finishFrame) ||
                      (s.next==sky && s.course<=polar::finishFrame) ||
                      (s.next==station && s.course<=flight::skyFrame) ||
                      (s.next==returnDive && s.course<=flight::dockFrame);
    if (dodge && lastLook != s.next+1 && t.tension >= lookPull) {
        turn = {hard ? Reaction::panic : Reaction::shock, s.course};
    } else if (pending == Reaction::amusement && previous == pending && s.next < count() && !coda) {
        pending = Reaction::forward;
        return;
    } else if (pending != Reaction::forward && (!dodge || pending == Reaction::panic)) {
        turn = {pending, s.course};
    } else return;
    previous = turn.kind;
    lastLook = s.next + 1;
    pending = Reaction::forward;
}

void Race::step(Input input) {
    if (now.finish != Finish::live) return;
    before = now;
    // Once the last load has cleared, steer toward the Paris opening.
    // A held direction must not leave an offset at the lap boundary.
    if (finale() && end()==Route::returnDive && now.next==count() && now.course>=at(count()-1)) {
        input={-now.tether.his.x*config::cadence/config::strafeSpeed};
        release();
    }
    if (input.steer == 0) input.steer = input.tap != 0 ? input.tap : latched;
    latched = 0;
    if (input.press != Action::stride) {
        queued = input.press;
        remaining = buffer;
    }
    auto& s = now;
    const double delta = s.speed();
    if (s.stuck) --s.stuck;
    act(delta);
    ++s.tick;
    s.course = std::min(s.course + delta, finish());
    while (warned < count() && eta(warned) <= warning(warned))
        events.emit(Approach{warned++});
    double tilt = 0;
    if (s.move.kind != Action::stride) {
        const auto& m = s.move;
        const auto& c = m.clip();
        const auto f = std::min((m.frame-c.first) / (c.clear-c.first), (c.last-m.frame) / (c.last-c.lastClear));
        tilt = std::min(1., f) * (m.kind == Action::slide ? -1 : 1);
    }
    s.impact = std::max(0., s.impact - 1 / beat);
    s.tether.step(std::isfinite(input.steer) ? input.steer : 0., tilt, s.impact);
    events.emit(Pull{s.tether.tension});
    check();
    react();
    if (!s.hearts) s.finish = Finish::lost;
    else if (s.course == finish()) s.finish = Finish::won;
    events.emit(Advanced{});
    if (s.finish != Finish::live) events.emit(End{s.finish});
}

bool Race::nextLap() {
    if (!finale() || practice || now.finish!=Finish::won) return false;
    // Preserve the chain and every earned unit. Only the course, pose and
    // per-obstacle history rewind. Keep subscribers, seed and score category.
    State start{};
    start.hearts=now.hearts;
    start.chaos=now.chaos;
    start.streak=now.streak;
    start.best=now.best;
    start.chain=now.chain;
    start.chains=now.chains;
    start.score=now.score;
    start.narrow=now.narrow;
    before=now=start;
    ++laps;
    warned=lastLook=remaining=0;
    fraction=latched=0;
    queued=Action::stride;
    pending=previous=Reaction::forward;
    return true;
}

double Race::advance(double seconds, Input input) {
    // A press and release may both arrive before the next fixed tick.
    // Hold the edge until the first step only. Continuous input still
    // wins on a reversal and remains live over every catch-up tick.
    if (input.tap != 0 && std::isfinite(input.tap)) latched = input.tap;
    if (input.press != Action::stride) {
        queued = input.press;
        remaining = buffer;
    }
    fraction += std::isfinite(seconds) ? std::clamp(seconds, 0., maxFrame) * hz : 0;
    while (fraction >= 1) {
        step({input.steer});
        fraction -= 1;
    }
    return alpha();
}
} // namespace hmh::run
