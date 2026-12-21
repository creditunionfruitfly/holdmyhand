#include "set.hpp"
#include "render/gi/neon.hpp"
#include "core/course.hpp"
#include "run/race.hpp"
#include <engine/animation/import.hpp>
#include <future>
#include <iostream>
#include <thread>

// Trace each crossing from the virtual eye, in a frame attached to
// the first hip. Keep the soft shadow strip in the same moving frame.
namespace {
using namespace hmh;
using namespace gi;
using namespace neon;
using Pixel=std::array<std::uint8_t,4>;
constexpr auto cell=rows/streams;
constexpr auto image=cell-contactRows;
constexpr float pad=spacing+spacing/2;
static_assert(cell*streams==rows && streams==2 && walkFrames==tiles);
using Scene=engine::render::Scene;

float shadow(const Bvh& mesh,vec3 p) {
    float total=0,covered=0;
    constexpr float radius=spacing/2;
    for(const auto& ray:directions()) if(ray.y>0) {
        total+=ray.y;
        const auto hit=mesh.intersect(p,ray,radius);
        if(hit) covered+=ray.y*(1-hit.t/radius);
    }
    return covered/total;
}

Pixel encode(glm::vec4 value) {
    auto c=glm::u8vec4(glm::clamp(value,0.f,1.f)*255.f+.5f);
    return {c.r,c.g,c.b,c.a};
}

Pixel reflect(const Tracer& tracer,vec3 eye,float x,float y) {
    vec3 sum{};
    unsigned coverage=0;
    for(unsigned j=0;j<walkTaps;++j) for(unsigned i=0;i<walkTaps;++i) {
        const float u=(x+(i+.5f)/walkTaps)/cols;
        const float v=(y+(j+.5f)/walkTaps)/image;
        const auto d=glm::normalize(vec3(u*spread-pad,2*spacing*v,0)-eye);
        if(!tracer.surfaces().intersect(eye,d)) continue;
        const auto sample=((unsigned(y)*cols+unsigned(x))*walkTaps*walkTaps+j*walkTaps+i)%transport::paths;
        const auto light=tracer.radiance(eye,d,sample);
        sum+=glm::clamp(light,0.f,1.f);
        ++coverage;
    }
    return encode(glm::vec4(sum,coverage)/float(walkTaps*walkTaps));
}

void pose(Scene& scene,const engine::animation::Actor& actor,engine::animation::Player& player,
          unsigned hip,const tokyo::Gate& gate,unsigned line,unsigned k,std::span<Pixel> pixels) {
    const double duration=actor.rig.clips.front().duration;
    const auto time=k*duration/(walkFrames-1);
    if(!player.seek(time) || !actor.skin(scene,player))
        throw std::runtime_error("Cannot bake crossing");
    const auto at=gate.frame-(1-tokyo::brace)*gate.signal.frames+(time-duration+1)*config::hz;
    const auto shift=-player.joints()[hip][3].z;
    const auto sign=std::copysign(1.f,float(gate.x));
    auto& m=scene.nodes[actor.node].world;
    m[0]={0,0,sign,0};
    m[2]={-1,0,0,0};
    m[3]={-shift,0,0,1};
    vec3 key=sun;
    key.x*=sign;
    const Tracer tracer(bake::geometry(scene,{}),Lighting{key,direct,[sign](vec3 d) {
        const auto side=sign*d.x;
        return sky(d)+std::abs(side)*shopReturn*(side<0 ? shopLeft : shopRight);
    }});
    // Avoid the singular projection when an umbrella reaches the eye.
    // The strip is reprojected from the actual tarmac hit in the shader.
    const auto distance=std::max(2*spacing,float(gate.metres-distanceAt(at)));
    const vec3 eye(-spacing/2-shift,-capture.y,distance);
    const auto tile=line*walkFrames+k;
    const auto origin=tile%columns*cols+tile/columns*width*cell;
    for(unsigned y=0;y<cell;++y) for(unsigned x=0;x<cols;++x) {
        auto& p=pixels[origin+width*y+x];
        if(y<image) p=reflect(tracer,eye,float(x),float(y));
        else {
            const vec3 at((x+.5f)*spread/cols-pad,-transport::offset,
                          ((y-image+.5f)/contactRows-.5f)*spacing);
            p=encode(glm::vec4(0,0,0,shadow(tracer.surfaces(),at)));
        }
    }
}

void cast(std::span<Pixel> pixels,const std::filesystem::path& file,unsigned line,
          const tokyo::Gate& gate,unsigned jobs) {
    std::vector<std::future<void>> tasks;
    for(unsigned j=0;j<jobs;++j)
        tasks.push_back(std::async(std::launch::async,[&,j]{
            Scene stage;
            const auto actor=engine::animation::appendActor(stage,file);
            engine::animation::Player player;
            const auto& rig=actor.rig;
            if(!player.bind(rig) || !player.play(0,false) || rig.clips.size()!=1 ||
               rig.clips.front().name!="Cross "+std::to_string(line))
                throw std::runtime_error("Invalid crossing");
            if(!player.seek(rig.clips.front().duration)) throw std::runtime_error("Missing plant");
            auto hip=unsigned(rig.bones.size());
            for(unsigned i=0;i<rig.bones.size();++i)
                if(rig.bones[i].name.ends_with(".Hip") && std::abs(player.joints()[i][3].z)<tokyo::joint)
                    hip=i;
            if(hip==rig.bones.size()) throw std::runtime_error("Missing first walker");
            for(unsigned k=j;k<walkFrames;k+=jobs)
                pose(stage,actor,player,hip,gate,line,k,pixels);
        }));
    for(auto& task:tasks) task.get();
}
} // namespace

int main(int argc,char** argv) try {
    if(argc!=5) throw std::invalid_argument("Expected red and gold takes, destination and jobs");
    const auto workers=unsigned(std::stoul(argv[4]));
    if(!workers || workers>std::max(1u,std::thread::hardware_concurrency()))
        throw std::invalid_argument("Invalid worker count");
    std::vector<Pixel> pixels(width*lines);
    unsigned line=0;
    for(const auto& gate:tokyo::gates) if(gate.hazard==tokyo::Hazard::crowd) {
        if(line>=streams) throw std::runtime_error("Too many lines");
        cast(pixels,argv[1+line],line,gate,workers);
        ++line;
    }
    if(line!=streams) throw std::runtime_error("Incomplete crossing");
    const std::array<std::uint32_t,4> header{0x31434d48,width,lines,ibl::checksum(std::as_bytes(std::span(pixels)))};
    std::ofstream file(argv[3],std::ios::binary);
    file.write(reinterpret_cast<const char*>(header.data()),sizeof(header));
    file.write(reinterpret_cast<const char*>(pixels.data()),std::streamsize(pixels.size()*sizeof(Pixel)));
    file.close();
    if(!file) throw std::runtime_error("Cannot write crossings");
    std::cout<<line*walkFrames<<" reflected poses and contact strips at "<<width<<" by "<<lines<<'\n';
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
