#include "audio/live.hpp"
#include "journey.hpp"
#include <iostream>
#include <limits>
#include <map>
#include <stdexcept>

using namespace hmh;
using namespace hmh::audio;
namespace {
#define check(x) verify((x),__LINE__)
void verify(bool ok, int line) {
    if (!ok) throw std::runtime_error("Invalid running mix at line " + std::to_string(line));
}

void trace(rig::Performance& take, bool right, bool idle, bool through=false) {
    auto seed = config::seed;
    while (run::Race(seed).mirrored != right) ++seed;
    run::Race race(seed,through);
    Live mix;
    std::map<unsigned,float> cursors;
    std::map<Sound,unsigned> count;
    unsigned tiersSeen{}, footfalls{};
    bool impact{}, ducked{}, load{}, away{}, approach{};
    std::map<unsigned,std::pair<bool,bool>> bolts;
    bool movement=false;
    for (;;) {
        const auto hold = rig::follow(take, run::Pose(race,1), right);
        mix.advance(race,take,hold);
        const auto& s = race.now;
        const bool lock=through && rig::course(s.course).metres>=temple::start;
        check(mix.sample == s.tick*stride && mix.tier==s.tier()+(lock ? paceCount : 0));
        if (lock) check(mix.levels.master>0);
        tiersSeen |= 1u << (mix.tier%paceCount);
        const auto motors = haptics(s.tether.tension,s.impact,1);
        check(motors.low == float(s.tether.tension) && motors.high == float(s.impact));
        impact |= motors.high > 0;
        load |= motors.low >= config::lookPull;
        ducked |= mix.levels.music < gain(level::score);
        for (const auto& point : mix.points) {
            const auto& k = point.knot;
            const auto [where, first] = cursors.emplace(point.serial, k.cursor);
            if (first) {
                check(!k.cursor && point.arrival >= mix.sample);
                ++count[point.sound];
                if (point.sound <= Sound::heel5) ++footfalls;
            } else if (point.arrival < mix.sample) check(k.cursor > where->second);
            where->second = k.cursor;
            check(k.ratio > 0 && std::isfinite(k.ratio) && k.amplitude > 0);
            check(k.cursor < clips[unsigned(point.sound)].frames);
            if (point.sound==Sound::dart) {
                auto& seen=bolts[point.serial];
                seen.first|=k.relative.x<0;
                seen.second|=k.relative.x>0;
                movement|=k.ratio>1;
            }
            if (point.sound == Sound::cask) {
                away |= k.ratio < 1;
                approach |= k.ratio > 1;
            }
        }
        if (s.finish != run::Finish::live) break;
        race.step(idle ? run::Input{} : journey::precision(race));
    }
    std::cout << "right=" << right << " idle=" << idle << " contacts=" << footfalls
              << " cues=" << cursors.size() << " voice=";
    for (auto id : {Sound::gasp, Sound::startle, Sound::laugh, Sound::smile})
        std::cout << count[id] << ' ';
    std::cout << "land=" << count[Sound::land] << " skid=" << count[Sound::skid] << " tiers=" << tiersSeen << " doppler=" << approach << away << '\n';
    check(ducked && footfalls && !(footfalls % 2) && load && count[Sound::sleeve0]);
    if (through) {
        using enum temple::Trap;
        auto number=[](auto kind) {
            return std::ranges::count(temple::gates,kind,&temple::Gate::trap);
        };
        check(!impact && race.now.finish==run::Finish::won);
        check(count[Sound::aperture]==1 && count[Sound::boulder]==number(boulder));
        check(count[Sound::fracture]==number(floor) && count[Sound::pendulum]==number(blade));
        check(count[Sound::dart]==number(darts)*temple::flights && movement);
        for (auto [id,seen]:bolts) check(seen.first && seen.second);
    } else if (idle) {
        check(impact && race.now.finish == run::Finish::lost);
    } else {
        check(!impact && race.now.finish == run::Finish::won);
        check(count[Sound::land] == 2 && count[Sound::skid] == 1);
        check(tiersSeen + 1 == 1u << std::size(tiers) && approach && away);
        for (auto id : {Sound::gasp, Sound::startle, Sound::laugh, Sound::smile})
            check(count[id]);
    }
}
}

int main(int argc, char** argv) try {
    if (argc != 2) return 2;
    for (auto mute : {0., -1., std::numeric_limits<double>::quiet_NaN()}) {
        const auto quiet = haptics(1, 1, mute);
        check(quiet.low == 0 && quiet.high == 0);
    }
    check(haptics(1,0,.5).low == .5f && haptics(0,1,.5).high == .5f);
    engine::render::Scene scene;
    rig::Performance take(scene,argv[1]);
    for (bool right : {false,true}) {
        trace(take,right,false);
        trace(take,right,true);
        trace(take,right,false,true);
    }
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
