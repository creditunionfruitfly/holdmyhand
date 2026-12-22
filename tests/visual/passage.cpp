#include "world/streaming.hpp"
#include "world/bell.hpp"
#include "world/paris.hpp"
#include "render/gi/flood.hpp"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cmath>

using namespace hmh;
namespace {
void require(bool condition) {
    if (!condition) throw std::runtime_error("Bad chamber handoff");
}
void near(double a,double b) { require(std::abs(a-b)<temple::joint); }
double frameAt(double d) {
    return config::hz*(d/config::takeSpeed+config::rampSteps/(2*config::cadence));
}
}

int main(int argc,char** argv) {
    require(argc==2);
    const std::filesystem::path root(argv[1]);
    engine::render::Scene scene;
    quay::Paris paris;
    paris.load(scene,root/"paris.pack");
    const auto homes=scene.nodes.size();
    paris.place(scene,0);
    std::vector<glm::mat4> entry;
    for(const auto& n:scene.nodes) entry.push_back(n.local);
    const glm::vec2 drop(config::chunkMetres,config::link);
    paris.place(scene,0,drop);
    for(std::size_t i=0;i<homes;++i) {
        near(scene.nodes[i].local[3].y,entry[i][3].y-drop.x);
        near(scene.nodes[i].local[3].z,entry[i][3].z-drop.y);
    }
    paris.place(scene,0);
    for(std::size_t i=0;i<homes;++i) require(scene.nodes[i].local==entry[i]);
    world::Passage path;
    const auto first=unsigned(scene.nodes.size());
    const auto maps=scene.textures.size();
    path.prepare(scene,root/"temple.pack");
    auto field=gi::grid::load(root/"paris-light.pack");
    gi::flood::load(field,root/"temple-light.pack");
    require(path.resident() && path.incoming(first) && !path.incoming(first-1));
    const auto slab=std::ranges::find(scene.nodes,"Gate-2",&engine::render::Node::name);
    require(slab!=scene.nodes.end());
    for(const auto& d:scene.draws) {
        const auto& m=scene.materials.at(d.material);
        require(path.incoming(d.node)==m.name.starts_with("Clock "));
        for (int n:{m.albedo,m.normal,m.orm}) {
            if (n<0) continue;
            require(unsigned(n)<scene.textures.size() && (unsigned(n)>=maps)==path.incoming(d.node));
        }
        for (auto i=d.firstIndex;i<d.firstIndex+d.indexCount;++i)
            require(scene.indices.at(i)<scene.vertices.size());
    }
    const auto* vertex=scene.vertices.data();
    const auto* nodes=scene.nodes.data();
    const auto* draws=scene.draws.data();
    for (auto seed:{config::seed,config::seed+1}) {
        run::Race race(seed,true);
        for (double d:{0.,temple::start,temple::start+config::chunkMetres,temple::end,
                       temple::last,0.}) {
            auto frame=d>0 ? frameAt(d)+1 : 0;
            paris.place(scene,frame);
            path.place(scene,race,frame);
            const auto& old=scene.nodes[paris.props.front().node];
            require(old.visible==(d<temple::end) && slab->visible==(d>=temple::start));
            if (slab->visible) near(slab->local[3].z,d+config::takeSpeed/config::hz-temple::gates[2].metres);
            require(scene.vertices.data()==vertex && scene.nodes.data()==nodes && scene.draws.data()==draws);
        }
        for (unsigned i=0;i<temple::gates.size();++i) {
            const auto& g=temple::gates[i];
            const auto cross=path.mechanism(race,i,temple::flights/2-1,g.frame);
            near(cross[3].z,0);
            near(cross[3].x,race.lateral(run::Race::boundary+i));
            switch(g.trap) {
                case temple::Trap::boulder: near(cross[3].y,temple::stoneRadius); break;
                case temple::Trap::blade: near(cross[3].y,temple::swingTop); near(cross[1].y,1); break;
                case temple::Trap::floor: require(cross[3].y < -temple::breakDepth/2); break;
                case temple::Trap::darts: {
                    near(cross[3].y,temple::volleyY);
                    const auto half=config::link/config::takeSpeed/2;
                    const double gravity=quay::gravity;
                    const auto step=half*config::hz;
                    std::array<double,temple::flights> levels{};
                    for(unsigned k=0;k<levels.size();++k) {
                        const double start=g.frame+(double(k)-temple::flights/2)*step;
                        const auto at=[&](double t){return path.mechanism(race,i,k,t)[3];};
                        const auto launch=at(start), middle=at(start+step), end=at(start+2*step);
                        levels[k]=middle.y;
                        near(launch.y-middle.y,gravity*half*half/2);
                        near(launch.y-end.y,2*gravity*half*half);
                        near(launch.x,(i%2 ? 1 : -1)*temple::trackWidth/2);
                        near(middle.x,0);
                        near(end.x,-launch.x);
                    }
                    std::ranges::sort(levels);
                    for(unsigned k=0;k<levels.size();++k)
                        near(levels[k],temple::volleyY+k*run::rules::beamWidth);
                    break;
                }
            }
        }
    }
    const auto second=unsigned(scene.nodes.size());
    const auto nextMap=scene.textures.size();
    path.prepareSand(scene,root/"sahara.pack");
    require(path.three() && path.sand(second) && !path.incoming(second));
    for(const auto& d:scene.draws) {
        const auto& m=scene.materials.at(d.material);
        require(path.sand(d.node)==m.name.starts_with("Salt "));
        for(int n:{m.albedo,m.normal,m.orm})
            if(n>=0) require(unsigned(n)<scene.textures.size() && (unsigned(n)>=nextMap)==path.sand(d.node));
    }
    const auto* drawBuffer=scene.draws.data();
    const auto* vertexBuffer=scene.vertices.data();
    const auto* transforms=scene.nodes.data();
    for(auto seed:{config::seed,config::seed+1}) {
        run::Race race(seed,true,true);
        for(double d:{0.,temple::start,temple::end,sahara::start,sahara::start+config::chunkMetres,
                      sahara::end,sahara::last,0.}) {
            auto frame=d>0 ? frameAt(d)+1 : 0;
            paris.place(scene,frame);
            path.place(scene,race,frame);
            require(scene.nodes[paris.props.front().node].visible==(d<temple::end));
            require(scene.nodes[first].visible==(d>=temple::start && d<sahara::end));
            require(scene.nodes[second].visible==(d>=sahara::start));
            require(transforms==scene.nodes.data() && drawBuffer==scene.draws.data() &&
                    vertexBuffer==scene.vertices.data());
        }
        for(unsigned i=0;i<sahara::gates.size();++i) {
            const auto& g=sahara::gates[i];
            const auto at=path.crossing(race,i,g.frame);
            near(at[3].x,race.lateral(run::Race::dunes+i));
            near(at[3].z,0);
            const auto frame=g.frame+config::hz*run::rules::front/config::takeSpeed;
            race.now.desertMarks[i]={run::Result::hit,g.frame};
            const auto struck=path.crossing(race,i,frame);
            switch(g.hazard) {
                case sahara::Hazard::tumble:
                    near(at[3].y,sahara::stoneRadius);
                    near(std::abs(struck[3].x-at[3].x),config::link);
                    break;
                case sahara::Hazard::squall:
                    near(at[3].y,sahara::clothLow);
                    near(at[1].y,1);
                    near(struck[3].y-at[3].y,config::link);
                    break;
                case sahara::Hazard::silt:
                    near(at[3].y,0);
                    near(struck[3].y,0);
                    break;
            }
        }
    }
    const auto third=unsigned(scene.nodes.size());
    path.prepareCity(scene,root/"tokyo.pack");
    require(path.four() && path.city(third) && !path.sand(third) && !path.city(third-1));
    const auto lookup=[&](std::string name)->const auto&{
        const auto start=scene.nodes.begin()+third;
        const auto it=std::find_if(start,scene.nodes.end(),[&](auto& node){return node.name==name;});
        require(it!=scene.nodes.end());
        return *it;
    };
    const auto& engine=lookup("Train-0");
    const auto& tail=lookup("Train-"+std::to_string(tokyo::cars-1));
    const auto* cityNodes=scene.nodes.data();
    const auto* vertexData=scene.vertices.data();
    for(const auto& d:scene.draws)
        require(path.city(d.node)==scene.materials.at(d.material).name.starts_with("Rain "));
    for(auto seed:{config::seed,config::seed+1}) {
        run::Race race(seed,true,true,true);
        for(double d:{0.,sahara::end,tokyo::start,tokyo::start+config::chunkMetres,
                      tokyo::end,tokyo::last,0.}) {
            path.place(scene,race,frameAt(d)+1);
            require(scene.nodes[second].visible==(d>=sahara::start && d<tokyo::end));
            require(scene.nodes[third].visible==(d>=tokyo::start));
            require(scene.nodes.data()==cityNodes && scene.vertices.data()==vertexData);
        }
        for(unsigned i=0;i<tokyo::gates.size();i++) {
            const auto& g=tokyo::gates[i];
            for(auto offset:{-g.halfDepth-run::rules::front,0.,config::link+g.halfDepth}) {
                const auto frame=frameAt(g.metres+offset);
                path.place(scene,race,frame);
                const auto m=lookup("Gate-"+std::to_string(i)).local;
                near(m[3].x,race.lateral(run::Race::streets+i));
                if(g.hazard==tokyo::Hazard::arcade) {
                    const auto centre=m*glm::vec4(0,tokyo::caseRise/2,0,1);
                    near(centre.y,tokyo::caseDepth/2);
                    near(centre.z,offset);
                    near(m[1].z,-1);
                } else {
                    const bool high=g.hazard==tokyo::Hazard::awning || g.hazard==tokyo::Hazard::whisker;
                    near(m[3].z,offset);
                    near(m[3].y,high ? tokyo::underside : 0);
                }
                if(g.hazard==tokyo::Hazard::crowd) {
                    for(unsigned j=1;j<tokyo::walkers;++j){
                        const auto& body=lookup("March-"+std::to_string(i)+"-"+std::to_string(j));
                        near(std::abs(body.local[3].x),std::abs(m[3].x)+j*tokyo::crowdSpan);
                    }
                }
                const auto source=path.express(frame);
                near(engine.local[3].z,source.z);
                near(engine.local[3].y,tokyo::deck);
                near(engine.local[3].x,tokyo::railX);
                near(engine.local[3].z-tail.local[3].z,tokyo::cars*tokyo::pitch);
                if(g.hazard==tokyo::Hazard::awning && offset==0) near(source.z,0);
            }
        }
    }
    const auto awning=std::ranges::find(tokyo::gates,tokyo::Hazard::awning,&tokyo::Gate::hazard);
    const auto cue=unsigned(awning-tokyo::gates.begin());
    const run::Race sightline(config::seed,true,true,true);
    const auto open=awning->frame-awning->signal.frames*(1-tokyo::slacken);
    const auto cloth=path.street(sightline,cue,open);
    require(cloth[3].x+tokyo::street/2<0 && path.express(open).z<0);
    const auto wake=path.street(sightline,unsigned(tokyo::gates.size()-1),frameAt(tokyo::mark));
    require(wake[3].y < -quay::kegRadius*2);
    // Verify actual streamed transforms on a slow sweep. Both chains
    // must meet the moving bar exactly, even when it yields on a miss.
    run::Race finale(config::seed,true,true,true);
    const auto& head=lookup("Bell-0");
    const auto& bar=lookup("Gate-"+std::to_string(tokyo::gates.size()-2));
    for(const auto& pose:tokyo::poses) {
        path.place(scene,finale,frameAt(pose.at));
        near(head.local[3].x,pose.x);
        near(head.local[3].y,pose.y);
        near(head.local[3].z,-pose.ahead);
    }
    using Bell=world::RainBell;
    for(unsigned miss=0;miss<2;++miss) {
        if(miss) finale.now.streetMarks[tokyo::gates.size()-2]={run::Result::hit,frameAt(tokyo::mark)};
        for(double frame=frameAt(tokyo::start)+1;frame<tokyo::finishFrame;++frame) {
            path.place(scene,finale,frame);
            for(unsigned side=0;side<2;++side) {
                glm::vec4 last{};
                for(unsigned i=0;i<tokyo::rings;i++) {
                    const auto& joint=lookup("Barbel-"+std::to_string(side*tokyo::rings+i));
                    require(joint.visible && glm::determinant(joint.local)>0);
                    if(i) near(glm::length(joint.local[3]-last),0);
                    last=joint.local*glm::vec4(0,1,0,1);
                }
                const auto point=bar.local*glm::vec4((side?1:-1)*tokyo::street/2,tokyo::curb,0,1);
                near(glm::length(last-point),0);
            }
            const auto& fin=lookup("Fin-0");
            near(glm::length(fin.local[3]-head.local*glm::vec4(-Bell::width,0,0,1)),0);
            for(unsigned i=0;i<tokyo::rings;i++)
                near(glm::determinant(lookup("Spine-"+std::to_string(i)).local),1);
        }
    }
    std::cout<<"Fixed scene, "<<scene.nodes.size()<<" nodes. All crossings align.\n";
}
