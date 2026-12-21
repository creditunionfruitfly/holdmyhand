// Give Blender the same gates and Rain Bell poses as a clean run. The
// renderer normally moves scenery relative to the camera. Recover the
// district's original metre marks before writing the matrices.
#include "world/bell.hpp"
#include "world/streaming.hpp"
#include "core/course.hpp"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>

using namespace hmh;
using world::Passage;
using world::RainBell;

int main(int argc,char** argv) try {
    if(argc!=2) throw std::invalid_argument("Expected output file");
    const run::Race race(config::seed,run::Route::miami);
    unsigned first=0;
    while(distanceAt(first)<tokyo::start) ++first;
    std::ofstream file(argv[1]);
    file<<std::setprecision(std::numeric_limits<double>::max_digits10);
    static_assert(std::ranges::count(tokyo::gates,tokyo::Hazard::whisker,&tokyo::Gate::hazard)==1);
    file<<config::hz<<" "<<first<<"\n";
    for(const auto& gate:tokyo::gates) {
        if(gate.hazard!=tokyo::Hazard::crowd) continue;
        file<<gate.frame-(1-tokyo::brace)*gate.signal.frames<<" ";
    }
    file<<"\n";
    for(unsigned j=0;j<tokyo::gates.size();++j) file<<"Gate-"<<j<<" ";
    for(unsigned j=0;j<std::size(RainBell::names);++j)
        for(unsigned k=0;k<RainBell::counts[j];++k) file<<RainBell::names[j]<<k<<" ";
    file<<"\n";
    for(unsigned tick=first;distanceAt(tick)<=miami::end;++tick) {
        const auto metres=distanceAt(tick);
        const auto train=Passage::express(tick);
        file<<metres<<" "<<(metres-train.z-tokyo::lead);
        const auto write=[&](glm::mat4 m){
            m[3].z-=float(metres);
            for(int col=0;col<4;++col) for(int row=0;row<3;++row) {
                if(!std::isfinite(m[col][row])) throw std::runtime_error("Invalid studio transform");
                file<<" "<<m[col][row];
            }
        };
        RainBell bell{};
        for(unsigned j=0;j<tokyo::gates.size();++j) {
            const auto& gate=tokyo::gates[j];
            auto pose=Passage::street(race,j,tick);
            if(gate.hazard==tokyo::Hazard::whisker) bell.swim(metres,pose);
            // The animated clips include the approach along the street.
            if(gate.hazard==tokyo::Hazard::crowd) pose[3].x=float(gate.x);
            write(pose);
        }
        for(const auto& link:bell.links) write(link);
        file<<"\n";
    }
    file.close();
    if(!file) throw std::runtime_error("Cannot write street motion");
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
