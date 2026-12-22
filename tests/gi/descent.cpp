#include "render/gi/descent.hpp"
#include "render/gi/boulevard.hpp"
#include <iostream>
#include <source_location>
#include <stdexcept>

using namespace hmh;
namespace {
void check(bool good,std::source_location src=std::source_location::current()) {
    if(!good) throw std::runtime_error("Descent at "+std::to_string(src.line()));
}
void district() {
    namespace town=gi::arc::town;
    engine::render::Scene street;
    town::Builder city{street};
    city.build();
    check(!street.indices.empty() && street.indices.size()%3==0);
    check(city.low.y==0 && city.high.y>=town::cornice && city.high.z>=0);
    check(city.low.z<-town::distance && city.high.x>town::spire().x);
    std::array<int,town::Builder::stream+1> counts{};
    for(const auto& v:street.vertices) {
        check(glm::all(glm::greaterThanEqual(v.position,city.low)));
        check(glm::all(glm::lessThanEqual(v.position,city.high)));
        check(glm::length(v.normal)>0 && std::isfinite(glm::length(v.tangent)));
        check(glm::all(glm::greaterThanEqual(v.color,glm::vec4(0))));
        ++counts.at(unsigned(v.tangent.w));
    }
    for(unsigned i=town::Builder::solid;i<counts.size();++i) check(counts[i]>0);
    for(std::size_t k=0;k<street.indices.size();k+=3) {
        const auto p=[&](unsigned i) {return street.vertices.at(street.indices[k+i]).position;};
        check(glm::length(glm::cross(p(1)-p(0),p(2)-p(0)))>0);
    }
    std::cout<<"On the Seine · "<<street.vertices.size()<<" vertices · "
             <<street.indices.size()/3<<" triangles\n";
}
}

int main(int argc,char** argv) {
    check(argc==2);
    district();
    using namespace gi::arc;
    r::Scene scene;
    const auto id=bind(scene,std::filesystem::path(argv[1])/"flight-sky.pack");
    check(!scene.nodes.at(id).visible && scene.draws.size()==1 && scene.textures.size()==3);
    const auto& d=scene.draws.front();
    check(glm::length(d.maximum)<quay::farPlane && d.maximum==-d.minimum);
    const auto& m=scene.materials.at(d.material);
    check(m.albedo==0 && m.normal==1 && m.orm==2 && m.doubleSided);
    for(const auto& t:scene.textures) {
        check(t.width==extent && t.height==extent && t.levels==levels);
        check(t.bytes.size()==bytes && t.bytes.back()>0 && t.bytes.back()<255);
    }
    const auto lift=approach(flight::flare);
    check(lift.x==landing && lift.y==runIn);
    check(approach(flight::acting::plant)==glm::vec2(0));
    check(Light(flight::start).radiance==gi::frost::direct);
    check(Light(flight::orbit).space==1 && Light(flight::entry).heat==1);
    check(Light(flight::clouds).space==0);
    check(Light(flight::acting::plant).radiance==gi::day::direct);
    auto prior=Light(flight::start);
    auto pos=lift;
    float step{};
    for(double course=flight::start;course<flight::last;course+=config::takeSpeed/config::hz) {
        const auto camera=approach(course);
        const Light now(course);
        check(camera.x<=pos.x && camera.y<=pos.y && camera.x>=0);
        check(std::isfinite(glm::length(now.direction)) && glm::dot(prior.direction,now.direction)>0);
        check(now.air>=0 && now.space<=now.air && now.land+now.air<=1);
        step=std::max(step,glm::distance(now.direction,prior.direction));
        prior=now;
        pos=camera;
    }
    std::cout<<"Atmosphere · "<<levels<<" levels, peak directional step "<<step<<"\n";
}
