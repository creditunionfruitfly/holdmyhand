#pragma once
#include "tokyo-config.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <string_view>

namespace hmh::world {
// Render-only articulation. The course supplies the time and the
// collision pose. Nothing in this rig can write to the run controller.
struct RainBell {
    using Point=glm::vec3;
    using Matrix=glm::mat4;
    enum class Joint : unsigned { head, spine, fin, tail, chime, barbel, none };
    static constexpr std::string_view names[]{"Bell-","Spine-","Fin-","Fluke-","Chime-","Barbel-"};
    static constexpr unsigned counts[]{1,tokyo::rings,tokyo::fins,2,tokyo::bells,tokyo::rings*2};
    static constexpr unsigned size=1+tokyo::rings+tokyo::fins+2+tokyo::bells+tokyo::rings*2;
    static constexpr Point right{1,0,0}, up{0,1,0}, forward{0,0,1};
    static constexpr float width=tokyo::wide/2, crown=tokyo::girth/2, nose=tokyo::head/2;
    static constexpr float reach=tokyo::length-tokyo::head;
    static constexpr float turn=2*std::numbers::pi_v<float>;
    std::array<Matrix,size> links;
    static constexpr unsigned index(Joint kind,unsigned n=0) {
        for(unsigned j=0;j<unsigned(kind);++j) n+=counts[j];
        return n;
    }

    // Hermite arcs with a shared tangent at each pose. Use metres in
    // the derivative to keep velocity continuous across unequal bays.
    static Matrix flight(double metres) {
        using namespace tokyo;
        constexpr unsigned last=unsigned(std::size(poses))-1;
        unsigned i=0;
        while(i+1<last && poses[i+1].at<metres) ++i;
        const auto& p=poses[i?i-1:0];
        const auto& a=poses[i];
        const auto& b=poses[i+1];
        const auto& q=poses[std::min(i+2,last)];
        const double span=b.at-a.at, t=std::clamp((metres-a.at)/span,0.,1.);
        const auto curve=[&](double Pose::*field){
            const auto left=(b.*field-p.*field)*span/(b.at-p.at);
            const auto rightSlope=(q.*field-a.*field)*span/(q.at-a.at);
            return float(glm::mix(a.*field,b.*field,t*t*(3-2*t))+
                t*(1-t)*((1-t)*left-t*rightSlope));
        };
        auto m=glm::translate(Matrix(1),Point(curve(&Pose::x),curve(&Pose::y),-curve(&Pose::ahead)));
        m=glm::rotate(m,glm::radians(curve(&Pose::yaw)),up);
        m=glm::rotate(m,glm::radians(curve(&Pose::pitch)),right);
        return glm::rotate(m,glm::radians(curve(&Pose::roll)),forward);
    }

    static Point pendant(double metres,Point at) {
        using namespace tokyo;
        // Before the warning it hangs beneath the cheek. Give the full
        // width back to the street by the start of the action window.
        const auto contact=glm::smoothstep(mark-stroke,mark-stroke/2,metres)*
                           (1-glm::smoothstep(mark+head/2,answer,metres));
        const Point rest=flight(metres)*glm::vec4(0,-crown,nose,1);
        return glm::mix(rest,at,float(contact));
    }

    static Matrix link(Point a,Point b) {
        const auto d=b-a;
        const auto basis=std::abs(d.y)>std::abs(d.z) ? forward : up;
        const auto x=glm::normalize(glm::cross(d,basis));
        const auto z=glm::normalize(glm::cross(x,d));
        return {glm::vec4(x,0),glm::vec4(d,0),glm::vec4(z,0),glm::vec4(a,1)};
    }

    void swim(double metres,const Matrix& bar) {
        using namespace tokyo;
        const auto m=flight(metres);
        links[0]=m;
        const float wave=turn*float((metres-mark)/stroke);
        const auto spine=[&](unsigned i) {
            const float u=float(i)/rings;
            const float s=wave-turn*u;
            const float x=float(sweep)*u*std::sin(s);
            const float y=crown*u*std::cos(s)/2;
            const float tangent=float(sweep)*(std::sin(s)-turn*u*std::cos(s))/reach;
            auto body=glm::translate(m,Point(x,y,-nose-u*reach));
            body=glm::rotate(body,-std::atan(tangent),up);
            return glm::rotate(body,u*std::cos(s)*glm::radians(float(flap)),forward);
        };
        for(unsigned i=0;i<rings;++i) links[index(Joint::spine,i)]=spine(i);
        const auto end=spine(rings);
        for(unsigned i=0;i<2;++i) {
            const float sign=i?1.f:-1.f;
            const auto fan=glm::radians(float(flap))*std::cos(wave+sign*turn/rings);
            links[index(Joint::tail,i)]=glm::rotate(end,sign*fan/2,right);
        }
        for(unsigned i=0;i<fins;++i) {
            const float sign=i%2?1.f:-1.f;
            const float bank=m[0].y;
            const float swing=std::sin(wave-turn*float(i/2)/fins)-sign*bank;
            const auto shoulder=glm::translate(m,Point(sign*width,0,-nose*float(i/2)));
            links[index(Joint::fin,i)]=glm::rotate(shoulder,sign*glm::radians(float(flap))*swing,forward);
        }
        for(unsigned i=0;i<bells;++i) {
            const auto point=glm::translate(m,Point(0,-crown,-width*i));
            const auto pitch=glm::radians(float(ring))*std::sin(wave*2-i*turn/bells);
            links[index(Joint::chime,i)]=glm::rotate(point,pitch,right);
        }
        for(unsigned side=0;side<2;++side) {
            const float sign=side?1.f:-1.f;
            const Point root=m*glm::vec4(sign*width*2/3,-crown/4,nose*4/5,1);
            const Point tip=bar*glm::vec4(sign*float(street/2),float(curb),0,1);
            const Point a=root+Point(sign*width,-crown/2,nose);
            const Point b=tip+Point(sign*(width+std::sin(wave+sign*turn/fins)),crown,-nose/2);
            Point last=root;
            for(unsigned i=0;i<rings;++i) {
                const float t=float(i+1)/rings, u=1-t;
                const auto p=u*u*u*root+3*u*t*(u*a+t*b)+t*t*t*tip;
                links[index(Joint::barbel,side*rings+i)]=link(last,p);
                last=p;
            }
        }
    }
};
} // namespace hmh::world
