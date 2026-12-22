#include "input/review.hpp"
#include "core/course.hpp"
#include "render/review.hpp"
#include "render/gi/erg.hpp"
#include "hair/air.hpp"
#include "density.hpp"
#include "display.hpp"
#include <iostream>

using namespace hmh;
int main(int argc,char** argv) {
    const bool coast=argc==3 && std::string_view(argv[2])=="--miami";
    const bool city=coast || (argc==3 && std::string_view(argv[2])=="--tokyo");
    const bool sand=city || (argc==3 && std::string_view(argv[2])=="--sahara");
    if (argc!=2 && !sand) return 1;
    Track track(false);
    Review review(track,argv[1],true,true,density::performance,true,sand,city,coast);
    auto& scene=track.scene;
    const auto* draws=scene.draws.data();
    const auto prop=review.quay.props.front().node;
    const auto node=std::ranges::find(scene.nodes,"Gate-0",&engine::render::Node::name);
    if (!review.passage.resident() || node==scene.nodes.end()) return 2;
    const auto palm=std::ranges::find(scene.nodes,"Palm-0",&engine::render::Node::name);
    if(sand!=(palm!=scene.nodes.end())) return 8;
    const auto bell=std::ranges::find(scene.nodes,"Bell-0",&engine::render::Node::name);
    if(city!=(bell!=scene.nodes.end())) return 13;
    const auto boat=std::ranges::find(scene.nodes,"Boat-0",&engine::render::Node::name);
    if(coast!=(boat!=scene.nodes.end())) return 22;
    const std::string lights[]{"Train-0","Bell-0",
        "Gate-"+std::to_string(tokyo::gates.size()-2),"Gate-"+std::to_string(tokyo::gates.size()-1)};
    if(review.ground.lights()!=(city ? std::size(lights)+gi::neon::streams : 0)+(coast ? gi::tide::mirrorRows : 0)) return 20;
    constexpr float aspect=float(config::width)/config::height;
    {
        using namespace studio::pupil;
        const auto& pupil=review.pupil;
        const auto finish=coast?miami::finishFrame:city?tokyo::finishFrame:sand?sahara::finishFrame:temple::finishFrame;
        float low=dark,high=bright;
        for(unsigned t=config::lastFrame+1;t<=finish;++t) {
            const auto now=pupil.at(t);
            if(!(now>=bright && now<=dark &&
                 now-pupil.at(t-1)<=(dark-bright)/(recovery*config::hz)+config::floorLimit)) return 6;
            if(distanceAt(t)<(coast?miami::end:city?tokyo::end:sand?sahara::end:temple::end)) continue;
            low=std::min(low,now);
            high=std::max(high,now);
        }
        if(high-low<=config::floorLimit || !std::isfinite(pupil.at(finish))) return 7;
        std::cout<<(coast ? "Miami Beach" : city ? "Tokyo" : sand ? "Sahara" : "Chamber")<<" pupil diameter in metres "<<low<<".."<<high<<'\n';
    }
    review.restart(config::seed,false);
    const auto& race=*review.race;
    double next=temple::start;
    unsigned crossed=0, landings=0;
    while (race.now.finish==run::Finish::live) {
        const auto frame=review.advance(1./config::hz,input::demo(race));
        auto [lane,d]=rig::course(frame);
        bool sample=city && crossed<tokyo::gates.size() && d>=tokyo::gates[crossed].metres;
        bool beach=coast && landings<miami::gates.size() && d>=miami::gates[landings].metres;
        if (d<next && !beach && !sample && race.now.finish==run::Finish::live) continue;
        const auto revision=scene.deform.revision;
        const auto camera=review.place(frame,{},aspect);
        if(city) {
            const auto& log=scene.deform;
            if(log.recorded!=log.revision || revision==log.revision) return 29;
            const auto first=review.walkers.firstVertex();
            bool both=false, posed=false;
            for(auto r=revision+1;r<=log.revision;++r) {
                const auto span=log.history[log.index(r)];
                if(!span.count || span.firstVertex<log.firstVertex ||
                   span.firstVertex+span.count>scene.vertices.size()) return 30;
                both|=span.firstVertex==log.firstVertex && span.firstVertex+span.count>=first;
                posed|=span.firstVertex+span.count>first;
            }
            if(!both || (d<tokyo::start && posed) || (d>tokyo::last && posed)) return 31;
            if(sample && tokyo::gates[crossed].hazard==tokyo::Hazard::crowd && !posed) return 32;
        }
        if (sand && d>=sahara::end && d<sahara::end+config::chunkMetres/2) {
            const auto ray=gi::erg::key(d);
            const auto disc=camera.project(camera.eye+ray);
            if(!disc || !disc->inside || glm::distance(ray,glm::normalize(gi::erg::sun))>config::floorLimit)
                return 9;
            std::cout<<"Salt Road solar centre "<<disc->uv.x<<", "<<disc->uv.y<<'\n';
        }
        if (!std::isfinite(glm::length(camera.eye-review.grip)) ||
            !std::isfinite(glm::length(camera.forward)) ||
            draws!=scene.draws.data() || scene.nodes[prop].visible!=(d<temple::end) ||
            node->visible!=(d>=temple::start && (!sand || d<sahara::end)) ||
            (sand && palm->visible!=(d>=sahara::start && (!city || d<tokyo::end))) ||
            (city && bell->visible!=(d>=tokyo::start && (!coast || d<miami::end))) ||
            (coast && boat->visible!=(d>=miami::start))) return 3;
        if(beach) {
            scene.updateWorld();
            if(review.ground.seaStart()!=review.ground.count()+std::size(lights)+gi::neon::streams) return 25;
            for(unsigned i=0;i<gi::tide::mirrorRows;++i) {
                const auto slot=scene.draws[review.ground.seaStart()+i].node;
                const auto it=std::ranges::find(scene.nodes,gi::tide::mirrors[i].node,&engine::render::Node::name);
                if(it==scene.nodes.end() || scene.nodes[slot].visible ||
                   scene.nodes[slot].world!=it->world) return 26;
            }
            const auto& g=miami::gates[landings++];
            const auto wind=hair::draft(g.metres-config::link,true,true,true);
            const bool wake=g.hazard==miami::Hazard::breaker;
            if(std::abs(wind.x-miami::crosswind*(wake?2:1))>config::floorLimit) return 23;
            if(!wake && g.hazard!=miami::Hazard::banner) {
                scene.updateWorld();
                unsigned mask=0;
                for(unsigned i=review.ground.count();i<scene.deform.firstDraw;++i) {
                    const auto& draw=scene.draws[i];
                    if(scene.materials[draw.material].name=="Tide Pavers") mask|=review.ground.mask(scene,draw);
                }
                bool found=false;
                for(unsigned i=0;i<review.ground.count();++i) if(mask&(1u<<i)) {
                    const auto& m=scene.nodes[scene.draws[i].node].world;
                    if(std::abs(m[3].z+g.metres-d)<config::floorLimit && m[0].x==float(g.halfWidth)) found=true;
                }
                if(!found) return 24;
            }
        }
        if(sample) {
            // The fallen case rests on its back, the remaining base
            // shadows end exactly at the surface of the wet street.
            scene.updateWorld();
            for(unsigned i=0;i<std::size(lights);++i) {
                const auto slot=scene.draws[review.ground.count()+i].node;
                const auto& lamp=scene.nodes[slot];
                const auto it=std::ranges::find_if(scene.nodes,[&](auto& n) {
                    return n.name==lights[i] && review.passage.city(unsigned(&n-scene.nodes.data()));
                });
                if(it==scene.nodes.end() || lamp.visible || lamp.world!=it->world) return 21;
            }
            unsigned mask=0;
            for(unsigned i=review.ground.count();i<scene.deform.firstDraw;++i) {
                const auto& draw=scene.draws[i];
                if(scene.materials[draw.material].name=="Rain Rain") mask|=review.ground.mask(scene,draw);
            }
            const auto& gate=tokyo::gates[crossed++];
            using enum tokyo::Hazard;
            if(gate.hazard==crowd) {
                unsigned found=0;
                const auto begin=review.ground.firstCrossing();
                for(unsigned i=begin;i<review.ground.seaStart();++i) {
                    const auto& node=scene.nodes[scene.draws[i].node];
                    const auto at=node.world[3];
                    if(node.visible) return 33;
                    if(at.y<0 || std::abs(at.z+gate.metres-d)>tokyo::joint) continue;
                    if(at.y>1 || std::abs(at.x-race.lateral(run::Race::streets+crossed-1))>tokyo::joint)
                        return 34;
                    ++found;
                }
                if(found!=1) return 35;
            } else if(gate.hazard==arcade || gate.hazard==vend || gate.hazard==cans) {
                const auto offset=gate.metres-d;
                unsigned found=0;
                for(unsigned i=0;i<review.ground.count();++i) {
                    if(!(mask&(1u<<i))) continue;
                    const auto& m=scene.nodes[scene.draws[i].node].world;
                    if(std::abs(m[3].z+offset)>gate.halfDepth || m[0].x<m[1].y) continue;
                    if(std::abs(m[3].y-m[1].y)<config::floorLimit) ++found;
                }
                if(!found || (gate.hazard==arcade && found<3)) return 18;
            }
        }
        if(d>=next) next+=config::chunkMetres/2.;
    }
    if (race.now.finish!=run::Finish::won || race.now.next!=race.count()) return 4;
    if(coast) {
        if(landings!=miami::gates.size() || crossed!=tokyo::gates.size()) return 25;
        for(bool hand:{true,false}) {
            review.restart(config::seed,hand,false,true);
            auto& lead=*review.race;
            if(!lead.practice || lead.now.next!=run::Race::shore || lead.now.score) return 26;
            bool overlap=false,shade=false;
            while(lead.now.finish==run::Finish::live) {
                const auto frame=review.advance(1./config::hz,input::demo(lead));
                if(lead.now.tick%(config::hz/2) && lead.now.finish==run::Finish::live) continue;
                review.place(frame,{.right=hand},aspect);
                overlap|=bell->visible && boat->visible;
                shade|=review.faceShade>0 && review.gripShade>0;
                if(draws!=scene.draws.data() || !std::isfinite(glm::length(review.grip))) return 27;
            }
            if(!overlap || !shade || bell->visible || !boat->visible || lead.now.finish!=run::Finish::won) return 28;
        }
    } else if(city) {
        if(crossed!=tokyo::gates.size()) return 19;
        for(bool hand:{false,true}) {
            review.restart(config::seed,hand,false,true);
            const auto& lead=*review.race;
            if(!lead.practice || lead.now.next!=run::Race::streets || lead.now.score) return 14;
            unsigned visible=0,eyes=0;
            while(lead.now.finish==run::Finish::live) {
                const auto frame=review.advance(1./config::hz,input::demo(lead));
                if(lead.now.tick%config::hz && lead.now.finish==run::Finish::live) continue;
                const auto camera=review.place(frame,{.right=hand},aspect);
                if(draws!=scene.draws.data() || !std::isfinite(glm::length(review.grip)) ||
                   bell->visible!=(distanceAt(frame)>=tokyo::start)) return 15;
                if(bell->visible) {
                    const auto centre=camera.project(glm::vec3(bell->world[3]));
                    if(centre && centre->inside) ++visible;
                    const auto metres=distanceAt(frame);
                    constexpr auto margin=float(ui::style::top+ui::style::line)/config::height;
                    if(metres>=tokyo::mark-tokyo::stroke && metres<tokyo::mark-tokyo::wide/2) {
                        for(int sign:{-1,1}) {
                            const glm::vec4 point(sign*tokyo::eyeSpan,tokyo::eyeLift,tokyo::eyeOut,1);
                            const auto pupil=camera.project(glm::vec3(bell->world*point));
                            if(!pupil || !pupil->inside || pupil->uv.y<margin) return 17;
                            ++eyes;
                        }
                    }
                }
            }
            if(!eyes || !visible || lead.now.finish!=run::Finish::won || lead.now.next!=lead.count()) return 16;
            std::cout<<"Rain Bell centre in view on "<<visible<<" one-second samples\n";
        }
    } else if(sand) {
        for (bool hand:{false,true}) {
            review.restart(config::seed,hand,false,true);
            const auto& lead=*review.race;
            const auto frame=review.advance(0,{});
            review.place(frame,{.right=hand},aspect);
            if(!lead.practice || scene.nodes[prop].visible || !node->visible || palm->visible ||
               draws!=scene.draws.data() || lead.now.score || lead.now.next!=run::Race::dunes ||
               review.sound->sample!=lead.now.tick*audio::stride) return 10;
            for(const auto& p:review.sound->points)
                if(audio::clips[unsigned(p.sound)].bus==audio::Bus::voice ||
                   p.sound==audio::Sound::aperture || p.sound==audio::Sound::boulder) return 11;
            bool heard=false;
            while(distanceAt(lead.now.course)<sahara::end) {
                const auto t=review.advance(1./config::hz,{});
                for(const auto& p:review.sound->points) heard|=p.sound==audio::Sound::sunwheel;
                if(distanceAt(t)>=sahara::start) review.place(t,{.right=hand},aspect);
            }
            if (!heard || !palm->visible || !std::isfinite(glm::length(review.grip))) return 12;
        }
    }
    review.restart(config::seed,true);
    review.place(0,{.right=true},aspect);
    if (!scene.nodes[prop].visible || node->visible || (sand && palm->visible) || (city && bell->visible) || (coast && boat->visible) || draws!=scene.draws.data()) return 5;
    std::cout<<"Full live pose and first-person camera across all chambers and restart.\n";
}
