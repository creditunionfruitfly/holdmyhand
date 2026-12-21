#pragma once
#include "set.hpp"
#include <numbers>

namespace hmh::gi::bake {
// The ground keeps area sunlight and cosine-weighted local access. For
// raised receivers store the topmost blocker on the oblique light ray.
// These values are independent of camera, pose, seed and frame duration.
template<unsigned samples,unsigned contact,unsigned across,unsigned sub>
struct Solar {
    vec3 l,top;
    float height,cell,left,back,reach;
    std::array<vec3,samples> disc;
    std::array<vec3,contact> ambient;
    Solar(vec3 sun,float h,float spread,float width,float x0,float z0,float distance)
        :l(glm::normalize(sun)),top(l*(h/l.y)),height(h),cell(width/across),left(x0),back(z0),reach(distance) {
        const vec3 t=glm::normalize(glm::cross(l,vec3(0,1,0)));
        const vec3 v=glm::cross(l,t);
        auto spiral=[](unsigned i) {
            return float(i)*std::numbers::pi_v<float>*(3-std::sqrt(5.f));
        };
        for(unsigned i=0;i<samples;i++) {
            const float angle=spiral(i);
            const float radius=std::sqrt((i+.5f)/samples)*spread;
            disc[i]=glm::normalize(l+radius*(t*std::cos(angle)+v*std::sin(angle)));
        }
        for(unsigned i=0;i<contact;i++) {
            const float angle=spiral(i);
            const float r=std::sqrt((i+.5f)/contact);
            ambient[i]=vec3(r*std::cos(angle),std::sqrt(1-r*r),r*std::sin(angle));
        }
    }
    template<class Height> void row(std::vector<std::uint8_t>& plane,const Bvh& scene,unsigned j,Height grade) const {
        for(unsigned i=0;i<across;i++) {
            const vec3 base(left+(i+.5f)*cell,0,-back-(j+.5f)*cell);
            const float pavement=grade(base.x);
            auto out=plane.data()+4*(j*across+i);
            const auto hit=scene.intersect(base+top,-l,height/l.y);
            const float z=hit ? std::clamp(1-hit.t*l.y/height,0.f,1.f) : 0.f;
            const auto word=unsigned(std::round(65535*z));
            out[2]=std::uint8_t(word>>8);
            out[3]=std::uint8_t(word);
            // Start above the receiving surface, including the verge.
            const vec3 eye=base+vec3(0,pavement+transport::offset,0);
            unsigned directCount=0,skyCount=0;
            for(unsigned k=0;k<samples;k++) {
                const float x=((k%sub+.5f)/sub-.5f)*cell;
                const float y=((k/sub%sub+.5f)/sub-.5f)*cell;
                directCount+=!scene.blocked(eye+vec3(x,0,y),disc[k]);
            }
            for(const auto& d:ambient) skyCount+=!scene.blocked(eye,d,reach);
            out[0]=std::uint8_t((255*directCount+samples/2)/samples);
            out[1]=std::uint8_t((255*skyCount+contact/2)/contact);
        }
    }
};
} // namespace hmh::gi::bake
