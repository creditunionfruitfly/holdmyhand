// Top-down integration of a wraparound volume. Store the coefficients,
// not a sky photograph. The player can change the colour of the incident
// sun and of the diffuse return independently at each altitude.
#include "core/simulation.hpp"
#include "skyfall.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <barrier>
#include <cmath>
#include <fstream>
#include <iostream>
#include <thread>
#include <vector>

namespace {
using namespace hmh::skyfall;
using byte=unsigned char;
constexpr auto area=side*side;
constexpr unsigned mask=side-1;
constexpr float byteMax=255;
constexpr byte pack(float v) { return byte(std::clamp(v,0.f,1.f)*byteMax+.5f); }
constexpr float unpack(byte v) { return v/byteMax; }
constexpr float mix(float a,float b,float f) { return a+(b-a)*f; }
constexpr float ease(float u) { return u*u*(3-2*u); }
constexpr float spread(float x) { return ease(std::clamp(x,0.f,1.f)); }

struct Lattice {
    unsigned n{},depth{};
    std::vector<float> value;
    void seed(unsigned frequency,hmh::Sfc32& rng) {
        n=frequency;
        depth=std::max(1u,n*height/side);
        value.resize((depth+1)*n*n);
        for (auto& v:value) v=float(rng.next())/float(UINT32_MAX);
    }
    float drops(float x,float y,float z) const {
        x*=n; y*=n; z*=depth;
        const auto u=unsigned(x),v=unsigned(y),w=std::min(depth-1,unsigned(z));
        float best=1;
        for (unsigned dz=0;dz<2;++dz) for(unsigned dy=0;dy<2;++dy) for(unsigned dx=0;dx<2;++dx) {
            const auto pos=[&](unsigned sx,unsigned sy) {
                const auto sample=value[((w+dz)*n+((v+dy+sy)&(n-1)))*n+((u+dx+sx)&(n-1))];
                return (sample-fold)*roughness;
            };
            const float rx=x-(u+dx)-pos(0,0), ry=y-(v+dy)-pos(n/2,0), rz=z-(w+dz)-pos(0,n/2);
            best=std::min(best,rx*rx+ry*ry+rz*rz);
        }
        return std::sqrt(best);
    }
    float sample(float x,float y,float z) const {
        x*=n; y*=n; z*=depth;
        const auto u=unsigned(x),v=unsigned(y),w=std::min(depth-1,unsigned(z));
        const auto a=ease(x-u),b=ease(y-v),c=ease(z-w);
        const auto row=[&](unsigned j,unsigned k) {
            const auto* line=value.data()+(k*n+(j&(n-1)))*n;
            return mix(line[u&(n-1)],line[(u+1)&(n-1)],a);
        };
        const auto plane=[&](unsigned k) {
            return mix(row(v,k),row(v+1,k),b);
        };
        return mix(plane(w),plane(w+1),c);
    }
};

struct Volume {
    std::array<Lattice,layers> noise;
    std::vector<byte> density,direct,back;
    std::vector<float> sun,sky;
    struct Ray { float trans{1},beam{},diffuse{},moment{}; };
    std::vector<Ray> projection;
    Volume() : density(area*height),direct(area*height),back(area*height),
               sun(area*2,1),sky(area*2,1),projection(area) {
        hmh::Sfc32 stream(hmh::config::seed);
        for (unsigned i=0;i<layers;++i) noise[i].seed(cells<<i,stream);
    }
    struct Column { float u,v; };
    std::vector<Column> warp;
    void flowField() {
        warp.resize(area);
        for (unsigned y=0;y<side;++y) for (unsigned x=0;x<side;++x) {
            const float u=(x+.5f)/side, v=(y+.5f)/side;
            const auto flow=[&](float phase) {
                float w=0;
                for (unsigned i=2;i<layers;++i)
                    w+=(noise[i].sample(u,v,phase)-fold)*erosion/noise[i].n;
                return w;
            };
            warp[y*side+x]={u+1+flow(0),v+1+flow(1)};
        }
    }
    float mass(float u,float v,float z) const {
        const auto front=noise[0].sample(u,v,fold);
        const auto hill=noise[1].sample(u,v,z);
        const auto shelter=noise[2].sample(u,v,z);
        const auto air=mix(mix(front,hill,roughness),shelter,fold);
        // Vertical towers taper toward their cap. Curled flanks are
        // assembled from ridged noise with an octave of overhang.
        const auto lower=hmh::skyfall::floor+soft*(1-shelter);
        if(z<lower-soft || air<coverage-erosion) return 0;
        const auto lift=spread((z-lower)/soft);
        const auto roll=std::max(0.f,(z-lower)/(1-lower));
        const auto dry=air-coverage+erosion*(shelter-fold)-roll*roll*crown;
        if (dry< -erosion) return 0;
        // Lobes come in two sizes. Warping breaks up the axis-aligned
        // gradients of the front without leaving a seam in the periodic tile.
        const auto towers=mix(noise[4].drops(u,v,z),noise[5].drops(u,v,z),fold);
        const auto knots=mix(noise[6].drops(u,v,z),noise[7].drops(u,v,z),fold);
        const auto lobes=mix(towers,knots,ambient);
        float total=0,weight=1,order=0;
        for (unsigned k=3;k<layers;++k) {
            total+=weight*noise[k].sample(u,v,z);
            order+=weight;
            weight*=roughness;
        }
        const auto curls=(total/order-fold)+(fold-lobes);
        const auto pressure=dry+erosion*curls+soft;
        return lift*spread(pressure/(soft*2));
    }
    void cloud(unsigned z) {
        const auto w=(z+.5f)/height;
        for (unsigned y=0;y<side;++y)
            for (unsigned x=0;x<side;++x) {
                const auto p=warp[y*side+x];
                auto d=mass(p.u,p.v,w);
                density[z*area+y*side+x]=pack(d);
            }
    }
    // Semi-Lagrangian transport from the preceding plane. The direct
    // field follows the oblique light rays, and the hemispherical field
    // gathers from the four sides and the centre of the upward cone.
    void integrate(unsigned group) {
        std::barrier sync(workers);
        std::vector<std::jthread> pool;
        const auto step=extinction/height;
        const auto dx=1/sunRise, dy=sunTurn/sunRise;
        const auto forwardStep=step*std::sqrt(1+dx*dx+dy*dy);
        const auto rowX=unsigned(dx),rowY=unsigned(dy);
        for(unsigned t=0;t<workers;++t) pool.emplace_back([&,t]{
            for (unsigned k=0;k<height;++k) {
                const unsigned z=group==1 ? k : height-1-k;
                const auto past=area*(k%2),next=area*((k+1)%2);
                for (unsigned y=side*t/workers;y<side*(t+1)/workers;++y) {
                    const auto yp=((y+1)&mask)*side,yn=((y-1)&mask)*side;
                    for(unsigned x=0;x<side;++x) {
                        const auto i=y*side+x;
                        const auto j=z*area+i;
                        const auto d=unpack(density[j]);
                        const auto left=y*side+((x-1)&mask),right=y*side+((x+1)&mask);
                        const auto sideLight=(sky[past+left]+sky[past+right]+sky[past+yp+x]+sky[past+yn+x])*ambient;
                        const auto indirect=mix(sky[past+i],sideLight,fold);
                        const float pass=std::exp(-step*d);
                        if (!group) {
                            const auto start=(x+rowX)&mask,end=(start+1)&mask;
                            const auto beam=[&](unsigned r){
                                const auto row=past+(r&mask)*side;
                                return mix(sun[row+start],sun[row+end],dx-rowX);
                            };
                            const auto source=mix(beam(y-rowY),beam(y-rowY-1),dy-rowY);
                            const auto depth=std::exp(-forwardStep*d);
                            sun[next+i]=source*depth;
                            direct[j]=pack(source*std::sqrt(depth));
                            sky[next+i]=indirect*pass;
                        } else {
                            const auto directLight=unpack(direct[j]);
                            const auto source=directLight*ambient+indirect*forward;
                            sky[next+i]=mix(source,indirect,pass);
                            if(group==1) back[j]=pack(sky[next+i]);
                            if(group==passes-1) {
                                auto& r=projection[i];
                                const float absorption=r.trans*(1-pass);
                                r.beam+=absorption*directLight;
                                r.diffuse+=absorption*mix(indirect,unpack(back[j]),ambient);
                                r.moment+=absorption*(z+.5f)/height;
                                r.trans*=pass;
                            }
                        }
                    }
                }
                sync.arrive_and_wait();
            }
        });
    }
    void bake() {
        flowField();
        std::atomic<unsigned> next{};
        {
            std::vector<std::jthread> pool;
            for (unsigned t=0;t<workers;++t) pool.emplace_back([&]{
                for(auto z=next.fetch_add(1);z<height;z=next.fetch_add(1)) cloud(z);
            });
        }
        for(unsigned pass=0;pass<passes;++pass) {
            std::cout<<"Bank "<<pass+1<<"/"<<passes<<std::endl;
            if (pass==passes-1) std::fill(sky.begin(),sky.end(),1);
            integrate(pass);
        }
    }
    void save(const char* path) const {
        std::vector<byte> pixels;
        pixels.reserve(area*4);
        double opaque=0,lit=0;
        for (auto r:projection) {
            const auto alpha=1-r.trans;
            opaque+=alpha;
            lit+=r.beam;
            for (float v:{r.beam,r.diffuse,r.moment,alpha}) pixels.push_back(pack(v));
        }
        std::ofstream file(path,std::ios::binary);
        file.write(reinterpret_cast<const char*>(pixels.data()),std::streamsize(pixels.size()));
        file.close();
        if(!file) throw std::runtime_error("Cannot write cloud coefficients");
        std::cout<<side<<" square. Cover "<<opaque/area<<", beam "<<lit/area<<"\n";
    }
};
}
int main(int argc,char** argv) {
    if(argc!=2) return 1;
    Volume bank;
    bank.bake();
    bank.save(argv[1]);
}
