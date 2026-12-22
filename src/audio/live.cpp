#include "live.hpp"
#include "creek.hpp"
#include "pier.hpp"
#include "ice.hpp"
#include "descent.hpp"
#include "world/paris.hpp"
#include "world/bell.hpp"
#include "world/streaming.hpp"
#include <algorithm>
#include <cmath>

namespace hmh::audio {
using namespace config;

// Source positions are functions of the same rigid transforms as the
// moving set. Schedule on the course clock and play on the output clock.
namespace {
constexpr double shore=(miami::start+miami::end)/2;
void beachGates(std::vector<Cue>& schedule) {
    constexpr auto tempo=1+run::rules::speedup;
    const auto post=[&](Sound id,unsigned gate,double position,double lead,double db,double nearField,unsigned boat=0) {
        const double seconds=miami::finishFrame/hz+(position-miami::last)/takeSpeed-tempo*lead;
        if (!(seconds>=0 && seconds*rate<coastLength)) throw std::logic_error("Cue off the boardwalk");
        schedule.push_back({id,Anchor::obstacle,unsigned(std::lround(seconds*rate)),gain(db),
                            float(nearField),run::Race::shore+gate,boat});
    };
    constexpr auto lane=config::link*spot::propLinks;
    constexpr auto bar=config::link*spot::beamLinks;
    constexpr auto end=unsigned(miami::gates.size());
    post(Sound::seaair,end,shore,spot::seabreeze,level::seaair,temple::bay);
    unsigned boat=0;
    for(unsigned i=0;i<end;++i) {
        const auto& g=miami::gates[i];
        const double at=g.metres, settle=at-(1-miami::brace)*g.signal.frames*takeSpeed/hz;
        using enum miami::Hazard;
        switch(g.hazard) {
        case parasol: post(Sound::shade,i,settle,spot::parasol,level::shade,lane); break;
        case cooler: post(Sound::icebox,i,settle,spot::cooler,level::icebox,lane); break;
        case boards: post(Sound::timber,i,at,spot::splinter,level::timber,lane); break;
        case banner: post(Sound::banner,i,at,spot::pennant,level::banner,bar); break;
        case breaker:
            post(boat ? Sound::turbine : Sound::outboard,i,at-miami::runup,spot::motor,
                 boat ? level::turbine : level::outboard,miami::abscissa,boat);
            post(boat ? Sound::breaker : Sound::surf,i,at,spot::spray,
                 boat ? level::breaker : level::surf,lane);
            ++boat;
            break;
        }
    }
}

vec3 beachPosition(const run::Race& race,const Cue& cue,double frame,double metres) {
    if(cue.sound==Sound::seaair) return {0,float(config::eyeHeight),-float(shore)};
    const auto engine=cue.sound==Sound::outboard || cue.sound==Sound::turbine;
    const auto m=engine ? world::Passage::launch(cue.flight,frame) :
        world::Passage::gust(race,cue.crossing-run::Race::shore,frame);
    const auto centre=cue.sound==Sound::shade ? miami::parasolSpan/2 :
                      cue.sound==Sound::icebox ? miami::chestDepth/2 : 0.;
    vec3 p=m*glm::vec4(0,float(centre),engine ? -float(miami::length/2) : 0.f,1);
    p.z-=float(metres);
    return p;
}

constexpr double entrance=(tokyo::start+tokyo::end)/2;
void cityGates(std::vector<Cue>& schedule) {
    // Offsets in the authored prints are real seconds. Convert them
    // back to course time at the clean run's top tempo, before queueing.
    constexpr auto tempo=1+run::rules::speedup;
    const auto post=[&](Sound id,unsigned gate,double position,double lead,double db,double nearField) {
        const double seconds=tokyo::finishFrame/hz+(position-tokyo::last)/takeSpeed-tempo*lead;
        if (!(seconds>=0 && seconds*rate<cityLength)) throw std::logic_error("Cue off the crossing");
        schedule.push_back({id,Anchor::obstacle,unsigned(std::lround(seconds*rate)),gain(db),
                            float(nearField),run::Race::streets+gate});
    };
    constexpr auto end=unsigned(tokyo::gates.size());
    constexpr auto lane=config::link*spot::propLinks;
    constexpr auto bar=config::link*spot::beamLinks;
    post(Sound::rainstart,end,entrance,spot::open,level::rainstart,temple::bay);
    post(Sound::express,end,tokyo::lead,spot::rail,level::express,tokyo::railX);
    post(Sound::cars,end,tokyo::lead,spot::wheels,level::cars,tokyo::railX);
    post(Sound::herald,end,tokyo::mark-tokyo::stroke,spot::call,level::herald,tokyo::length);
    post(Sound::glide,end,tokyo::answer-world::RainBell::crown,spot::tailLift,level::glide,tokyo::stroke);
    bool second=false;
    for(unsigned i=0;i<end;++i) {
        const auto& gate=tokyo::gates[i];
        const auto at=gate.metres;
        using enum tokyo::Hazard;
        switch(gate.hazard) {
        case arcade:
            // The cabinet lands halfway through the warning arc.
            post(second ? Sound::arcade1 : Sound::arcade0,i,
                 at-(1-tokyo::brace)*gate.signal.frames*takeSpeed/hz,spot::cabinet,
                 second ? level::arcade1 : level::arcade0,temple::bay);
            second=!second;
            break;
        case vend:
            post(Sound::vending,i,at-(1-tokyo::brace)*gate.signal.frames*takeSpeed/hz,
                 spot::slot,level::vending,temple::bay);
            break;
        case cans: post(Sound::tins,i,at,spot::spill,level::tins,lane); break;
        case awning: post(Sound::flap,i,at+config::link,spot::fabric,level::flap,bar); break;
        case crowd: post(Sound::umbrella,i,at,spot::pedestrian,level::umbrella,lane); break;
        case whisker: post(Sound::barbel,i,at+config::link,spot::bell,level::barbel,bar); break;
        case wake: post(Sound::wake,i,at,spot::wash,level::wake,lane); break;
        }
    }
}

vec3 cityPosition(const run::Race& race,const Cue& cue,double frame,double metres) {
    vec3 p;
    switch(cue.sound) {
    case Sound::rainstart: return {0,float(config::eyeHeight),-float(entrance)};
    case Sound::express:
    case Sound::cars:
        p=world::Passage::express(frame);
        // The second source is the continuous line of passing wheels.
        // Stay beside the listener until the last coach goes by.
        if(cue.sound==Sound::cars) p.z-=std::clamp(p.z,0.f,float(tokyo::pitch*tokyo::cars));
        break;
    case Sound::herald:
    case Sound::glide:
        p=world::RainBell::flight(metres)*glm::vec4(0,-world::RainBell::crown,world::RainBell::nose,1);
        break;
    default: {
        const auto gate=cue.crossing-run::Race::streets;
        const auto m=world::Passage::street(race,gate,frame);
        const auto kind=tokyo::gates.at(gate).hazard;
        const auto high=kind==tokyo::Hazard::arcade || kind==tokyo::Hazard::vend;
        const auto h=high ? tokyo::caseRise/2 : kind==tokyo::Hazard::crowd ? config::eyeHeight : 0.;
        p=m*glm::vec4(0,float(h),0,1);
        break;
    }
    }
    p.z-=float(metres);
    return p;
}

void desertGates(std::vector<Cue>& schedule) {
    constexpr auto middle=(sahara::start+sahara::end)/2;
    const auto post=[&](Sound id,double seconds,double db,double range,unsigned offset) {
        if (!(seconds>=0 && seconds*rate<roadLength)) throw std::logic_error("Cue off the Salt Road");
        schedule.push_back({id,Anchor::obstacle,unsigned(std::lround(seconds*rate)),gain(db),float(range),
                            run::Race::dunes+offset});
    };
    post(Sound::sunwheel,sahara::finishFrame/hz+(middle-sahara::last)/takeSpeed-spot::open,
         level::sunwheel,temple::bay,unsigned(sahara::gates.size()));
    for(unsigned i=0;i<sahara::gates.size();++i) {
        const auto& mark=sahara::gates[i];
        const auto time=mark.frame/hz;
        switch(mark.hazard) {
        case sahara::Hazard::tumble:
            post(Sound::tumble,time-spot::roll,level::tumble,config::link*spot::propLinks,i);
            break;
        case sahara::Hazard::squall:
            post(Sound::canvas,time+config::link/takeSpeed-spot::gust,level::canvas,config::link*spot::beamLinks,i);
            break;
        case sahara::Hazard::silt:
            post(Sound::silt,time-spot::bubbles,level::silt,config::link*spot::propLinks,i);
            break;
        }
    }
}

void gates(std::vector<Cue>& schedule) {
    using enum temple::Trap;
    constexpr double linkTime=config::link/takeSpeed;
    const auto cue=[&](Sound id,double seconds,double db,double range,unsigned number,unsigned lane=0) {
        if (!(seconds>=0 && seconds*rate<journeyLength))
            throw std::logic_error("Cue outside Journey");
        schedule.push_back({id,Anchor::obstacle,unsigned(std::lround(seconds*rate)),gain(db),float(range),
                            run::Race::boundary+number,lane});
    };
    const double middle=(temple::start+temple::end)/2;
    const double entry=temple::finishFrame/hz+(middle-temple::last)/takeSpeed;
    cue(Sound::aperture,entry-spot::open,level::lock,temple::bay,unsigned(temple::gates.size()));
    for (unsigned i=0;i<temple::gates.size();++i) {
        const auto& gate=temple::gates[i];
        const double at=gate.frame/hz;
        switch (gate.trap) {
        case boulder:
            cue(Sound::boulder,at-spot::roll,level::rock,config::link*spot::propLinks,i);
            break;
        case blade:
            cue(Sound::pendulum,at+linkTime-spot::swoop,level::edge,config::link*spot::beamLinks,i);
            break;
        case floor:
            cue(Sound::fracture,at-temple::dropLead/cadence-spot::split,level::tiles,config::link*spot::propLinks,i);
            break;
        case darts:
            for (unsigned k=0;k<temple::flights;++k) {
                const double start=at+(double(k)-temple::flights/2)*linkTime/2;
                cue(Sound::dart,start,level::bolt,config::link,i,k);
            }
            break;
        }
    }
    std::stable_sort(schedule.begin(),schedule.end(),[](const Cue& a,const Cue& b){return a.sample<b.sample;});
}

vec3 moving(const run::Race& race,const Cue& cue,double frame,double metres) {
    if (cue.sound==Sound::aperture) {
        // The copper chime belongs to the lip of the advancing arch.
        return {0,float(config::eyeHeight),-float((temple::start+temple::end)/2)};
    }
    if(cue.sound==Sound::sunwheel)
        return {0,float(config::eyeHeight),-float((sahara::start+sahara::end)/2)};
    // The train and Rain Bell carry the one-past-Tokyo sentinel,
    // also the first beach gate. Dispatch by bank before gate number.
    if(cue.sound>=Sound::glacier) return ice::position(race,cue,metres);
    if(cue.sound>=Sound::riverside) return pier::position(race,cue,metres);
    if(cue.sound>=Sound::wirewind) return creek::position(race,cue,frame,metres);
    if(cue.sound>=Sound::seaair) return beachPosition(race,cue,frame,metres);
    if(cue.crossing>=run::Race::streets) return cityPosition(race,cue,frame,metres);
    if(cue.crossing>=run::Race::dunes) {
        const auto m=world::Passage::crossing(race,cue.crossing-run::Race::dunes,frame);
        vec3 p=m[3];
        p.z-=float(metres);
        return p;
    }
    auto i=cue.crossing-run::Race::boundary;
    const auto m=world::Passage::mechanism(race,i,cue.flight,frame);
    const float hang=cue.sound==Sound::pendulum ? float(temple::bladeLow-temple::swingTop) : 0.f;
    vec3 position=m*glm::vec4(0,hang,0,1);
    position.z-=float(metres);
    return position;
}
} // namespace

Live::Live() {
    for (const auto& cue : spotTake())
        if (cue.source == Anchor::obstacle)
            scheduled.push_back(cue);
    static_assert(std::size(tiers) == run::rules::tiers);
}

void Live::contacts(const run::Race& race, const run::Pose& pose) {
    using enum Anchor;
    using enum run::Action;
    const auto add = [&](Sound id, Anchor where, double db) {
        history.push_back({id, where, sample, gain(db), float(config::link), 0});
    };
    // The look layer starts at the spine. Only the lower-body clip can
    // plant a shoe. Keep the opening contact silent and accent recovery.
    const auto& s = race.now;
    const auto distance=rig::course(pose.course).metres;
    const bool flying=race.end()>=run::Route::sky && distance>=descent::release;
    const bool sealed=flying && descent::closed(distance);
    const bool shelf=race.ice && distance>=ice::halfway;
    const bool river=race.river && distance>=pier::halfway;
    const bool inland=race.inland && distance>=creek::halfway;
    const bool coast=race.coast && distance>=shore;
    const bool rain=!coast && race.city && distance>=entrance;
    const bool sand=!coast && race.desert && !rain && distance>=(sahara::start+sahara::end)/2;
    const bool final=race.desert && s.next==race.count();
    if(!flying && final && s.hearts && race.before.next<s.next)
        add(shelf ? Sound::summit : river ? Sound::cadence : inland ? Sound::ridge : coast ? Sound::landfall : rain ? Sound::links : Sound::arch,hands,
            shelf ? level::summit : river ? level::cadence : inland ? level::ridge : coast ? level::landfall : rain ? level::links : level::arch);
    const bool caught=s.stuck && !race.before.stuck;
    const auto pool=[&](Sound id,double db) {
        history.push_back({id,obstacle,sample,gain(db),float(config::link),s.next-1});
    };
    if(caught) pool(Sound::caught,level::caught);
    if(race.before.stuck==sahara::release && s.course>race.before.course)
        pool(Sound::loose,level::loose);
    const bool acting = pose.action.weight > .5;
    const auto legs = acting ? pose.action : pose.wrap.weight > .5 ? pose.wrap : pose.gait;
    const auto plant = footPlant[unsigned(legs.frame)];
    if (!flying && acting && airborne == run::Action::stride && pose.move == slide) {
        add(Sound::land, hisRight, level::sit);
        if(shelf) add(Sound::slide, skid, level::slide);
        else if(river) add(Sound::skid, skid, level::skid);
        else if(inland) add(Sound::scuff, skid, level::scuff);
        else if(coast) add(Sound::sweep, skid, level::sweep);
        else if(rain) add(Sound::runnel, skid, level::runnel);
        else if(sand) add(Sound::furrow, skid, level::furrow);
        else add(Sound::skid, skid, level::skid);
        airborne = slide;
    }
    if (!flying && acting && pose.move == jump && !plant && pose.action.frame <= run::rules::leap.peak)
        airborne = jump;
    if (!flying && started && plant && plant != foot) {
        const auto ground=shelf ? (distance>=polar::entry && distance<polar::mouth ? Footing::glass : Footing::firn) :
                          river ? (distance>=neva::landing ? Footing::jetty : Footing::granite) :
                          inland ? Footing::gravel : coast ? Footing::boards :
                          rain ? Footing::water : sand ? Footing::sand : Footing::paving;
        stepPair(history, sample, plant, step++, airborne == jump, airborne == slide,ground);
        airborne = run::Action::stride;
    }
    foot = plant;
    if (!caught && s.impact > race.before.impact)
        add(sealed ? Sound::shunt : Sound::land, hands, sealed ? level::shunt : level::landing);
    // A hard pull has one onset. Wait for an unload and never
    // overlap two versions of the same creak.
    const bool pull = pose.tension >= lookPull;
    if (pull && !tight && (!cuff || sample - lastPull >= clips[unsigned(Sound::sleeve0)].frames)) {
        if(sealed) add(Sound::buckle,hands,level::buckle);
        else add(cycle(Sound::sleeve0, Sound::sleeve3, cuff++), hands, level::grip);
        lastPull = sample;
    }
    tight = pull;
    if (!sealed && pose.reaction != run::Reaction::forward) {
        struct Breath { unsigned frame; Sound voice; double db; };
        constexpr Breath breaths[]{
            {spot::intake, Sound::gasp, level::intake}, {spot::alarm, Sound::startle, level::alarm},
            {spot::laugh, Sound::laugh, level::laugh}, {spot::exhale, Sound::smile, level::exhale}};
        const auto breath = breaths[unsigned(pose.reaction)];
        if (race.before.glance.start != s.glance.start) face = 0;
        if (started && !acting && !final && face < breath.frame && pose.face.frame >= breath.frame) {
            if (sand && (breath.voice==Sound::startle || breath.voice==Sound::gasp)) {
                // Keep the same jaw marker. Let the quick turns play as
                // a sharp intake, a voiced catch, then an unvoiced release.
                constexpr Sound variants[]{Sound::crossair,Sound::catchair,Sound::downair};
                static_assert(std::size(variants)==std::size(level::air));
                const auto i=air++%std::size(variants);
                add(variants[i],jaw,level::air[i]);
            } else add(breath.voice,jaw,breath.db);
        }
    }
    face = pose.face.frame;
    // Crossing sounds follow course progress, even when the music changes
    // speed. Once triggered, play the recording on the output clock.
    while (index < scheduled.size() && scheduled[index].sample <= pose.course * audio::stride) {
        auto cue = scheduled[index++];
        cue.sample = sample;
        history.push_back(cue);
    }
}

void Live::advance(const run::Race& race, const rig::Performance& take, const rig::Hold& hold) {
    const run::Pose pose(race, 1);
    if(!started && race.journey) {
        descent::schedule(scheduled,race.end());
        if(race.ice) ice::schedule(scheduled);
        if(race.river) pier::schedule(scheduled);
        if(race.inland) creek::schedule(scheduled);
        if(race.coast) beachGates(scheduled);
        if(race.city) cityGates(scheduled);
        if(race.desert) desertGates(scheduled);
        gates(scheduled);
        // An optional approach start has no backlog of audible transients.
        while(index<scheduled.size() && scheduled[index].sample<pose.course*stride) ++index;
    }
    sample = race.now.tick * stride;
    static_assert(journeyLength>=unsigned(temple::finishFrame+1)*stride);
    const bool crossed=race.journey && rig::course(pose.course).metres>=temple::start;
    static_assert(roadLength>=unsigned(sahara::finishFrame+1+
                  run::rules::hearts*(sahara::hold+sahara::release))*stride);
    const bool arid=race.desert && rig::course(pose.course).metres>=sahara::start;
    static_assert(cityLength>=unsigned(tokyo::finishFrame+1+
                  run::rules::hearts*(sahara::hold+sahara::release))*stride);
    const bool city=race.city && rig::course(pose.course).metres>=tokyo::start;
    static_assert(coastLength>=unsigned(miami::finishFrame+1+
                  run::rules::hearts*(sahara::hold+sahara::release))*stride);
    const bool coast=race.coast && rig::course(pose.course).metres>=miami::start;
    static_assert(creekLength>=unsigned(australia::finishFrame+1+
                  run::rules::hearts*(sahara::hold+sahara::release))*stride);
    const bool inland=race.inland && rig::course(pose.course).metres>=australia::start;
    static_assert(pierLength>=unsigned(neva::finishFrame+1+
                  run::rules::hearts*(sahara::hold+sahara::release))*stride);
    const bool river=race.river && rig::course(pose.course).metres>=neva::start;
    static_assert(shelfLength>=unsigned(polar::finishFrame+1+
                  run::rules::hearts*(sahara::hold+sahara::release))*stride);
    const bool shelf=race.ice && rig::course(pose.course).metres>=polar::start;
    static_assert(flightLength>=unsigned(flight::finishFrame+1+
                  run::rules::hearts*(sahara::hold+sahara::release))*stride);
    const auto metres = rig::course(pose.course).metres;
    const auto dive=race.end()>=run::Route::sky;
    auto section=scoreCount(crossed,arid,city,coast,inland,river,shelf)-1;
    if(dive && metres>=flight::start) {
        using run::Route;
        section=unsigned(metres>=flight::entry ? Route::returnDive :
                         metres>=flight::dock ? Route::station : Route::sky);
        section=std::min(section,unsigned(race.end()));
    }
    tier=race.now.tier()+section*paceCount;
    const auto start = history.size();
    contacts(race, pose);
    levels = envelope(double(sample) / rate, history, lengthFor(race.journey,race.desert,race.city,race.coast,race.inland,race.river,race.ice,race.finale()));
    if(dive) {
        const double exterior=(1-glm::smoothstep(flight::dock,descent::seal,metres))+
            glm::smoothstep(flight::entry,flight::clouds,metres);
        levels.ambience*=float(exterior*(1-pose.flight.brake));
    }
    // Keep the last response on the effects fader. The player can
    // finish at any tempo, even just after losing a heart. Let the
    // bed settle and end the output on the actual final sample.
    if(race.desert && race.now.next==race.count() && race.now.hearts) {
        const auto speed=race.now.speed()*hz;
        const auto release=(race.now.course-race.now.mark(race.count()-1).frame)/speed;
        if(race.end()==run::Route::returnDive)
            levels.music*=float(1-pose.flight.brake);
        else levels.music*=float(1-glm::smoothstep(0.,timing::impact,release));
        levels.master*=float(glm::smoothstep(0.,timing::fadeOut,(race.finish()-race.now.course)/speed));
    }
    const auto lane = pose.her + (take.rightHand ? -1 : 1) * run::rules::centre;
    const auto world = [&](vec3 p) { return vec3(lane - p.x, p.y, -metres - p.z); };
    const auto ear = world(take.runner.eyes() + hold.runner);
    const auto velocity = started ? (ear - listener) * float(hz) : vec3{};
    started = true;
    listener = ear;
    const auto source = [&](const Cue& cue) -> vec3 {
        using enum Anchor;
        if(cue.source==Anchor::obstacle && cue.sound>=Sound::lift)
            return descent::position(race,cue,ear);
        // The finish chime follows the listener at a fixed distance.
        if(cue.sound==Sound::arch || cue.sound==Sound::links || cue.sound==Sound::landfall || cue.sound==Sound::ridge || cue.sound==Sound::cadence || cue.sound==Sound::summit)
            return ear-vec3(0,0,float(config::link));
        switch (cue.source) {
        case jaw: return world(take.her.joint("jaw")[3]);
        case hands: return world(hold.centre);
        case skid: return {ear.x, 0, ear.z - float(spot::skidForward)};
        case obstacle: {
            if (cue.crossing>=run::Race::boundary) return moving(race,cue,pose.course,metres);
            const auto event = quay::crossings[cue.crossing];
            vec3 p = quay::pose(event, pose.course, 0)[3];
            p.x = float(race.lateral(cue.crossing));
            if (event.prop == quay::Prop::piano) p.y += float(quay::lowPoint / 2);
            return p;
        }
        default: {
            const bool hers = cue.source == herLeft || cue.source == herRight;
            const bool left = cue.source == herLeft || cue.source == hisLeft;
            const auto& actor = hers ? take.her : take.runner;
            vec3 p = actor.joint(left ? "ball_l" : "ball_r")[3];
            if (!hers) p += hold.runner;
            p.y = 0;
            return world(p);
        }
        }
    };
    for (auto i = start; i < history.size(); ++i) {
        const auto& cue = history[i];
        const vec3 p = source(cue);
        const auto delay = descent::internal(cue.sound) ? 0u :
            unsigned(std::lround(glm::distance(p, ear) * rate / timing::air));
        active.push_back({cue, p, {++serial, cue.sound, sample + delay, {}}});
    }
    points.clear();
    std::erase_if(active, [&](Active& a) {
        auto& [cue, prev, state] = a;
        auto& k = state.knot;
        // A footfall stays on the paving. A voice moves with the jaw.
        const auto p = cue.source < Anchor::hands ? prev : source(cue);
        k.relative = p - ear;
        const bool body = cue.source >= Anchor::hands && cue.source != Anchor::obstacle;
        const auto speed = body && cue.sample == sample ? velocity : (p - prev) * float(hz);
        const bool cabin=descent::internal(cue.sound) || (dive && descent::closed(metres));
        const auto ratio = cabin ? 1.f : doppler(k.relative, speed, velocity);
        if (sample > state.arrival)
            k.cursor += std::min(sample - state.arrival, stride) * (ratio + k.ratio) * .5f;
        if (k.cursor >= cue.clip().frames) return true;
        k.ratio = ratio;
        k.amplitude = cue.level * cue.range / std::max(cue.range, glm::length(k.relative));
        if(cabin && !descent::internal(cue.sound)) k.amplitude=0;
        prev = p;
        points.push_back(state);
        return false;
    });
}
} // namespace hmh::audio
