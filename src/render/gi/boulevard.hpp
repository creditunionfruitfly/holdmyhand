#pragma once
#include "aerial.hpp"
#include "skyfall.hpp"
#include "core/simulation.hpp"
#include <engine/render/scene.hpp>
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <limits>

namespace hmh::gi::arc::town {
using glm::vec2;
using glm::vec3;
using Ring=std::array<vec3,4>;
using Scene=engine::render::Scene;

// Work in the same texels as the aerial painting. Z increases upstream.
// The view can pass close enough to see an arch through the next one.
inline float bend(float z) {
    const auto a=glm::two_pi<float>()*(riverY+z/skyfall::side);
    // Beyond the second bridge bring the painted river around the
    // tower park. arcDive applies the inverse offset to the distant tile.
    const float reach=3*water*glm::smoothstep(period,3*period,-z);
    return skyfall::side*(.5f-riverX+glm::dot(sinuosity,glm::sin(vec3(a,2*a,3*a))))-reach;
}
inline vec3 place(float x,float y,float z) {return {bend(z)+x,y,z};}
inline vec3 lift(float h) {return {0,h,0};}
inline vec3 spire() {return {towerX,base,-distance};}

struct Builder {
    Scene& scene;
    Sfc32 rng{config::seed};
    vec3 low{std::numeric_limits<float>::max()},high{-low};
    enum Finish { solid=1,window,roof,leaves,stream };
    float unit() {return float(rng.next())/float(UINT32_MAX);}
    float range(float a,float b) {return glm::mix(a,b,unit());}

    void face(vec3 a,vec3 b,vec3 c,vec3 d,vec3 shade,Finish type=solid,vec2 uv={1,1}) {
        const auto normal=glm::normalize(glm::cross(b-a,d-a));
        const auto first=unsigned(scene.vertices.size());
        const auto put=[&](vec3 p,float u,float v) {
            low=glm::min(low,p);
            high=glm::max(high,p);
            scene.vertices.push_back({p,normal,vec2(u,v)*uv,
                glm::vec4(glm::normalize(d-a),float(type)),glm::vec4(shade,1)});
        };
        put(a,0,0); put(b,0,1); put(c,1,1);
        scene.indices.insert(scene.indices.end(),{first,first+1,first+2});
        if(c!=d) {
            put(d,1,0);
            scene.indices.insert(scene.indices.end(),{first,first+2,first+3});
        }
    }
    Ring ring(vec3 o,float x,float z) {
        return {o+vec3(-x,0,-z),o+vec3(x,0,-z),o+vec3(x,0,z),o+vec3(-x,0,z)};
    }
    static Ring inset(const Ring& baseRing,float ratio,float h) {
        const auto o=(baseRing[0]+baseRing[1]+baseRing[2]+baseRing[3])/4.f;
        auto top=baseRing;
        for(auto& p:top) p=glm::mix(o,p,ratio)+lift(h);
        return top;
    }
    void course(const Ring& a,const Ring& b,vec3 colour,Finish type=solid,float floors=1) {
        for(unsigned i=0;i<a.size();++i) {
            const auto j=(i+1)%a.size();
            const float bays=std::max(1.f,std::round(glm::distance(a[i],a[j])/(step/4)));
            const auto dye=type==solid ? colour : colour*range(upper,1/upper);
            face(a[i],b[i],b[j],a[j],dye,type,{bays,floors});
        }
    }
    void chest(vec3 o,float x,float z,float h,vec3 edge,vec3 top,float taper=1) {
        const auto foot=ring(o,x,z),cap=inset(foot,taper,h);
        course(foot,cap,edge);
        face(cap[0],cap[3],cap[2],cap[1],top);
    }
    void crown(vec3 o,float h) {
        const float r=h*range(dormer,lightWell);
        const auto heart=o+lift(h-r);
        const vec3 hue=glm::mix(leaf,verdure,unit()*harbour);
        const auto tint=hue*range(harbour,1/upper);
        const auto skirt=ring(heart,r*upper,r*upper);
        const auto tip=o+lift(h)+vec3(r*(unit()-.5f),0,r*(unit()-.5f));
        const auto under=heart-lift(r);
        for(unsigned i=0;i<skirt.size();++i) {
            const auto j=(i+1)%skirt.size();
            face(skirt[i],tip,skirt[j],skirt[j],tint,leaves);
            face(skirt[j],under,skirt[i],skirt[i],tint*harbour,leaves);
        }
    }
    void block(const Ring& lot,float radius) {
        const auto o=(lot[0]+lot[2])/2.f;
        const auto gardenPlot=glm::distance(o,spire())<towerSpan || unit()<garden*lightWell;
        const auto pavement=inset(lot,1,-base*roofLight);
        face(pavement[0],pavement[3],pavement[2],pavement[1],road*range(harbour,1));
        const auto yard=inset(pavement,1-alley*range(harbour,1/upper),0);
        if(gardenPlot) {
            const auto lawn=inset(yard,1,base/4);
            face(lawn[0],lawn[3],lawn[2],lawn[1],glm::mix(leaf,verdure,unit()*lightWell));
            for(auto p:yard) {
                for(auto next:yard) {
                    const auto t=range(dormer,upper);
                    auto at=glm::mix(p,next,t);
                    at+=vec3(range(-walk,walk),0,range(-walk,walk));
                    crown(at,tree*range(harbour,1/upper));
                }
            }
            return;
        }
        const auto h=cornice*range(harbour,1/upper);
        const auto hipped=h+cornice*dormer;
        const auto ridge=hipped+base;
        const auto fronts=inset(yard,1,h);
        const auto attic=inset(yard,1-alley/2,hipped);
        const auto tile=inset(yard,1-alley,ridge);
        const auto size=range(dormer,lightWell+alley);
        auto gutter=inset(yard,size,h);
        auto well=inset(yard,size,0);
        const auto offset=(yard[1]-yard[0])*range(-alley/2,alley/2);
        for(auto& p:well) p+=offset;
        for(auto& p:gutter) p+=offset;
        const auto stone=glm::mix(pale,canvas,unit()/2);
        const auto zinc=unit()<roofLight*alley ? copper : glm::mix(slate,pale,unit());
        course(yard,fronts,stone,window,1);
        course(fronts,attic,slate,window,dormer);
        course(attic,tile,zinc,roof);
        course(tile,gutter,zinc*upper,roof);
        course(gutter,well,stone*harbour);
        // Split the courtyards into unequal wings. Some end in a back
        // garden, others have enclosed workshops occupying the centre.
        if(unit()<harbour) {
            const auto c=(well[0]+well[2])/2.f;
            chest(c,range(base,walk),glm::distance(well[1],well[2])*lightWell,
                  h*range(lightWell,upper),stone,zinc*upper);
        } else crown(glm::mix(well[1],well[3],range(dormer,upper)),tree*upper);
        // Separate chimney stacks cast shadows across their neighbours.
        if(radius<districtWidth) for(unsigned i=0;i<tile.size();++i) {
            const auto& here=tile[i];
            const auto& there=tile[(i+1)%tile.size()];
            const auto p=glm::mix(here,there,range(roofLight,upper));
            const auto c=glm::mix(p,o,roofLight)+lift(h-ridge*(1-roofLight));
            chest(c,base/2,base/4,ridge-h+base,bark,pale);
            if(unit()<lightWell)
                chest(here-lift(base),base/4,base/2,base*2,bark,stone);
        }
    }
    void quartier(float sign,float z) {
        const float width=districtWidth/squares;
        const auto boundary=[&](float j,float v) {
            // Radial side streets widen around the bend. Neighbouring
            // blocks evaluate the same junction in their shared corner.
            const float x=j*width;
            const float arc=std::sin((v+sign*x)/period*glm::pi<float>());
            const float t=x/districtWidth;
            const auto fan=std::sin(j+v/period);
            const auto cross=std::sin(j*sign+v/step);
            const float y=v+arc*width*t+sign*fan*width*lightWell+cross*width*alley/2;
            const float shift=std::sin((v-x)/period*glm::pi<float>())*width*t/2;
            const float jitter=std::min(1.f,j)*width*dormer*std::sin(v/step-sign*j*lightWell);
            return place(sign*(water+street+x+shift+jitter),base,y);
        };
        for(unsigned i=0;i<squares;++i) {
            const float a=sign>0 ? float(i) : float(i+1),b=a+sign;
            const float end=z+period/parcels;
            block({boundary(a,z),boundary(b,z),boundary(b,end),boundary(a,end)},std::abs(z));
        }
    }
    void bridge(float z) {
        const vec3 centre=place(0,0,z);
        const float height=base*2+walk;
        const float span=water*2/arches;
        const float run=deck/2;
        const auto stone=glm::mix(pale,canvas,lightWell);
        chest(centre+lift(height),water+wall,run,base,stone,road);
        for(float s:{-1.f,1.f})
            chest(centre+vec3(0,height+base,s*(run-base/4)),water+wall,base/4,base/2,pale,canvas);
        for(unsigned i=0;i<=arches;++i) {
            const auto pier=centre+vec3(span*i-water,0,0);
            chest(pier,base,run+base,height,pale,stone,upper);
            if(i==arches) break;
            for(unsigned j=0;j<spanSteps;++j) {
                const auto edge=[&](float k,float side) {
                    float t=k/spanSteps;
                    float f=2*t-1;
                    return pier+vec3(t*span,height-base/2-walk*f*f,side*run);
                };
                for(float s:{-1.f,1.f}) {
                    const auto a=edge(float(j),s),b=edge(float(j+1),s);
                    face(a,{a.x,height,a.z},{b.x,height,b.z},b,stone);
                }
                face(edge(float(j),-1),edge(float(j),1),edge(float(j+1),1),
                     edge(float(j+1),-1),road);
            }
        }
    }
    void bargeAt(float x,float z) {
        const vec3 o=place(x,0,z);
        const float r=beamWidth/2,length=barge*range(harbour,1)/2;
        const auto dye=unit()<lightWell ? copper : slate;
        chest(o,r,length,r,dye,canvas,1/upper);
        chest(o+lift(r),r*upper,length*upper,r,slate,canvas);
        chest(o+lift(2*r),r*harbour,length*lightWell,r/2,pale,dye);
    }
    void embankment(float s,float z) {
        const auto a=place(water*s,0,z),b=place(water*s,0,z+step);
        if(s>0) face(a,place(-water,0,z),place(-water,0,z+step),b,river,stream);
        const auto h=lift(base),lane=vec3(street*s,0,0);
        const auto path=vec3(wall*s,0,0);
        face(a,a+h,b+h,b,pale);
        face(a+h,a+h+path,b+h+path,b+h,pale);
        face(a+h+path,a+h+lane,b+h+lane,b+h+path,road);
        const float v=z+step/2;
        if(std::abs(std::remainder(v+riverY*skyfall::side,period))<deck) return;
        const auto p=place(s*(water+(wall+canopy)/2),base,v);
        chest(p,base/4,base/4,tree/2,bark,bark);
        crown(p,tree*range(upper,1/upper));
        crown(p+path/2.f,tree*range(harbour,1));
        crown(p-path/2.f-lift(base),tree*range(upper,1));
    }
    void build() {
        const float crossing=std::floor(riverY*skyfall::side/period)*period-riverY*skyfall::side;
        const float lot=period/parcels;
        for(float s:{-1.f,1.f}) {
            for(float z=crossing+lot;z>=-districtLength;z-=lot) quartier(s,z);
            for(float z=step;z>=-districtLength;z-=step) embankment(s,z);
            for(float k=crossing;k>-districtLength+period;k-=period)
                for(float z=k-deck-barge;z>k-period+deck+barge;z-=barge+wall)
                    if(unit()<harbour) bargeAt(s*(water-walk-range(0,wall)),z);
        }
        for(float z=crossing;z>-districtLength;z-=period) bridge(z);
    }
};
} // namespace hmh::gi::arc::town
