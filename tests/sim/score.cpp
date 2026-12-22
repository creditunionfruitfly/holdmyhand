#include "audio/live.hpp"
#include "world/river.hpp"
#include "core/course.hpp"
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

void plunge(rig::Performance& take,bool right,run::Route entry,bool practice) {
    using run::Route;
    using enum Sound;
    run::Race race(config::seed+unsigned(right),Route::returnDive);
    input::approach(race,entry,practice);
    Live mix;
    std::map<Sound,unsigned> hits;
    unsigned serial=0,crossings=0;
    bool seek=true,outside=false,inside=false,landed=false;
    unsigned gate=run::Race::boundaries.at(unsigned(entry));
    Stream clock(true,true,true,true,true,true,true,true);
    constexpr auto roof=(flight::dock+flight::orbit)/2;
    for(;;) {
        mix.advance(race,take,rig::follow(take,run::Pose(race,1),right));
        check(mix.sample==race.now.tick*stride && mix.sample<flightLength);
        const double m=distanceAt(race.now.course);
        if(seek) { clock.seek(mix.sample,mix.tier); seek=false; }
        clock.fill(mix.sample,mix.tier,[&](const Bar& bar,unsigned first){
            check(bar.first<=first && first<bar.end && bar.end<=flightLength);
            if(bar.crossing()) {
                check(bar.previous/paceCount+1==bar.tier/paceCount);
                check(bar.fade()==tiers[bar.tier%paceCount].bar);
                ++crossings;
            }
        });
        if(m>=flight::start) {
            const auto song=m>=flight::entry ? Route::returnDive : m>=flight::dock ? Route::station : Route::sky;
            check(mix.tier==unsigned(std::min(song,race.end()))*paceCount+race.now.tier());
        }
        if(m>=roof && m<flight::entry) {
            check(!mix.levels.ambience);
            inside=true;
        }
        for(const auto& point:mix.points) {
            const auto s=point.sound;
            const auto& k=point.knot;
            check(std::isfinite(k.cursor) && k.ratio>0);
            if(m>=roof && m<flight::entry && k.amplitude>0) check(s>=airlock && s<=shunt);
            if(s>=airlock && s<=shunt) {
                check(k.ratio==1 && point.arrival<=mix.sample);
                check(k.cursor==float(mix.sample-point.arrival));
            }
            if(point.serial<=serial) continue;
            serial=point.serial;
            ++hits[s];
            if(m>=flight::end && m<flight::acting::plant) {
                check(!(s>=firn0 && s<=steel5) && s!=slide && s!=summit);
                if(s==land) check(race.now.impact>race.before.impact);
            }
            if((s>=wingdrop && s<=streamer) || (s>=canister && s<=panel)) {
                check(gate<race.count());
                const auto& g=flight::gates.at(gate-run::Race::sky);
                check(g.metres>m && race.eta(gate)>0);
                const bool cabinSound=gate>=run::Race::station && gate<run::Race::returnDive;
                check((s>=canister)==cabinSound);
                if(cabinSound) check(!k.cursor && point.arrival==mix.sample);
                else {
                    check(point.arrival>mix.sample && k.relative.z<0);
                    outside|=k.ratio!=1;
                }
                ++gate;
            }
            if(s==sole || s==homecoming) {
                check(distanceAt(race.before.course)<flight::acting::plant && m>=flight::acting::plant);
                check(!mix.levels.music && !mix.levels.ambience);
                landed=true;
            }
        }
        if(race.now.finish!=run::Finish::live) break;
        race.step(journey::clean(race));
    }
    check(gate==race.count() && race.now.finish==run::Finish::won && !mix.levels.master);
    if(!practice) {
        check(hits[lift]==1 && hits[airlock]==1 && hits[shield]==1 && hits[brake]==1);
        check(hits[sole]==1 && hits[homecoming]==1 && hits[turnaround]==1);
        check(inside && outside && landed && crossings==3);
        check(race.nextLap());
        clock.seek(0,race.now.tier());
        clock.fill(0,race.now.tier(),[&](const Bar& bar,unsigned first) {
            check(!first && !bar.number && !bar.crossing() && bar.tier==race.now.tier());
        });
    } else {
        check(!hits[lift] && !hits[summit]);
        check(landed==(entry==Route::returnDive));
        if(entry==Route::station) check(inside && !hits[shield] && hits[airlock]==1);
        else check(outside && !hits[airlock] && hits[shield]==1);
    }
}

void passage(rig::Performance& take,bool right,bool practice) {
    run::Race race(config::seed+unsigned(right),run::Route::polar);
    if(practice) input::approach(race);
    Live mix;
    std::map<Sound,unsigned> hits;
    unsigned serial=0,front=0,fracture=0,impact=0,shore=0;
    for(;;) {
        mix.advance(race,take,rig::follow(take,run::Pose(race,1),right));
        const auto m=distanceAt(race.now.course);
        if(m>=polar::start) check(mix.tier==7*paceCount+race.now.tier());
        check(mix.sample==race.now.tick*stride && mix.sample<shelfLength);
        for(const auto& point:mix.points) {
            check(std::isfinite(point.knot.cursor) && point.knot.ratio>0);
            if(point.serial<=serial) continue;
            serial=point.serial;
            const auto s=point.sound;
            ++hits[s];
            const auto p=point.knot.relative;
            const unsigned delay=unsigned(std::lround(glm::length(p)*rate/timing::air));
            check(point.arrival==mix.sample+delay && !point.knot.cursor);
            if(s==Sound::gentoo0 || s==Sound::gentoo1) check(p.x<0 && p.z<0);
            if(s==Sound::powder0 || s==Sound::powder1) {
                while(polar::gates.at(front).hazard!=polar::Hazard::powder) ++front;
                check(race.lateral(run::Race::shelf+front)*p.x>0 && p.y>0 && p.z<0);
                ++front;
            }
            if(s==Sound::cleave || s==Sound::plunge) {
                check(p.x<0 && p.z<0 && point.arrival>mix.sample);
                if(s==Sound::cleave) fracture=point.arrival;
                else { check(p.y<0); impact=point.arrival; }
            }
            if(s==Sound::runup) { check(p.x<0 && p.y<0); shore=point.arrival; }
        }
        if(race.now.finish!=run::Finish::live) break;
        race.step(journey::clean(race));
    }
    check(race.now.finish==run::Finish::won && mix.levels.master==0);
    check(fracture && fracture<impact && impact<shore);
    check(hits[Sound::melt]==2 && hits[Sound::spine]==3);
    check(hits[Sound::vault]==2 && hits[Sound::slide]==2);
    for(auto s:{Sound::glacier,Sound::gentoo0,Sound::gentoo1,Sound::powder0,Sound::powder1,
                Sound::cleave,Sound::plunge,Sound::runup,Sound::summit}) check(hits[s]==1);
    for(auto s:{Sound::firn0,Sound::snow0,Sound::mirror0,Sound::steel0}) check(hits[s]>0);
    check(!hits[Sound::cadence] && hits[Sound::streak]==unsigned(!practice));
}

void rehearse(rig::Performance& take,bool right) {
    run::Race race(config::seed,run::Route::neva);
    input::approach(race);
    Live mix;
    unsigned serial=0,skips=0;
    bool hit=false,ring=false,sky=false,wave=false;
    for(;;) {
        mix.advance(race,take,rig::follow(take,run::Pose(race,1),right));
        const double m=distanceAt(race.now.course);
        const auto at=[&](double d) {
            check(distanceAt(race.before.course)<d && m>=d);
        };
        for(const auto& point:mix.points) {
            if(point.serial<=serial) continue;
            serial=point.serial;
            const auto& p=point.knot.relative;
            if(point.sound==Sound::plop) {
                at(world::Copper::splashAt());
                check(p.x<0 && p.y<0 && p.z>0);
                ring=true;
            }
            if(point.sound==Sound::bronze) ++skips;
            if(point.sound==Sound::streak) {
                at(neva::streak);
                check(p.y>0 && p.z<0);
                sky=true;
            }
            if(point.sound==Sound::asteroid) {
                at(neva::impact);
                check(p.y<0 && p.z<0 && sky && !hit);
                hit=true;
            }
            if(point.sound==Sound::whitewater) { check(hit); wave=true; }
            check(point.sound<Sound::wirewind || point.sound>=Sound::clay0);
        }
        if(race.now.finish!=run::Finish::live) break;
        race.step(journey::clean(race));
    }
    check(skips==3 && ring && wave && race.now.finish==run::Finish::won);
}

void trace(rig::Performance& take, bool right, bool idle, bool through=false,bool desert=false,bool miss=false,bool city=false,bool coast=false,bool inland=false,bool river=false) {
    auto seed = config::seed;
    while (run::Race(seed).mirrored != right) ++seed;
    run::Race race=river ? run::Race(seed,run::Route::neva) :
                   inland ? run::Race(seed,run::Route::australia) :
                   coast ? run::Race(seed,run::Route::miami) : run::Race(seed,through,desert,city);
    Live mix;
    std::map<unsigned,float> cursors;
    std::map<Sound,unsigned> count;
    unsigned tiersSeen{}, footfalls{};
    bool impact{}, ducked{}, load{}, away{}, approach{};
    std::map<unsigned,std::pair<bool,bool>> bolts;
    bool movement=false,skipped=false,approaching=false,receding=false;
    unsigned her{},him{},drips{},splashes{},coral{},shell{};
    std::map<Sound,std::pair<bool,bool>> pass;
    bool arrives=false,leaves=false,diving=false,climbing=false;
    for (;;) {
        const auto hold = rig::follow(take, run::Pose(race,1), right);
        mix.advance(race,take,hold);
        const auto& s = race.now;
        const bool lock=through && rig::course(s.course).metres>=temple::start;
        const bool dry=desert && rig::course(s.course).metres>=sahara::start;
        const bool street=city && rig::course(s.course).metres>=tokyo::start;
        const bool pier=coast && rig::course(s.course).metres>=miami::start;
        const bool dryCreek=inland && rig::course(s.course).metres>=australia::start;
        const bool night=river && rig::course(s.course).metres>=neva::start;
        check(mix.sample == s.tick*stride && mix.tier==s.tier()+(scoreCount(lock,dry,street,pier,dryCreek,night)-1)*paceCount);
        check(mix.sample<lengthFor(through,desert,city,coast,inland,river));
        if (desert && s.finish==run::Finish::won) {
            check(mix.levels.master==0 && mix.levels.music==0);
        } else if (lock) check(mix.levels.master>0);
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
                if (point.sound>=Sound::grain0 && point.sound<=Sound::grain5) ++her;
                if (point.sound>=Sound::track0 && point.sound<=Sound::track5) ++him;
                if (point.sound>=Sound::drip0 && point.sound<=Sound::drip5) ++drips;
                if (point.sound>=Sound::splash0 && point.sound<=Sound::splash5) ++splashes;
                if (point.sound>=Sound::coral0 && point.sound<=Sound::coral5) ++coral;
                if (point.sound>=Sound::shell0 && point.sound<=Sound::shell5) ++shell;
                if (point.sound==Sound::arch || point.sound==Sound::links || point.sound==Sound::landfall || point.sound==Sound::ridge || point.sound==Sound::cadence) check(s.next==race.count() && s.hearts);
                if (point.sound==Sound::caught) check(s.stuck && !race.before.stuck);
                if (point.sound==Sound::loose) check(s.course>race.before.course &&
                                                     race.before.stuck==sahara::release);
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
            if(point.sound==Sound::arch || point.sound==Sound::links || point.sound==Sound::landfall)
                check(std::abs(k.ratio-1)<std::numeric_limits<float>::epsilon());
            if(point.sound==Sound::outboard || point.sound==Sound::turbine) {
                check(k.relative.x>0);
                auto& [closer,further]=pass[point.sound];
                closer|=k.relative.z<0 && k.ratio>1;
                further|=k.relative.z>0 && k.ratio<1;
            }
            if(point.sound==Sound::express) {
                check(k.relative.x>0 && k.relative.y>0);
                arrives|=k.relative.z<0 && k.ratio>1;
                leaves|=k.relative.z>0 && k.ratio<1;
            }
            if(point.sound==Sound::herald) diving|=k.relative.y>0 && k.ratio>1;
            if(point.sound==Sound::glide) climbing|=k.relative.y>0 && k.ratio<1;
            if (point.sound == Sound::tumble) {
                approaching |= k.ratio>1;
                receding |= k.ratio<1;
            }
            if (point.sound == Sound::cask) {
                away |= k.ratio < 1;
                approach |= k.ratio > 1;
            }
        }
        if (s.finish != run::Finish::live) break;
        auto in=idle ? run::Input{} : journey::precision(race);
        if(miss && !skipped && s.next>=run::Race::dunes && in.press==run::Action::jump) {
            in={};
            skipped=true;
        }
        race.step(in);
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
        check(impact==miss && race.now.finish==run::Finish::won);
        check(count[Sound::aperture]==1 && count[Sound::boulder]==number(boulder));
        check(count[Sound::fracture]==number(floor) && count[Sound::pendulum]==number(blade));
        check(count[Sound::dart]==number(darts)*temple::flights && movement);
        for (auto [id,seen]:bolts) check(seen.first && seen.second);
        check(count[Sound::sunwheel]==unsigned(desert));
        for(auto effect:{Sound::riverside,Sound::lens0,Sound::caster,Sound::silk,Sound::lens1,Sound::paw,
                         Sound::plop,Sound::cleat,Sound::tent,Sound::line,Sound::buoy,Sound::streak,
                         Sound::asteroid,Sound::whitewater,Sound::hinge,Sound::cadence})
            check(count[effect]==unsigned(river));
        check(count[Sound::bronze]==(river ? 3u : 0u));
        if(river)
            for(auto i=unsigned(Sound::slab0);i<=unsigned(Sound::deck5);++i) check(count[Sound(i)]>0);
        if(desert) {
            const auto gates=[](sahara::Hazard kind) {
                return std::ranges::count(sahara::gates,kind,&sahara::Gate::hazard);
            };
            check(her && him==her && approaching && receding);
            check(count[Sound::arch]==unsigned(!city) && count[Sound::crossair] && count[Sound::catchair] && count[Sound::downair]);
            check(count[Sound::tumble]==gates(sahara::Hazard::tumble));
            check(count[Sound::canvas]==gates(sahara::Hazard::squall));
            check(count[Sound::furrow]==count[Sound::canvas]);
            check(count[Sound::silt]==gates(sahara::Hazard::silt));
            check(count[Sound::caught]==unsigned(miss) && count[Sound::loose]==unsigned(miss));
            if(city) {
                check(arrives && leaves && diving && climbing);
                check(drips && drips==splashes);
                for(auto id:{Sound::rainstart,Sound::arcade0,Sound::arcade1,Sound::flap,Sound::vending,
                    Sound::express,Sound::cars,Sound::herald,Sound::barbel,Sound::glide,Sound::wake})
                    check(count[id]==1);
                check(count[Sound::links]==unsigned(!coast));
                if(coast) {
                    const auto beach=[](miami::Hazard h) {
                        return std::ranges::count(miami::gates,h,&miami::Gate::hazard);
                    };
                    check(coral && coral==shell);
                    check(count[Sound::landfall]==unsigned(!inland));
                    if(inland) {
                        check(count[Sound::wirewind]==1 && count[Sound::ridge]==unsigned(!river));
                        const auto number=[](australia::Hazard h) {
                            return std::ranges::count(australia::gates,h,&australia::Gate::hazard);
                        };
                        check(count[Sound::pump]==std::ranges::count_if(australia::pumps,
                            [](auto hub){return hub.metres<australia::last;}));
                        check(count[Sound::blaze]==number(australia::Hazard::fire));
                        check(count[Sound::cinders]==count[Sound::blaze]);
                        check(count[Sound::ironstone]==number(australia::Hazard::stone));
                        check(count[Sound::fallen]==number(australia::Hazard::log));
                        check(count[Sound::leaves]==number(australia::Hazard::bough));
                        check(count[Sound::scuff]==count[Sound::leaves]);
                        for(unsigned i=0;i<std::size(level::bound);++i)
                            check(count[Sound(unsigned(Sound::bound0)+i)]==
                                std::ranges::count(australia::contacts,i,&australia::Touch::coat));
                        for(unsigned i=0;i<=unsigned(Sound::grit5)-unsigned(Sound::grit0);++i)
                            check(count[Sound(unsigned(Sound::grit0)+i)] &&
                                  count[Sound(unsigned(Sound::clay0)+i)]);
                    } else check(!count[Sound::wirewind] && !count[Sound::ridge]);
                    for(auto id:{Sound::seaair,Sound::outboard,Sound::turbine,
                                 Sound::surf,Sound::breaker}) check(count[id]==1);
                    check(pass.size()==beach(miami::Hazard::breaker));
                    for(auto [id,turn]:pass) check(turn.first && turn.second);
                    check(count[Sound::shade]==beach(miami::Hazard::parasol));
                    check(count[Sound::icebox]==beach(miami::Hazard::cooler));
                    check(count[Sound::timber]==beach(miami::Hazard::boards));
                    check(count[Sound::banner]==beach(miami::Hazard::banner));
                    check(count[Sound::sweep]==count[Sound::banner]);
                } else check(!coral && !shell && !count[Sound::seaair]);
                const auto street=[](tokyo::Hazard h) {
                    return std::ranges::count(tokyo::gates,h,&tokyo::Gate::hazard);
                };
                check(count[Sound::tins]==street(tokyo::Hazard::cans));
                check(count[Sound::umbrella]==street(tokyo::Hazard::crowd));
                check(count[Sound::runnel]==street(tokyo::Hazard::awning)+street(tokyo::Hazard::whisker));
            } else check(!drips && !splashes && !count[Sound::rainstart]);
        } else check(!her && !him);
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
        plunge(take,right,run::Route::sky,false);
        plunge(take,right,run::Route::station,true);
        plunge(take,right,run::Route::returnDive,true);
        passage(take,right,false);
        passage(take,right,true);
        rehearse(take,right);
        trace(take,right,false);
        trace(take,right,true);
        trace(take,right,false,true);
        trace(take,right,false,true,true);
        trace(take,right,false,true,true,true);
        trace(take,right,false,true,true,false,true);
        trace(take,right,false,true,true,true,true);
        for(bool miss:{false,true}) for(bool inland:{false,true})
            trace(take,right,false,true,true,miss,true,true,inland);
        for(bool miss:{false,true}) trace(take,right,false,true,true,miss,true,true,true,true);
    }
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
