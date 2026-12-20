#include "input/review.hpp"
#include "core/course.hpp"
#include "render/review.hpp"
#include "render/gi/erg.hpp"
#include "density.hpp"
#include <iostream>

using namespace hmh;
int main(int argc,char** argv) {
    const bool sand=argc==3 && std::string_view(argv[2])=="--sahara";
    if (argc!=2 && !sand) return 1;
    Track track(false);
    Review review(track,argv[1],true,true,density::performance,true,sand);
    auto& scene=track.scene;
    const auto* draws=scene.draws.data();
    const auto prop=review.quay.props.front().node;
    const auto node=std::ranges::find(scene.nodes,"Gate-0",&engine::render::Node::name);
    if (!review.passage.resident() || node==scene.nodes.end()) return 2;
    const auto palm=std::ranges::find(scene.nodes,"Palm-0",&engine::render::Node::name);
    if(sand!=(palm!=scene.nodes.end())) return 8;
    constexpr float aspect=float(config::width)/config::height;
    {
        using namespace studio::pupil;
        const auto& pupil=review.pupil;
        const auto finish=sand?sahara::finishFrame:temple::finishFrame;
        float low=dark,high=bright;
        for(unsigned t=config::lastFrame+1;t<=finish;++t) {
            const auto now=pupil.at(t);
            if(!(now>=bright && now<=dark &&
                 now-pupil.at(t-1)<=(dark-bright)/(recovery*config::hz)+config::floorLimit)) return 6;
            if(distanceAt(t)<(sand?sahara::end:temple::end)) continue;
            low=std::min(low,now);
            high=std::max(high,now);
        }
        if(high-low<=config::floorLimit || !std::isfinite(pupil.at(finish))) return 7;
        std::cout<<(sand ? "Sahara" : "Chamber")<<" pupil diameter in metres "<<low<<".."<<high<<'\n';
    }
    review.restart(config::seed,false);
    const auto& race=*review.race;
    double next=temple::start;
    while (race.now.finish==run::Finish::live) {
        const auto frame=review.advance(1./config::hz,input::demo(race));
        auto [lane,d]=rig::course(frame);
        if (d<next && race.now.finish==run::Finish::live) continue;
        const auto camera=review.place(frame,{},aspect);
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
            (sand && palm->visible!=(d>=sahara::start))) return 3;
        next+=config::chunkMetres/2.;
    }
    if (race.now.finish!=run::Finish::won || race.now.next!=race.count()) return 4;
    review.restart(config::seed,true);
    review.place(0,{.right=true},aspect);
    if (!scene.nodes[prop].visible || node->visible || (sand && palm->visible) || draws!=scene.draws.data()) return 5;
    std::cout<<"Full live pose and first-person camera across all chambers and restart.\n";
}
