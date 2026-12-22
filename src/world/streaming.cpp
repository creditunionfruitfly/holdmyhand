#include "streaming.hpp"
#include "bell.hpp"
#include "core/course.hpp"
#include <engine/assets/pack.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <charconv>
#include <numbers>
#include <cmath>
#include <stdexcept>

namespace hmh::world {
namespace r=engine::render;
namespace {
void append(r::Scene& target, r::Scene& stage) {
    const auto offset=[](const auto& a,const auto& b) {
        if (b.size()>std::size_t(std::numeric_limits<int>::max()) ||
            a.size()>std::size_t(std::numeric_limits<int>::max())-b.size())
            throw std::length_error("Stage index overflow");
        return unsigned(a.size());
    };
    const auto node=offset(target.nodes,stage.nodes);
    const auto mat=offset(target.materials,stage.materials);
    const auto images=offset(target.textures,stage.textures);
    const auto first=offset(target.indices,stage.indices);
    const auto vertex=offset(target.vertices,stage.vertices);
    for (auto& m:stage.materials)
        for (int* map : {&m.albedo,&m.normal,&m.orm}) if (*map>=0) *map+=int(images);
    for (auto& d:stage.draws) {
        d.node+=node;
        d.material+=mat;
        d.firstIndex+=first;
    }
    for (auto& i:stage.indices) i+=vertex;
    std::ranges::stable_sort(stage.draws,{},[](auto& d){return std::pair{d.material,d.firstIndex};});
    const auto extend=[](auto& a,auto& b){
        a.insert(a.end(),std::make_move_iterator(b.begin()),std::make_move_iterator(b.end()));
    };
    extend(target.vertices,stage.vertices);
    extend(target.indices,stage.indices);
    extend(target.textures,stage.textures);
    extend(target.materials,stage.materials);
    extend(target.nodes,stage.nodes);
    extend(target.draws,stage.draws);
}

unsigned parseIndex(std::string_view& label) {
    unsigned value{};
    const auto end=label.data()+label.size();
    const auto [p,error]=std::from_chars(label.data(),end,value);
    if (error!=std::errc{} || (p!=end && *p!='-')) throw std::runtime_error("Invalid stage root");
    label.remove_prefix(p-label.data()+(p!=end));
    return value;
}

glm::mat4 rotate(glm::mat4 basis,float angle) {
    const auto point=basis[3];
    basis[3]={0,0,0,1};
    auto m=glm::rotate(glm::mat4(1),angle,glm::vec3(0,0,1))*basis;
    m[3]=point;
    return m;
}
}

void Passage::prepare(r::Scene& scene, const std::filesystem::path& file) {
    if (resident()) throw std::logic_error("Already prepared");
    auto set=engine::assets::loadScene(file,{.validateSurface=true});
    std::vector<bool> sky(scene.nodes.size());
    for (const auto& draw:scene.draws)
        if (scene.materials[draw.material].name=="Heavens") sky[draw.node]=true;
    begin=unsigned(scene.nodes.size());
    for (unsigned i=0;i<begin;++i) if (!sky[i] && scene.nodes[i].visible) outgoing.push_back(i);

    stage(scene,set,Set::clock);
    end=unsigned(scene.nodes.size());
}

void Passage::prepareSand(r::Scene& scene,const std::filesystem::path& file) {
    if(!resident() || three() || scene.nodes.size()!=end)
        throw std::logic_error("Prepare the Salt Road immediately after the clock");
    auto set=engine::assets::loadScene(file,{.validateSurface=true});
    stage(scene,set,Set::canyon);
    far=unsigned(scene.nodes.size());
}

void Passage::prepareCity(r::Scene& scene,const std::filesystem::path& file) {
    if(!three() || four() || scene.nodes.size()!=far)
        throw std::logic_error("Prepare Tokyo immediately after the canyon");
    auto set=engine::assets::loadScene(file,{.validateSurface=true});
    stage(scene,set,Set::district);
    limit=unsigned(scene.nodes.size());
}

void Passage::prepareBeach(r::Scene& scene,const std::filesystem::path& file) {
    if(!four() || five() || scene.nodes.size()!=limit)
        throw std::logic_error("Prepare Miami Beach immediately after Tokyo");
    auto set=engine::assets::loadScene(file,{.validateSurface=true});
    stage(scene,set,Set::strand);
    horizon=unsigned(scene.nodes.size());
}

void Passage::prepareCreek(r::Scene& scene,const std::filesystem::path& file) {
    if(!five() || six() || scene.nodes.size()!=horizon)
        throw std::logic_error("Prepare Ember Creek immediately after Miami Beach");
    auto set=engine::assets::loadScene(file,{.validateSurface=true});
    stage(scene,set,Set::inland);
    ridge=unsigned(scene.nodes.size());
}

void Passage::prepareNeva(r::Scene& scene,const std::filesystem::path& file) {
    if(!six() || seven() || scene.nodes.size()!=ridge)
        throw std::logic_error("Prepare White Night immediately after Ember Creek");
    auto set=engine::assets::loadScene(file,{.validateSurface=true});
    river.prepare(set,ridge);
    append(scene,set);
}

void Passage::prepareIce(r::Scene& scene,const std::filesystem::path& file) {
    const unsigned index=unsigned(scene.nodes.size());
    if(!seven() || eight() || !onNeva(index-1) || onNeva(index))
        throw std::logic_error("Prepare Blue Passage immediately after White Night");
    auto set=engine::assets::loadScene(file,{.validateSurface=true});
    shelf.prepare(set,index);
    append(scene,set);
}

void Passage::prepareFlight(r::Scene& scene,const std::filesystem::path& file) {
    const auto index=unsigned(scene.nodes.size());
    if(!eight() || skies.ready() || !onIce(index-1) || onIce(index))
        throw std::logic_error("Prepare the flight immediately after Blue Passage");
    auto set=engine::assets::loadScene(file,{.validateSurface=true});
    skies.prepare(set,index);
    append(scene,set);
}

namespace {
constexpr auto wakes=[] {
    constexpr auto count=std::ranges::count(miami::gates,miami::Hazard::breaker,&miami::Gate::hazard);
    std::array<double,std::size_t(count)> stations{};
    unsigned i=0;
    for(const auto& gate:miami::gates)
        if(gate.hazard==miami::Hazard::breaker) stations.at(i++)=gate.metres-miami::runup;
    return stations;
}();
}

void Passage::stage(r::Scene& scene,r::Scene& set,Set kind) {
    const bool desert=kind==Set::canyon, urban=kind==Set::district, shore=kind==Set::strand;
    const bool inland=kind==Set::inland;
    std::array<unsigned,wakes.size()> fleet{};
    const auto base=unsigned(scene.nodes.size());
    std::vector<unsigned> found(inland?australia::gates.size():
        shore?miami::gates.size():urban?tokyo::gates.size():desert?sahara::gates.size():temple::gates.size());
    std::array<bool,RainBell::size> joints{};
    const auto range=inland?australia::scenery:
        shore?miami::scenery:urban?tokyo::scenery:desert?sahara::scenery:temple::last+temple::scenery;
    for (unsigned j=0;j<set.nodes.size();++j) {
        auto& node=set.nodes[j];
        if (node.parent>=0) throw std::runtime_error("Expected independent stage transforms");
        const double metres=-node.local[3].z;
        if (!(metres>=0 && metres<=range))
            throw std::runtime_error("Scene root outside the track");
        const auto id=unsigned(metres/config::chunkMetres);
        while (id>=chunks.size()) {
            const auto z=-double(chunks.size())*config::chunkMetres;
            chunks.push_back({grid.split({0,0,z}),{}});
        }
        const auto& origin=chunks[id].origin;
        auto& part=chunks[id].parts.emplace_back(Attachment{base+j,Part::stone});
        part.local=node.local;
        part.local[3].z=grid.relative(grid.split({0,0,-metres}),origin).z;
        std::string_view label=node.name;
        if (label.starts_with("Gate-")) {
            label.remove_prefix(std::string_view("Gate-").size());
            part.part=Part::mechanism;
            part.number=parseIndex(label);
            double at;
            if (inland) {
                at=australia::gates.at(part.number).metres;
            } else if (shore) {
                at=miami::gates.at(part.number).metres;
            } else if (urban) {
                at=tokyo::gates.at(part.number).metres;
            } else if (desert) {
                at=sahara::gates.at(part.number).metres;
            } else {
                const auto& gate=temple::gates.at(part.number);
                if (gate.trap==temple::Trap::darts) part.lane=parseIndex(label);
                at=gate.metres;
            }
            if (!label.empty() || part.lane>=temple::flights ||
                (found[part.number] & (1u<<part.lane)) || std::abs(metres-at)>temple::joint)
                throw std::runtime_error("Unexpected stage attachment");
            found[part.number]|=1u<<part.lane;
        } else if (inland && label.starts_with("Pump-")) {
            part.part=Part::pump;
        } else if (inland && label.starts_with("Crown-")) {
            part.part=Part::gum;
        } else if (shore && (label.starts_with("Boat-") || label.starts_with("Spray-"))) {
            const bool craft=label.starts_with("Boat-");
            part.part=craft ? Part::launch : Part::trail;
            label.remove_prefix(label.find('-')+1);
            part.number=parseIndex(label);
            const auto flag=craft ? 1u : 2u;
            if(!label.empty() || part.number>=fleet.size() || (fleet[part.number]&flag) ||
               std::abs(wakes[part.number]-metres)>temple::joint ||
               std::abs(part.local[3].x-miami::abscissa)>temple::joint)
                throw std::runtime_error("Misplaced launch");
            fleet[part.number]|=flag;
        } else if (shore && label.starts_with("Reef-")) {
            part.part=Part::sail;
        } else if (shore && label.starts_with("Crown-")) {
            part.part=Part::crown;
        } else if (shore && label.starts_with("Flag-")) {
            part.part=Part::flag;
        } else if (urban && label.starts_with("Train-")) {
            part.part=Part::train;
            label.remove_prefix(std::string_view("Train-").size());
            part.number=parseIndex(label);
            if(!label.empty() || part.number>=tokyo::cars ||
               std::abs(part.local[3].x-tokyo::railX)>tokyo::joint ||
               std::abs(part.local[3].y-tokyo::deck)>tokyo::joint)
                throw std::runtime_error("Train outside the guideway");
        } else if (urban && (label.starts_with("March-") || label.starts_with("Foot-"))) {
            const bool shoe=label.starts_with("Foot-");
            part.part=shoe ? Part::shoe : Part::person;
            label.remove_prefix(label.find('-')+1);
            part.number=parseIndex(label);
            part.lane=parseIndex(label);
            if(!label.empty() || part.lane>=tokyo::walkers*(shoe ? 2 : 1) ||
               tokyo::gates.at(part.number).hazard!=tokyo::Hazard::crowd)
                throw std::runtime_error("Unexpected crowd member");
        } else if (urban) {
            for(unsigned i=0;i<std::size(RainBell::names);++i) {
                if(!label.starts_with(RainBell::names[i])) continue;
                label.remove_prefix(RainBell::names[i].size());
                part.part=Part::animal;
                const auto n=parseIndex(label);
                if(!label.empty() || n>=RainBell::counts[i]) throw std::runtime_error("Unknown Rain Bell part");
                part.number=RainBell::index(RainBell::Joint(i),n);
                if(joints[part.number]) throw std::runtime_error("Repeated Rain Bell part");
                joints[part.number]=true;
                break;
            }
        } else if (desert && label.starts_with("Streamer-")) part.part=Part::streamer;
        else if (label.starts_with("Regulator-")) part.part=Part::regulator;
        else if (label.starts_with("Orbit-")) {
            part.part=Part::orbit;
            label.remove_prefix(std::string_view("Orbit-").size());
            part.number=parseIndex(label);
            part.lane=parseIndex(label);
        }
        node.visible=false;
    }
    for (unsigned i=0;i<found.size();++i) {
        const bool bolts=kind==Set::clock && temple::gates[i].trap==temple::Trap::darts;
        if (found[i]!=(bolts ? (1u<<temple::flights)-1 : 1))
            throw std::runtime_error("Incomplete stage mechanism");
    }
    if(shore && !std::ranges::all_of(fleet,[](auto n){return n==3;}))
        throw std::runtime_error("Missing launch or spray");
    if(urban && std::ranges::find(joints,false)!=joints.end())
        throw std::runtime_error("Incomplete Rain Bell");
    append(scene,set);
}

glm::mat4 Passage::mechanism(const run::Race& race,unsigned gate,unsigned flight,double frame) {
    using namespace temple;
    const auto& item=gates.at(gate);
    const auto i=run::Race::boundary+gate;
    const auto& status=race.now.mark(i);
    const auto t=(frame-item.frame)/config::hz;
    const auto fall=[](double time){return quay::gravity*time*time/2;};
    const double elapsed=(frame-status.frame)*config::takeSpeed/config::hz;
    const double release=status.result==run::Result::hit ? glm::smoothstep(0.,run::rules::front,elapsed) : 0.;
    double x=race.lateral(i), y=0, z=distanceAt(frame)-item.metres, angle=0;
    glm::vec3 axis(1,0,0);
    switch (item.trap) {
    case Trap::boulder: {
        const double travel=std::clamp(t*config::takeSpeed*quay::rollFraction,-trackWidth,trackWidth);
        x+=std::copysign(config::link*release,x);
        y=stoneRadius;
        z+=travel;
        angle=travel/stoneRadius;
        break;
    }
    case Trap::blade: {
        y=swingTop;
        const auto arm=swingTop-bladeLow;
        const auto phase=t*std::sqrt(quay::gravity/arm);
        angle=-std::asin(swing/arm)*std::sin(phase);
        angle+=release*std::acos(1-config::link/arm);
        break;
    }
    case Trap::floor: {
        const double since=std::max(0.,t+dropLead/config::cadence);
        y=std::max(water-breakDepth,-fall(since));
        angle=std::atan2(-y,trackWidth);
        axis={0,0,1};
        break;
    }
    case Trap::darts: {
        // A staggered row, one launch per socket. Lead and follower
        // cross together inside the low portion of the recorded slide.
        const double travel=config::link/config::takeSpeed;
        const double step=travel/2;
        const double since=std::clamp(t+(double(flights/2)-flight)*step,0.,travel);
        const double sign=gate%2 ? -1 : 1;
        x=sign*trackWidth*(since/travel-.5);
        // Put the shot arriving on the lead plant in the bottom
        // socket. Keep the rest of the volley at or above it.
        constexpr auto lead=(flights/2+flights-1)%flights;
        const auto row=(flight+flights-lead)%flights;
        y=volleyY+row*run::rules::beamWidth+fall(step)-fall(since);
        if (sign<0) {angle=std::numbers::pi;axis={0,1,0};}
        break;
    }
    }
    auto base=glm::translate(glm::mat4(1),glm::vec3(x,y,z));
    return glm::rotate(base,float(angle),axis);
}

glm::mat4 Passage::crossing(const run::Race& race,unsigned gate,double frame) {
    const auto& item=sahara::gates.at(gate);
    const auto i=run::Race::dunes+gate;
    const auto& status=race.now.mark(i);
    const auto t=(frame-item.frame)/config::hz;
    const double elapsed=(frame-status.frame)*config::takeSpeed/config::hz;
    const double release=status.result==run::Result::hit ? glm::smoothstep(0.,run::rules::front,elapsed) : 0.;
    double x=race.lateral(i), y=0, z=distanceAt(frame)-item.metres, angle=0;
    switch(item.hazard) {
    case sahara::Hazard::tumble: {
        const double span=temple::trackWidth;
        const double travel=std::clamp(t*config::takeSpeed*quay::rollFraction,-span,span);
        x+=std::copysign(config::link*release,x);
        y=sahara::stoneRadius;
        z+=travel;
        angle=travel/y;
        break;
    }
    case sahara::Hazard::squall:
        // The lower seam remains the pivot. Tilt the loose top in the
        // gust and let the entire sail rise away from a missed slide.
        y=sahara::clothLow+config::link*release;
        angle=sahara::deflection*std::sin(t*config::cadence*std::numbers::pi);
        break;
    case sahara::Hazard::silt: break;
    }
    auto base=glm::translate(glm::mat4(1),glm::vec3(x,y,z));
    return glm::rotate(base,float(angle),glm::vec3(1,0,0));
}

glm::mat4 Passage::launch(unsigned number,double frame,bool foam) {
    using namespace miami;
    const double metres=distanceAt(frame);
    const double travelAlong=ratio*(metres-wakes.at(number));
    const double offset=std::clamp((travelAlong+length)/length,0.,1.);
    // Ease from the centre of the channel into an offshore turn.
    // Integrating the ramp keeps the model aligned to its velocity.
    const double bend=glm::radians(turn);
    const auto slope=std::tan(bend);
    const auto yaw=std::atan(offset*slope);
    const auto x=abscissa+slope*(offset*offset*length/2+std::max(0.,travelAlong));
    const auto wave=2*std::numbers::pi*travelAlong/length;
    const auto y=water+(foam ? 0. : kerb*(1+std::sin(wave)));
    const auto z=metres-wakes[number]+travelAlong;
    auto m=glm::translate(glm::mat4(1),glm::vec3(x,y,z));
    m=glm::rotate(m,float(yaw),glm::vec3(0,1,0));
    if (foam) return m;
    m=glm::rotate(m,float(-glm::radians(pitch)*(1+std::cos(wave)/2)),glm::vec3(1,0,0));
    return glm::rotate(m,float(-glm::radians(bank)*(offset+std::sin(wave)/2)),glm::vec3(0,0,1));
}

glm::mat4 Passage::creek(const run::Race& race,unsigned gate,double frame) {
    using namespace australia;
    const auto& item=gates.at(gate);
    const auto i=run::Race::creek+gate;
    const auto& mark=race.now.mark(i);
    const auto elapsed=(frame-mark.frame)*config::takeSpeed/config::hz;
    const auto release=mark.result==run::Result::hit ? glm::smoothstep(0.,run::rules::front,elapsed) : 0.;
    double x=race.lateral(i), y=0, z=distanceAt(frame)-item.metres, angle=0;
    glm::vec3 axis(1,0,0);
    switch(item.hazard) {
    case Hazard::stone: {
        // Match the relative velocity in Race::mechanism. Stop the
        // distant prop short of the following obstacle.
        const auto roll=std::clamp(z*quay::rollFraction,-config::chunkMetres/2,config::chunkMetres/2);
        x+=std::copysign(config::link*release,x);
        y=stoneRadius;
        z+=roll;
        angle=roll/y;
        break;
    }
    case Hazard::bough:
        y=underside+config::link*release;
        break;
    case Hazard::log:
        y=-bandDepth*release;
        break;
    case Hazard::mob:
        // The prints stay at the landing point. Orient their toes
        // inwards, including when the run mirrors this gate.
        if(x<0) {angle=std::numbers::pi;axis={0,1,0};}
        break;
    case Hazard::fire:
        x+=std::copysign(flameSpan*release,x);
        break;
    }
    auto base=glm::translate(glm::mat4(1),glm::vec3(x,y,z));
    return glm::rotate(base,float(angle),axis);
}

glm::mat4 Passage::gust(const run::Race& race,unsigned gate,double frame) {
    using namespace miami;
    const auto& item=gates.at(gate);
    const auto i=run::Race::shore+gate;
    const auto& status=race.now.mark(i);
    const auto z=distanceAt(frame)-item.metres;
    const auto fraction=1+(frame-item.frame)/item.signal.frames;
    // Approach from beyond the frame, retaining lateral velocity
    // through the warning. Brake to rest at the advertised footprint.
    const auto a=std::min(fraction/brace,1.);
    const auto air=a<=0 ? 1-2*a : (1-a)*(1-a);
    const auto settle=std::min(air,1.);
    const auto after=(frame-status.frame)*config::takeSpeed/config::hz;
    const auto freed=status.result==run::Result::ahead ? 0. :
                     glm::smoothstep(0.,run::rules::front,after);
    double x=race.lateral(i),y=0,roll=0,tilt=0,pivot=0;
    switch(item.hazard) {
    case Hazard::parasol:
        // Tumble about the ferrule, then brace at the kerb. The lane
        // can mirror, but the gust always comes from the sea.
        pivot=parasolSpan/2;
        roll=2*std::numbers::pi*air;
        tilt=glm::radians(turn)*std::sin(roll);
        y=settle*fromWater*(2-settle)/2;
        x+=(fromWater-x)*air;
        break;
    case Hazard::cooler:
        x+=(fromWater-x)*air;
        y=beam*settle*(1-settle)+(1-glm::smoothstep(-brace,0.,fraction))*water;
        roll=settle*glm::radians(bank);
        break;
    case Hazard::boards:
        x=air*fromWater;
        y=beam*settle*(1-settle)-freed*bandDepth+(1-glm::smoothstep(-brace,0.,fraction))*water;
        roll=-settle*glm::radians(pitch);
        break;
    case Hazard::banner:
        x=air*fromWater;
        y=underside+settle*beam+freed*config::link;
        tilt=glm::radians(bank)*std::sin(std::numbers::pi*z/config::link);
        break;
    case Hazard::breaker:
        x=air*fromWater;
        y=-bandDepth*(settle+freed);
        break;
    }
    if(item.x!=0) {
        // Never sweep the clear lane as the front passes the camera.
        const bool hit=status.result==run::Result::hit;
        x+=std::copysign(freed*(hit ? config::link : bandDepth),x);
        y-=beam*freed;
    }
    auto m=glm::translate(glm::mat4(1),glm::vec3(x,y+pivot,z));
    m=glm::rotate(m,float(tilt),glm::vec3(1,0,0));
    m=glm::rotate(m,float(roll),glm::vec3(0,0,1));
    return glm::translate(m,glm::vec3(0,-pivot,0));
}

glm::vec3 Passage::express(double frame) {
    const double z=(1+tokyo::ratio)*(distanceAt(frame)-tokyo::lead);
    return {tokyo::railX,tokyo::deck,float(z)};
}

glm::mat4 Passage::street(const run::Race& race,unsigned gate,double frame) {
    using namespace tokyo;
    const auto& item=gates.at(gate);
    const auto i=run::Race::streets+gate;
    const auto& status=race.now.mark(i);
    const double elapsed=(frame-status.frame)*config::takeSpeed/config::hz;
    const double release=status.result==run::Result::hit ? glm::smoothstep(0.,run::rules::front,elapsed) : 0.;
    const double seconds=(frame-item.frame)/config::hz;
    const double leadIn=1+(frame-item.frame)/item.signal.frames;
    const double fall=glm::smoothstep(0.,brace,leadIn);
    double x=race.lateral(i), y=0, z=distanceAt(frame)-item.metres;
    const double side=std::copysign(1.,x);
    switch(item.hazard) {
    case Hazard::arcade: {
        // The rear lower edge stays on the street. The top moves away
        // from the pair. On landing the case is centred at the cue.
        x+=side*config::link*release;
        auto m=glm::translate(glm::mat4(1),glm::vec3(x,0,z+caseRise/2));
        m=glm::rotate(m,float(-std::numbers::pi/2*fall*fall),glm::vec3(1,0,0));
        return glm::translate(m,glm::vec3(0,0,caseDepth/2));
    }
    case Hazard::vend:
        x+=side*(walk-caseSpan)*(1-fall)+side*config::link*release;
        break;
    case Hazard::crowd:
        x+=side*(crowdSpan*(1-fall)+config::link*release);
        break;
    case Hazard::cans:
        x=std::copysign((tokyo::street+curb)*(1-fall),item.metres<tokyo::lead ? 1. : -1.);
        y=caseDepth*(1-fall)-bandDepth*release;
        break;
    case Hazard::awning: {
        // Pull it out from the left so the express remains visible
        // over the right shoulder while its nose is approaching.
        const auto loose=1-glm::smoothstep(slacken,taut,leadIn);
        x=-walk*loose;
        y=underside+(top-underside)*loose+config::link*release;
        break;
    }
    case Hazard::whisker:
        y=underside+config::link*release;
        break;
    case Hazard::wake:
        // Rise out of the reflection in the wake of the animal.
        y=-bandDepth*(release+1-fall);
        break;
    }
    auto base=glm::translate(glm::mat4(1),glm::vec3(x,y,z));
    if(item.hazard==Hazard::whisker)
        base[3]=glm::vec4(RainBell::pendant(distanceAt(frame),glm::vec3(base[3])),1);
    if(item.hazard==Hazard::crowd)
        return glm::rotate(base,float(-side*std::numbers::pi/2),glm::vec3(0,1,0));
    if(item.hazard==Hazard::awning)
        return glm::rotate(base,float(curb*std::sin(seconds*config::cadence*std::numbers::pi)),glm::vec3(1,0,0));
    return base;
}

namespace {
glm::mat4 pedestrian(const run::Race& race,unsigned gate,unsigned lane,bool foot,double frame) {
    using namespace tokyo;
    const unsigned i=foot ? lane/2 : lane;
    const auto& item=gates.at(gate);
    auto m=Passage::street(race,gate,frame);
    const auto side=std::copysign(1.,m[3].x);
    m[3].x+=float(side*i*crowdSpan);
    m[3].z-=float((i%2)*curb);
    if(!foot) return m;
    const auto sign=lane%2 ? 1. : -1.;
    m=glm::translate(m,glm::vec3(sign*arm/2,hip,0));
    // A short step towards the crossing, then plant both shoes.
    const double approach=1+(frame-item.frame)/item.signal.frames;
    const double u=glm::smoothstep(0.,brace,approach);
    const auto angle=glm::radians(turn)*std::sin(2*std::numbers::pi*u*crowdSpan/step);
    return glm::rotate(m,float(sign*(i%2 ? angle : -angle)),glm::vec3(1,0,0));
}
}

void Passage::place(r::Scene& scene,const run::Race& race,double frame) {
    if (!resident() || !race.journey || race.desert!=three() || race.city!=four() || race.coast!=five() ||
        race.inland!=six() || race.river!=seven() || race.ice!=eight()) throw std::logic_error("Journey missing resident sets");
    const auto metres=distanceAt(frame);
    const bool away=metres>=temple::end && (!race.finale() || metres<flight::flare);
    if (arrived!=away) {
        arrived=!arrived;
        for (auto i:outgoing) scene.nodes[i].visible=!arrived;
    }
    if(seven()) river.place(scene,race,frame);
    if(eight()) shelf.place(scene,race,frame);
    if(skies.ready()) skies.place(scene,race,frame);
    RainBell animal;
    if(four() && metres>=tokyo::start && (!five() || metres<miami::end)) {
        constexpr auto whisker=std::ranges::find(tokyo::gates,tokyo::Hazard::whisker,&tokyo::Gate::hazard)
                              -tokyo::gates.begin();
        static_assert(whisker<tokyo::gates.size());
        animal.swim(metres,street(race,unsigned(whisker),frame));
    }
    const auto eye=grid.split({0,0,-metres});
    const auto turn=float(frame/config::hz*config::cadence*std::numbers::pi/temple::teeth);
    for (auto& chunk:chunks) {
        const auto z=grid.relative(chunk.origin,eye).z;
        for (const auto& part:chunk.parts) {
            auto& node=scene.nodes[part.node];
            const auto desert=sand(part.node);
            const auto urban=city(part.node);
            const auto shore=beach(part.node);
            const auto inland=bush(part.node);
            node.visible=inland ? metres>=australia::start && (!seven() || metres<neva::end) :
                shore ? metres>=miami::start && (!six() || metres<australia::end) :
                urban ? metres>=tokyo::start && (!five() || metres<miami::end) :
                desert ? metres>=sahara::start && (!four() || metres<tokyo::end) :
                metres>=temple::start && (!three() || metres<sahara::end);
            if (!node.visible) continue;
            if (part.part==Part::launch || part.part==Part::trail) {
                node.local=launch(part.number,frame,part.part==Part::trail);
                continue;
            }
            if (part.part==Part::animal) {
                node.local=animal.links[part.number];
                continue;
            }
            if (part.part==Part::mechanism) {
                node.local=inland ? creek(race,part.number,frame) :
                    shore ? gust(race,part.number,frame) : urban ? street(race,part.number,frame) :
                    desert ? crossing(race,part.number,frame) :
                    mechanism(race,part.number,part.lane,frame);
                continue;
            }
            node.local=part.local;
            node.local[3].z+=z;
            if (part.part==Part::pump) {
                // Spin in the yawed plane of this hub, preserving its scale.
                const double a=frame/config::hz*2*std::numbers::pi/australia::turn;
                node.local=glm::rotate(node.local,float(a),glm::vec3(0,0,1));
            }
            if (part.part==Part::gum) {
                const double a=frame/config::hz*config::cadence/australia::beats+
                               (node.local[3].z-metres)/config::chunkMetres;
                node.local=rotate(node.local,float(glm::radians(australia::breeze)*std::sin(2*std::numbers::pi*a)));
            }
            if (part.part==Part::sail) {
                // Follow the broad swell in beachWater. Ignore the
                // short capillary ripples under these longer keels.
                constexpr double wave=2*std::numbers::pi/miami::swell;
                const auto x=node.local[3].x;
                const double along=double(node.local[3].z)-metres;
                const auto phase=wave*(x+miami::kerb*along)+
                                 frame/config::hz*std::sqrt(quay::gravity*wave);
                const auto slope=std::cos(phase)*glm::radians(miami::sway);
                node.local[3].y+=float(miami::kerb*std::sin(phase));
                node.local=glm::rotate(node.local,float(slope*node.local[0].x),glm::vec3(0,0,1));
                node.local=glm::rotate(node.local,float(-slope*node.local[2].x),glm::vec3(1,0,0));
            }
            if (part.part==Part::crown || part.part==Part::flag) {
                // The same front reaches the trees, pennants and moving
                // debris. Stay in course coordinates through a pause.
                const double a=(frame/config::hz*config::cadence/miami::beats-
                                double(node.local[3].z)/miami::length)*2*std::numbers::pi;
                const bool flag=part.part==Part::flag;
                const auto v=glm::radians(flag?miami::flagYaw:miami::sway);
                if(flag) node.local=glm::rotate(node.local,float(v*std::sin(a)),glm::vec3(0,1,0));
                else node.local=rotate(node.local,float(v*(1+std::sin(a))));
            }
            if (part.part==Part::train)
                node.local[3].z+=float(tokyo::ratio*(metres-tokyo::lead));
            if (part.part==Part::person || part.part==Part::shoe)
                node.local=pedestrian(race,part.number,part.lane,part.part==Part::shoe,frame);
            if (part.part==Part::streamer) {
                const double phase=(frame/config::hz*config::cadence-part.local[3].x/config::link)
                    *std::numbers::pi;
                node.local=rotate(node.local,float(sahara::deflection*std::sin(phase)));
            }
            if (part.part==Part::regulator) node.local=rotate(node.local,turn);
            if (part.part==Part::orbit) node.local=rotate(node.local,part.lane ? turn : -turn);
        }
    }
}
} // namespace hmh::world
