#include "world/streaming.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <iostream>
#include <source_location>
#include <stdexcept>

using namespace hmh;
using namespace polar;
namespace {
void check(bool ok,std::source_location at=std::source_location::current()) {
    if(!ok) throw std::runtime_error("Blue Passage at "+std::to_string(at.line()));
}
void near(double actual,double expected,std::source_location at=std::source_location::current()) {
    if(std::abs(actual-expected)>=joint)
        std::cerr<<"Blue Passage "<<at.line()<<" got "<<actual<<" expected "<<expected<<"\n";
    check(std::abs(actual-expected)<joint,at);
}
double at(double m) {
    return config::hz*(m/config::takeSpeed+config::rampSteps/(2*config::cadence));
}
}

int main(int argc,char** argv) {
    check(argc==2);
    const std::filesystem::path dir(argv[1]);
    engine::render::Scene scene;
    // The original quay is dormant in the middle and comes back, with its
    // original draw IDs, underneath the last flight.
    scene.nodes.push_back({"Quay"});
    world::Passage course;
    course.prepare(scene,dir/"temple.pack");
    course.prepareSand(scene,dir/"sahara.pack");
    course.prepareCity(scene,dir/"tokyo.pack");
    course.prepareBeach(scene,dir/"miami.pack");
    course.prepareCreek(scene,dir/"australia.pack");
    const auto first=unsigned(scene.nodes.size());
    course.prepareNeva(scene,dir/"neva.pack");
    const auto cut=unsigned(scene.nodes.size());
    course.prepareIce(scene,dir/"polar.pack");
    check(course.eight() && course.onNeva(first) && !course.onNeva(cut));
    check(!course.onIce(cut-1) && course.onIce(cut) && !course.onIce(unsigned(scene.nodes.size())));
    for(const auto& draw:scene.draws)
        check(course.onIce(draw.node)==scene.materials.at(draw.material).name.starts_with("Polar "));
    const auto* storage=scene.nodes.data();
    const auto* draws=scene.draws.data();
    const auto find=[&](std::string key)->const auto& {
        const auto it=std::ranges::find(scene.nodes.begin()+cut,scene.nodes.end(),key,&engine::render::Node::name);
        check(it!=scene.nodes.end());
        return *it;
    };
    const auto river=[&] {return std::any_of(scene.nodes.begin()+first,scene.nodes.begin()+cut,
        [](auto& node){return node.visible;});};
    bool reversed{},same{};
    for(unsigned n=0;n<gates.size();++n) {
        run::Race race(config::seed+n,run::Route::polar);
        const auto place=[&](double m){course.place(scene,race,at(m));};
        for(double m:{start-joint,start+joint,end-joint,end+joint,deep,last,start-joint}) {
            place(m);
            check(river()==(m<end));
            check(find("Fjord-0").visible==(m>=start));
        }
        for(unsigned i=0;i<gates.size();++i) {
            const auto& item=gates[i];
            const auto& gate=find("Gate-"+std::to_string(i));
            const auto side=race.lateral(run::Race::shelf+i);
            place(item.metres);
            if(item.hazard==Hazard::fracture) {
                check(!gate.visible && find("Lace-0").visible);
                continue;
            }
            check(gate.visible);
            near(gate.local[3].x,side);
            near(gate.local[3].y,0);
            near(gate.local[3].z,0);
            if(item.hazard!=Hazard::powder) continue;
            reversed|=side!=item.x;
            same|=side==item.x;
            const auto& bank=find("Bank-"+std::to_string(i));
            const auto& puff=find("Puff-"+std::to_string(i)+"-0");
            const auto& grit=find("Tumble-"+std::to_string(i)+"-0");
            check(!grit.visible && bank.visible && puff.visible && bank.local[0].x*side>0);
            place(item.metres-pose::lead-joint);
            check(!grit.visible && !gate.visible && !bank.visible && !puff.visible);
            const double stop=item.metres-(pose::lead+pose::settle)/2;
            place(stop);
            check(grit.visible && puff.visible && gate.visible);
            check(puff.local[3].x*side>0 && gate.local[3].x*side>0);
            const auto before=puff.local;
            place(stop);
            check(before==puff.local);
            place(last);
            check(!puff.visible);
            place(stop);
            check(before==puff.local);
        }
    }
    check(reversed && same);
    near(world::ShelfFrame(entry).centre.y,0);
    near(world::ShelfFrame((deep+climb)/2).centre.y,drop);
    near(world::ShelfFrame(mouth).centre.y,0);
    near(world::ShelfFrame(straight).heading,glm::radians(bend));
    // Both sides of either tangent have constant travel per step.
    for(double m=turn-1;m<=straight+1;++m)
        near(glm::distance(world::ShelfFrame(m).centre,world::ShelfFrame(m+1).centre),1.);
    run::Race race(config::seed,run::Route::polar);
    const auto place=[&](double m){course.place(scene,race,at(m));};
    const auto point=[&](const auto& node,double m){
        return glm::dvec3(glm::inverse(world::ShelfFrame(m).view())*glm::dvec4(node.local[3]));
    };
    const double step=(pose::rest-pose::cross)/pose::steps;
    for(unsigned i=0;i<pose::birds.size();++i) {
        const auto id=std::to_string(i);
        const auto& bird=find("Bird-"+id);
        const auto& foot=find("FootR-"+id);
        place(pose::cross);
        const auto a=point(bird,pose::cross);
        const auto b=point(foot,pose::cross);
        place(pose::cross+step);
        near(glm::distance(b,point(foot,pose::cross+step)),0);
        place(pose::rest);
        near(glm::distance(a,point(bird,pose::rest)),pose::birds[i].walks?pose::step*pose::steps:0);
    }
    const auto& spray=find("Punch-0");
    const auto& slab=find("Tower-"+std::to_string(pose::pieces/2));
    place(breakAt);
    check(!spray.visible && slab.visible && find("Gate-"+std::to_string(gates.size()-1)).visible);
    near(slab.local[1].y,1);
    place(impact-joint);
    near(slab.local[1].y,world::Calving::slab(pose::pieces/2,impact-joint)[1].y);
    place(impact+pose::rise);
    check(spray.visible && find("Swash-0").visible && !find("Splinter-0").visible);
    const auto peak=spray.local;
    place(last);
    check(!spray.visible && !find("Swash-0").visible && !find("Lace-0").visible);
    place(impact+pose::rise);
    check(peak==spray.local && scene.nodes.data()==storage && scene.draws.data()==draws);
    const run::Race journey(config::seed,run::Route::returnDive);
    course.place(scene,journey,at(flight::start));
    check(!scene.nodes.front().visible && slab.visible);
    course.place(scene,journey,at(flight::orbit));
    check(!scene.nodes.front().visible && !slab.visible);
    course.place(scene,journey,at(flight::acting::brake));
    check(scene.nodes.front().visible && !slab.visible);
    course.place(scene,journey,0);
    check(scene.nodes.front().visible && !slab.visible);
    place(impact+pose::rise);
    check(!scene.nodes.front().visible && peak==spray.local && spray.visible);
    std::cout<<"Blue Passage · mirrored powder, tangent, planted strides, calving and rewind verified\n";
}
