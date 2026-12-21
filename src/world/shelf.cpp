#include "shelf.hpp"
#include "core/course.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <charconv>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace hmh::world {
using namespace polar;
using namespace polar::pose;
namespace r=engine::render;
namespace {
using std::numbers::pi;
constexpr glm::dvec3 x{1,0,0},y{0,1,0},z{0,0,-1};
constexpr double radius=(straight-turn)/glm::radians(bend);
double ease(double u) { return std::clamp(u,0.,1.); }
double smooth(double a,double b,double m) { return glm::smoothstep(a,b,m); }
unsigned number(std::string_view key) {
    unsigned n{};
    const auto endp=key.data()+key.size();
    const auto [p,ec]=std::from_chars(key.data(),endp,n);
    if(ec!=std::errc{} || p!=endp) throw std::runtime_error("Invalid ice mount");
    return n;
}
double recoil(const run::Race& race,unsigned i,double frame) {
    const auto& mark=race.now.mark(run::Race::shelf+i);
    if(mark.result!=run::Result::hit) return 0;
    return config::link*smooth(0.,run::rules::front,(frame-mark.frame)*config::takeSpeed/config::hz);
}
}

ShelfFrame::ShelfFrame(double m) {
    heading=std::clamp(m-turn,0.,straight-turn)/radius;
    centre={0,drop*(smooth(entry,deep,m)-smooth(climb,mouth,m)),-m};
    if(m<=turn) return;
    const double extra=std::max(0.,m-straight);
    centre.x=radius*(std::cos(heading)-1)-extra*std::sin(heading);
    centre.z=-turn-radius*std::sin(heading)-extra*std::cos(heading);
}
glm::dmat4 ShelfFrame::view() const {
    return glm::translate(glm::rotate(glm::dmat4(1),-heading,y),-centre);
}

void IceShelf::prepare(r::Scene& scene,unsigned offset) {
    if(ready()) throw std::logic_error("Blue Passage already loaded");
    std::vector<Mount> result;
    result.reserve(scene.nodes.size());
    std::array<bool,gates.size()> seen{};
    std::array<unsigned,birds.size()> flock{};
    std::array<glm::mat4,birds.size()> roost{};
    std::array<bool,pieces> leaves{};
    for(auto& node:scene.nodes) {
        const std::string_view name=node.name;
        const auto split=name.find('-');
        const auto tag=name.substr(0,split);
        if(node.parent>=0 || split==name.npos) throw std::runtime_error("Unplaced ice root");
        auto& slot=result.emplace_back(Mount{node.local,Part::fixed});
        node.visible=false;
        const auto bind=[&](Part part) {
            const auto key=name.substr(split+1);
            const auto dash=key.find('-');
            slot.part=part;
            slot.id=number(key.substr(0,dash));
            if(dash!=key.npos) slot.member=number(key.substr(dash+1));
        };
        if(tag=="Gate") {
            bind(Part::gate);
            const auto& item=gates.at(slot.id);
            const auto p=ShelfFrame(item.metres).view()*glm::dvec4(node.local[3]);
            if(seen[slot.id] || glm::length(glm::dvec3(p)-x*item.x)>joint)
                throw std::runtime_error("Misplaced ice crossing");
            seen[slot.id]=true;
        } else if(tag=="Fly") bind(Part::flag);
        else if(tag=="Berg" || tag=="Drift") bind(Part::floe);
        else if(tag=="Bird") { bind(Part::bird); roost.at(slot.id)=node.local; }
        else if(tag=="Look") bind(Part::look);
        else if(tag=="WingL") bind(Part::wingL);
        else if(tag=="WingR") bind(Part::wingR);
        else if(tag=="FootL") bind(Part::footL);
        else if(tag=="FootR") bind(Part::footR);
        else if(tag=="Bank") bind(Part::bank);
        else if(tag=="Puff") bind(Part::puff);
        else if(tag=="Snow") bind(Part::snow);
        else if(tag=="Tumble") bind(Part::tumble);
        else if(tag=="Tower") { bind(Part::tower); leaves.at(slot.id)=true; }
        else if(tag=="Splinter") bind(Part::splinter);
        else if(tag=="Punch") bind(Part::punch);
        else if(tag=="Wall") bind(Part::wall);
        else if(tag=="Swash") bind(Part::swash);
        else if(tag=="Lace") bind(Part::lace);
        if(slot.part>=Part::bird && slot.part<=Part::footR)
            flock.at(slot.id)|=1u<<(unsigned(slot.part)-unsigned(Part::bird));
        if(slot.part>=Part::bank && slot.part<=Part::tumble &&
           (gates.at(slot.id).hazard!=Hazard::powder ||
            slot.member>=(slot.part==Part::tumble ? rollers : plumes)))
            throw std::runtime_error("Invalid avalanche group");
    }
    constexpr auto whole=(1u<<(1+unsigned(Part::footR)-unsigned(Part::bird)))-1;
    if(std::ranges::find(seen,false)!=seen.end() || std::ranges::find(leaves,false)!=leaves.end() ||
       !std::ranges::all_of(flock,[](unsigned mask){return mask==whole;}))
        throw std::runtime_error("Incomplete Blue Passage");
    for(auto& slot:result)
        if(slot.part>=Part::look && slot.part<=Part::footR) slot.basis=roost.at(slot.id);
    first=offset;
    mounts=std::move(result);
}

// The bird's authored sole positions are relative to the roost, never
// the rolling torso. Each foot plants for one half of the stride.
glm::dmat4 IceShelf::gentoo(const Mount& a,double m,double seconds) {
    const auto& bird=birds[a.id];
    const double t=bird.walks ? steps*ease((m-cross)/(rest-cross)) : 0.;
    const double pulse=seconds*beat+a.id;
    const double swing=std::sin(pi*t);
    const double stride=step/bird.size;
    const double side=(a.part==Part::footL || a.part==Part::wingL) ? -1. : 1.;
    glm::dmat4 body(a.basis);
    if(a.part==Part::footL || a.part==Part::footR) {
        const double firstStep=side>0 ? 1. : 0.;
        const double k=std::max(0.,std::floor((t-firstStep)/2))*2+firstStep;
        const double from=std::max(0.,k-1);
        const double to=std::min(double(steps),k+1);
        const double reach=(from+(to-from)*smooth(k,k+1,t))*stride;
        const double high=std::max(0.,-side*swing);
        body=glm::translate(body,{side*foot.x,foot.z+high*lift/bird.size,reach-foot.y});
        return glm::rotate(body,-high*roll,x);
    }
    body=glm::translate(body,{0,roll*heave*std::abs(swing),t*stride});
    body=glm::rotate(body,roll*(sway*std::cos(pulse)+swing),z);
    if(a.part==Part::look) {
        body=glm::translate(body,{head.x,head.z,-head.y});
        body=glm::rotate(body,look*std::sin(2*pulse+a.id),y);
        return glm::rotate(body,roll*std::sin(3*pulse),x);
    }
    if(a.part==Part::bird) return body;
    body=glm::translate(body,{side*wings.x,wings.z,-wings.y});
    const auto angle=beat*(wingRest+wingTilt*std::sin(pulse+side)+wingBeat*std::abs(swing));
    return glm::rotate(body,-side*angle,z);
}

bool IceShelf::descent(glm::dmat4& local,const Mount& a,const run::Race& race,double m,double give) {
    const auto& item=gates[a.id];
    const auto d=m-item.metres;
    const auto offset=std::abs(item.x);
    // Both the visual warning and the physical tongue follow the
    // seeded lane. Preserve the handedness of every mesh and normal.
    if(race.lateral(run::Race::shelf+a.id)!=item.x) {
        if(a.part==Part::gate) local[3]-=2*offset*local[0];
        local=glm::rotate(local,pi,y);
    }
    if(a.part==Part::bank) {
        const auto t=smooth(-2*settle,-settle,d);
        if(!t) return false;
        local=glm::scale(glm::translate(local,{(1-t)*width,0,0}),{t,1,t});
        return true;
    }
    const double k=a.member;
    const double lag=(a.part==Part::snow || a.part==Part::puff) ? k*settle/plumes : 0.;
    const double t=ease((d+lead-lag)/(lead-settle));
    if(!t) return false;
    const auto u=t*t*(2-t),h=height*(1-t*t);
    if(a.part==Part::gate) {
        local=glm::translate(local,{(across-offset)*(1-u)+give,h,0});
        local=glm::rotate(local,2*pi*std::round(tumble)*(1-u),z);
        return true;
    }
    const bool chunk=a.part==Part::tumble;
    const double v=chunk ? (k+.5)/rollers : k/(plumes-1);
    const double dx=across*(1-u)+u*(lip+drift*v);
    const double dz=forward*(1-u)+std::sin(k*scatterPeriod)*(chunk?lip:1.);
    const double scale=chunk ? 1-smooth(-settle,-settle/2,d) :
        smooth(0.,fill,t)*(1-smooth(-settle+lag,trail+lag,d));
    if(!scale) return false;
    const auto dy=chunk ? lip*(toss+skip*k)*scale : (lip+fan*4*t*(1-t))*froth+loft*k;
    local=glm::translate(local,{dx,h+dy,-dz});
    local=chunk ? glm::rotate(local,-2*pi*t*(tumble+v),z) : glm::rotate(local,k+t*pi,y);
    local=glm::scale(local,glm::dvec3(scale));
    return true;
}

glm::dmat4 Calving::slab(unsigned leaf,double m,bool chips) {
    const double age=m-impact;
    const double j=double(leaf)-(pieces-1)/2.;
    const double u=ease((m-breakAt-std::abs(j)*delay)/(impact-breakAt));
    const double sink=smooth(0.,rise,age);
    const double level=smooth(rise,cooling,age);
    const double f=chips ? smooth(-crumble,0.,age) : 0.;
    const double angle=pi/2*u*(windUp+(1-windUp)*u*u)+
        (glm::radians(rotation)-pi/2)*sink*(1-level)+std::sin(double(leaf))*split*u/2+split*f;
    const auto dy=slump*(sink-level)+rebound*level+fling*f;
    return glm::rotate(glm::translate(glm::dmat4(1.),{j*split*(2*u+f),-dy,0}),angle,x);
}

bool IceShelf::splash(glm::dmat4& local,const Mount& a,double m) {
    constexpr double wave=crack-impact;
    const auto age=m-impact;
    if(a.part==Part::tower || a.part==Part::splinter) {
        if(a.part==Part::splinter && age>0) return false;
        local*=Calving::slab(a.id,m,a.part==Part::splinter);
    } else if(a.part==Part::swash) {
        if(age<=0 || age>=wave+drain) return false;
        const double life=smooth(0.,rise,age)*(1-smooth(wave,wave+drain,age));
        local=glm::scale(local,{age/wave,life,age/wave});
    } else if(a.part==Part::lace) {
        const auto lateral=(age-wave)/spread;
        if(std::abs(lateral)>=1) return false;
        local=glm::scale(local,{1,1-lateral*lateral,1});
    } else {
        const auto t=age-a.id*slump/jets;
        if(t<=0 || t>=hang) return false;
        const auto fall=(t-rise)/(t<rise ? rise : hang-rise);
        const auto span=funnel+swell*t/hang;
        local=glm::scale(glm::translate(local,{0,-jetBase*fall*fall,0}),{span,1-fall*fall,span});
    }
    return true;
}

void IceShelf::place(r::Scene& scene,const run::Race& race,double frame) const {
    const double m=distanceAt(frame),seconds=frame/config::hz;
    const auto eye=ShelfFrame(m).view();
    for(unsigned i=0;i<mounts.size();++i) {
        auto& n=scene.nodes[first+i];
        n.visible=m>=start && (!race.finale() || m<flight::end);
        if(!n.visible) continue;
        const auto& a=mounts[i];
        glm::dmat4 local(a.basis);
        if(a.part==Part::flag) local=glm::rotate(local,flutter*std::sin(seconds*wind+a.id),y);
        else if(a.part==Part::floe) {
            const auto w=seconds*freq+a.id;
            local[3].y+=bob*std::sin(w);
            local=glm::rotate(local,tilt*std::cos(w),x);
        } else if(a.part>=Part::bird && a.part<=Part::footR) local=gentoo(a,m,seconds);
        else if(a.part==Part::gate) {
            const auto& item=gates[a.id];
            const auto give=recoil(race,a.id,frame);
            if(item.hazard==Hazard::fracture) {
                const auto opening=smooth(impact-slump,impact,m);
                n.visible=opening<1;
                local[3].y-=keel*opening;
            } else if(item.hazard==Hazard::powder) n.visible=descent(local,a,race,m,give);
            else if(item.hazard==Hazard::arch) local[3].y+=give;
            else if(item.x) {
                const auto side=race.lateral(run::Race::shelf+a.id);
                local[3]+=local[0]*(side-item.x+std::copysign(give,side));
            }
        } else if(a.part>=Part::bank && a.part<=Part::tumble) n.visible=descent(local,a,race,m,0.);
        else if(a.part>=Part::tower) n.visible=splash(local,a,m);
        if(n.visible) n.local=glm::mat4(eye*local);
    }
}
} // namespace hmh::world
