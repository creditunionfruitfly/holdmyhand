#include "river.hpp"
#include "core/course.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <charconv>
#include <cmath>
#include <stdexcept>

namespace hmh::world {
using namespace neva;
namespace r=engine::render;
namespace {
constexpr glm::dvec3 x{1,0,0},y{0,1,0},z{0,0,1};
constexpr double angle=glm::radians(bend);
constexpr double radius=(straight-landing)/angle;
constexpr auto find(Hazard type) {
    return std::ranges::find(gates,type,&Gate::hazard)-gates.begin();
}
constexpr double contact=gates[find(Hazard::ball)].metres;
constexpr double splash=road/2+wing+ball;

double smooth(double a,double b,double v) { return glm::smoothstep(a,b,v); }
double arc(double t) { return std::max(0.,4*t*(1-t)); }
double spindle(double m) {
    return smooth(impact,crest,m)*(1-smooth(crest,crest+release,m));
}

// The eye is never attached to an individual cassette. Both ends of
// every deck and the two adjacent rails sample the same displacement.
double gap(double s) {
    const auto p=PierFrame(s).centre;
    return std::hypot(p.x-hitX,p.z+hitY);
}

double recoil(const run::Race& race,unsigned i,double frame) {
    const auto& mark=race.now.mark(run::Race::pier+i);
    if(mark.result!=run::Result::hit) return 0;
    return smooth(0.,run::rules::front,(frame-mark.frame)*config::takeSpeed/config::hz);
}

// Roll off the plinth, fall under gravity, then lose energy in two
// short skips. The centre reaches the jump line on its authored tick.
double flight() { return config::takeSpeed*std::sqrt(2*ledge/quay::gravity); }
double marble(glm::dmat4& local,double d) {
    const double fall=flight();
    const double travel=std::max(0.,fall+toss+d);
    const double u=std::min(1.,travel/fall);
    const double hop=d < -skip ? arc((d+toss)/(toss-skip)) : arc((d+skip)/skip);
    const double lateral=seat*travel/(fall+toss);
    const double sink=std::max(0.,lateral-road/2-wing);
    local[3].x-=lateral;
    local[3].y+=-ledge*u*u+ball*hop-sink*sink/ball;
    local=glm::rotate(local,lateral/ball,z);
    return lateral;
}

bool gate(glm::dmat4& local,const run::Race& race,unsigned index,double frame,double m,double wave,bool camera) {
    const auto& item=gates.at(index);
    const double d=m-item.metres;
    const double give=recoil(race,index,frame);
    double u=race.lateral(run::Race::pier+index);
    if(u) u+=std::copysign(config::link*give,u);
    local[3]+=local[0]*(u-item.x);
    switch(item.hazard) {
    case Hazard::tripod:
        if(!camera) {
            const double f=1-(1-smooth(-opening,-config::link,d))*(1-tripodDepth/tripodSpan);
            local=glm::scale(local,{f,1.,f});
        }
        break;
    case Hazard::ball: return marble(local,d)<splash+ball;
    case Hazard::banner:
    case Hazard::canopy: local[3].y+=give*config::link; break;
    case Hazard::hawser: local[3].y-=give*bandDepth; break;
    case Hazard::hinge:
        local[3].y+=wave-sole*(1-spindle(m))-give*bandDepth;
        break;
    default: break;
    }
    return true;
}
}

double Copper::releaseAt() { return contact-flight()-toss; }
double Copper::splashAt() { return contact+(splash/seat-1)*(flight()+toss); }
glm::dvec3 Copper::point(double m) {
    if(m>=splashAt()) return {-splash,water,-contact};
    glm::dmat4 local(1.);
    local[3]={seat,PierFrame(contact).centre.y+ledge+ball,-contact,1.};
    marble(local,m-contact);
    return local[3];
}

PierFrame::PierFrame(double m) {
    heading=std::clamp(m-landing,0.,straight-landing)/radius;
    centre={0,drop*smooth(steps,landing,m),-m};
    if(m<=landing) return;
    const double extra=std::max(0.,m-straight);
    centre.x=radius*(std::cos(heading)-1)-extra*std::sin(heading);
    centre.z=-landing-radius*std::sin(heading)-extra*std::cos(heading);
}
glm::dmat4 PierFrame::view() const {
    return glm::translate(glm::rotate(glm::dmat4(1),-heading,y),-centre);
}

void River::prepare(r::Scene& set,unsigned offset) {
    if(ready()) throw std::logic_error("White Night already loaded");
    std::vector<Mount> result;
    result.reserve(set.nodes.size());
    std::array<unsigned,gates.size()> seen{};
    unsigned rocks{},leaves{},crowd{},launches{};
    for(auto& node:set.nodes) {
        const std::string_view name=node.name;
        const auto split=name.find('-');
        const auto tag=name.substr(0,split);
        if(node.parent>=0 || split==name.npos || !(node.local[3].z<=0 && -node.local[3].z<=scenery))
            throw std::runtime_error("Unplaced river root");
        auto& slot=result.emplace_back(Mount{node.local,Part::fixed,0});
        auto bind=[&](Part part) {
            slot.part=part;
            const auto tail=name.substr(split+1);
            const auto end=tail.data()+tail.size();
            const auto [p,ec]=std::from_chars(tail.data(),end,slot.id);
            if(ec!=std::errc{} || (p!=end && *p!='-')) throw std::runtime_error("Invalid river key");
        };
        if(tag=="Gate") {
            bind(Part::gate);
            const auto& item=gates.at(slot.id);
            const auto target=PierFrame(item.metres).view()*glm::dvec4(node.local[3]);
            const double u=item.hazard==Hazard::ball?seat:item.x;
            if(++seen.at(slot.id)!=1 || std::abs(target.x-u)>joint || std::abs(target.z)>joint)
                throw std::runtime_error("Misplaced river gate");
        } else if(tag=="Camera") bind(Part::camera);
        else if(tag=="Paw" && name=="Paw-1") bind(Part::paw);
        else if(tag=="Dimple") bind(Part::dimple);
        else if(tag=="Leaf") {bind(Part::leaf);++leaves;}
        else if(tag=="Launch") {bind(Part::hull);++launches;}
        else if(tag=="Glance") {bind(Part::face);++crowd;}
        else if(tag=="Phone") bind(Part::hands);
        else if(tag=="Tree") bind(Part::tree);
        else if(tag=="Asteroid") {bind(Part::stone);++rocks;}
        else if(tag=="Tail") bind(Part::tail);
        else if(tag=="Burst") bind(Part::spray);
        else if(tag=="Jet") bind(Part::jet);
        else if(tag=="Wash") bind(Part::wash);
        else if(tag=="Spray") bind(Part::spraySide);
        else if(tag=="Comb") bind(Part::comb);
        else if(tag=="Deck") bind(Part::deck);
        else if(tag=="Rail") bind(Part::rail);
        else if(tag=="Catenary") bind(Part::rope);
        node.visible=false;
    }
    if(rocks!=1 || leaves!=2 || launches!=boats || crowd!=viewers || std::ranges::find(seen,0u)!=seen.end())
        throw std::runtime_error("Incomplete White Night");
    first=offset;
    mounts=std::move(result);
}

void River::place(r::Scene& scene,const run::Race& race,double frame) const {
    const double m=distanceAt(frame), age=m-impact;
    const auto eye=PierFrame(m).view();
    const double seconds=frame/config::hz;
    const double scale=(m-impact)/(crest-impact);
    const auto ring=gap(crest)*scale;
    const auto riseAt=[&](double s){return buoy*(1-smooth(0.,spread,std::abs(gap(s)-ring)));};
    const auto pull=spindle(m),hinge=riseAt(crest);
    const auto turn=glm::radians(lift)*smooth(start,last,m);
    const double jump=m-contact;
    for(unsigned k=0;k<mounts.size();++k) {
        auto& node=scene.nodes[first+k];
        node.visible=m>=start && (!race.ice || m<polar::end);
        if(!node.visible) continue;
        const auto& part=mounts[k];
        auto local=glm::dmat4(part.basis);
        const double id=part.id;
        switch(part.part) {
        case Part::fixed: break;
        case Part::gate:
        case Part::camera:
            node.visible=gate(local,race,unsigned(part.id),frame,m,hinge,part.part==Part::camera);
            break;
        case Part::leaf: local=glm::rotate(local,turn,z); break;
        case Part::hull: {
            const auto wave=seconds*phase+id;
            local[3].y+=bob*std::sin(wave);
            local=glm::rotate(local,heel*std::cos(wave),z);
            break;
        }
        case Part::tree: local=glm::rotate(local,heel*std::sin(phase*seconds+id)/2,z); break;
        case Part::face:
            local=glm::rotate(local,glance*std::sin(phase*seconds+id),y);
            break;
        case Part::hands:
            local=glm::rotate(local,raise*(1+std::cos(phase*seconds+id))/2,x);
            break;
        case Part::paw: {
            const double lever=local[3].x-seat;
            local=glm::rotate(local,-std::atan(paw/lever)*smooth(-wind,-opening,jump),z);
            break;
        }
        case Part::dimple: {
            const auto t=(m-Copper::splashAt())/toss;
            node.visible=t>0 && t<1;
            if(node.visible) local=glm::scale(local,{1+t,arc(t),1+t});
            break;
        }
        case Part::stone:
        case Part::tail: {
            node.visible=m>streak && age<sink;
            if(!node.visible) break;
            const auto f=-age/(impact-streak);
            local[3]+=glm::dvec4(dx,dz,-dy,0)*f;
            const auto splash=smooth(0.,sink,age);
            local[3].y-=rock*2*splash;
            const auto size=smooth(streak,streak+heat,m)*(1-splash);
            local=glm::scale(local,glm::dvec3(size));
            if(part.part==Part::stone)
                local=glm::rotate(local,(1-f)*spin,glm::normalize(glm::dvec3(dx,dz,-dy)));
            break;
        }
        case Part::jet:
        case Part::spray: {
            const double delay=id*heat/plumes;
            const double t=age-delay;
            const bool droplets=part.part==Part::jet;
            const double length=hang-delay-(droplets?0.:heat);
            node.visible=t>0 && t<length;
            if(!node.visible) break;
            const double u=t/length;
            const double width=collar/(collar+rock)*(1+u);
            const double h=t<rise ? 1-std::pow(1-t/rise,2) :
                1-std::pow((t-rise)/(length-rise),2);
            local=glm::scale(local,{width,h,width});
            local[3].y-=rock*(1-smooth(0.,heat,t)+smooth(length-heat,length,t));
            break;
        }
        case Part::wash:
            node.visible=age>0 && age<travel;
            if(node.visible) {
                const auto h=smooth(0.,rise,age)*(1-smooth(crest-impact,travel,age));
                local=glm::scale(local,{scale,h,scale});
            }
            break;
        case Part::spraySide: {
            const double t=(m-crest)/spill;
            node.visible=std::abs(t)<1;
            if(node.visible) local=glm::scale(local,{1.,1-t*t,1.});
            break;
        }
        case Part::comb: {
            const auto lift=sole*pull-recoil(race,unsigned(find(Hazard::hinge)),frame)*bandDepth;
            local[3].y+=hinge-sole+lift;
            local=glm::rotate(local,-id*std::atan2(lift,bandDepth/2),x);
            break;
        }
        case Part::deck:
        case Part::rope:
        case Part::rail: {
            if(age<=0 || age>=travel || id<straight) break;
            const double a=riseAt(id),b=riseAt(id+raft);
            if(part.part==Part::deck) {
                local[3].y+=(a+b)/2;
                local=glm::rotate(local,std::atan2(b-a,raft),x);
            } else {
                local[3].y+=a;
                if(part.part==Part::rope) {
                    const glm::dvec4 axis(-std::sin(angle),0,-std::cos(angle),0);
                    for(unsigned i=0;i<3;++i) local[i].y+=(b-a)*axis[i]/raft;
                }
            }
            break;
        }
        }
        if(node.visible) node.local=glm::mat4(eye*local);
    }
}
} // namespace hmh::world
