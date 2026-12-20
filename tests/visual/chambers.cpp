#include "input/review.hpp"
#include "core/course.hpp"
#include "render/review.hpp"
#include "density.hpp"
#include <iostream>

using namespace hmh;
int main(int argc,char** argv) {
    if (argc!=2) return 1;
    Track track(false);
    Review review(track,argv[1],true,true,density::performance,true);
    auto& scene=track.scene;
    const auto* draws=scene.draws.data();
    const auto prop=review.quay.props.front().node;
    const auto node=std::ranges::find(scene.nodes,"Gate-0",&engine::render::Node::name);
    if (!review.passage.resident() || node==scene.nodes.end()) return 2;
    constexpr float aspect=float(config::width)/config::height;
    {
        using namespace studio::pupil;
        const auto& pupil=review.pupil;
        float low=dark,high=bright;
        for(unsigned t=config::lastFrame+1;t<=temple::finishFrame;++t) {
            const auto now=pupil.at(t);
            if(!(now>=bright && now<=dark &&
                 now-pupil.at(t-1)<=(dark-bright)/(recovery*config::hz)+config::floorLimit)) return 6;
            if(distanceAt(t)<temple::end) continue;
            low=std::min(low,now);
            high=std::max(high,now);
        }
        if(high-low<=config::floorLimit || !std::isfinite(pupil.at(temple::finishFrame))) return 7;
        std::cout<<"Chamber pupil diameter in metres "<<low<<".."<<high<<'\n';
    }
    review.restart(config::seed,false);
    const auto& race=*review.race;
    double next=temple::start;
    while (race.now.finish==run::Finish::live) {
        const auto frame=review.advance(1./config::hz,input::demo(race));
        auto [lane,d]=rig::course(frame);
        if (d<next && race.now.finish==run::Finish::live) continue;
        const auto camera=review.place(frame,{},aspect);
        if (!std::isfinite(glm::length(camera.eye-review.grip)) ||
            !std::isfinite(glm::length(camera.forward)) ||
            draws!=scene.draws.data() || scene.nodes[prop].visible!=(d<temple::end) ||
            !node->visible) return 3;
        next+=config::chunkMetres/2.;
    }
    if (race.now.finish!=run::Finish::won || race.now.next!=race.count()) return 4;
    review.restart(config::seed,true);
    review.place(0,{.right=true},aspect);
    if (!scene.nodes[prop].visible || node->visible || draws!=scene.draws.data()) return 5;
    std::cout<<"Full live pose and first-person camera across all chambers and restart.\n";
}
