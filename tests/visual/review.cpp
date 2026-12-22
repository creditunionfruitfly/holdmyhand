#include "render/review.hpp"
#include "lookdev.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <iostream>
#include <fstream>
#include <glm/packing.hpp>
#include <cstring>
#include <set>

using namespace hmh;
using namespace hmh::config;
using glm::vec3;

namespace {
bool optics(const Review& stage) {
    using namespace studio::pupil;
    const vec3 n(0,0,1);
    for (float angle : {0.f, studio::eyeIOR-1, 1.f}) {
        const auto v=glm::normalize(vec3(angle,0,1));
        const auto p=iris::through({},n,v);
        const float sine=-p.x/glm::length(vec3(p,studio::cornealRise));
        if (!(std::abs(studio::eyeIOR*sine-v.x)<floorLimit && p.y==0)) return false;
        if (iris::through({},n,-v)!=glm::vec2(0)) return false;
    }
    if (std::abs(iris::diameter(1)-rest)>floorLimit ||
        std::abs(iris::diameter(0)-dark)>floorLimit || iris::diameter(2)>=rest) return false;
    for (float d : {dark,rest,bright}) {
        auto edge=iris::focus({0,d*.5f},d);
        if (std::abs(edge.y-rest*.5f)>floorLimit) return false;
        float last=-1;
        for (unsigned k=0;k<=iris::size;++k) {
            const auto q=iris::focus({studio::irisRadius*k/iris::size,0},d);
            if (!(q.x>last && q.y==0)) return false;
            last=q.x;
        }
        if (std::abs(last-studio::irisRadius)>floorLimit) return false;
    }
    float lo=dark,hi=bright;
    for (unsigned i=0;i<=lastFrame;++i) {
        const float d=stage.pupil.at(i), previous=stage.pupil.at(double(i)-1);
        if (!(d>=bright && d<=dark && d-previous<=(dark-bright)/(recovery*hz)+floorLimit))
            return false;
        if (std::abs(stage.pupil.at(i-.5)-(d+previous)*.5f)>floorLimit) return false;
        if (!stage.paris && d!=rest) return false;
        lo=std::min(lo,d);
        hi=std::max(hi,d);
    }
    std::cout<<"pupil_m="<<lo<<".."<<hi<<'\n';
    if (stage.paris && !(lo<rest && hi>rest)) return false;
    const auto& textures=stage.stage.scene.textures;
    const auto it=std::ranges::find(textures,"Iris pigment",&engine::render::Texture::name);
    if (it==textures.end() || it->format!=engine::render::Format::rgba16f ||
        it->width!=iris::size*2 || it->height!=iris::size || (1u<<(it->levels-1))!=it->width)
        return false;
    std::size_t bytes=0;
    for (unsigned w=it->width;w;w/=2) bytes+=8*w*std::max(1u,w/2);
    if (it->bytes.size()!=bytes) return false;
    for (unsigned eye : {0u,1u}) {
        // Lower half, below the lid shadow. The iris should retain more
        // blue than the pupil on both sides after filtering.
        auto blue=[&](float radius) {
            const auto uv=iris::tile({0,-radius},eye);
            const auto pos=unsigned(uv.y*it->height)*it->width+unsigned(uv.x*it->width);
            unsigned word;
            std::memcpy(&word,it->bytes.data()+8*pos+4,sizeof(word));
            return glm::unpackHalf2x16(word).x;
        };
        if (!(blue((studio::irisRadius+rest*.5f)*.5f)>blue(0) && blue(0)>0)) return false;
    }
    return true;
}

bool lashContact(const Review& stage) {
    using namespace studio::lid;
    const auto& a=stage.take.her.actor;
    const auto& scene=stage.stage.scene;
    // Reconstruct draw ranges independently from the runtime attachments.
    auto firstUsed = [&](std::string_view name) {
        unsigned index = unsigned(scene.vertices.size());
        for (auto i = a.firstDraw; i < a.firstDraw + a.drawCount; ++i) {
            const auto& d = scene.draws[i];
            if (scene.materials[d.material].name == name && d.indexCount) {
                const auto begin = scene.indices.begin() + d.firstIndex;
                index = std::min(index, *std::min_element(begin, begin + d.indexCount));
            }
        }
        return index - a.firstVertex;
    };
    const auto face=firstUsed("portrait"), fringe=firstUsed("Upper lashes"), tears=firstUsed("Tearline");
    auto position=[&](unsigned i) { return scene.vertices.at(a.firstVertex+i).position; };
    auto strip=[&](const auto& row,unsigned tube,unsigned lashes,unsigned count){
        for(auto id:row) {
            glm::dvec3 centre(0);
            for(unsigned n=0;n<sides;++n) centre+=glm::dvec3(position(tube++));
            if (!(glm::distance(centre/double(sides),glm::dvec3(position(face+id)))<=floorLimit)) return false;
        }
        for(unsigned n=0;n<count;++n,lashes+=2*sections) {
            const vec3 root=.5f*(position(lashes)+position(lashes+1));
            float nearest=maxOffset;
            for(unsigned j=1;j<std::size(row);++j) {
                const auto p=position(face+row[j-1]), d=position(face+row[j])-p;
                float t=std::clamp(glm::dot(root-p,d)/glm::dot(d,d),0.f,1.f);
                nearest=std::min(nearest,glm::distance(root,p+t*d));
            }
            if (!(nearest<=floorLimit)) return false;
            for (unsigned j=1;j<2*sections;++j) {
                const auto length=glm::distance(a.rig.vertices[lashes].position,
                                                a.rig.vertices[lashes+j].position);
                if (!(std::abs(glm::distance(position(lashes),position(lashes+j))-length)<=floorLimit))
                    return false;
            }
        }
        return true;
    };
    for(unsigned side=0;side<2;++side) {
        const auto first=unsigned(fringe+liner[side]+std::size(upper[side])*sides);
        if (!strip(upper[side],fringe+liner[side],first,upperCount) ||
            !strip(lower[side],tears+tear[side],first+upperCount*2*sections,lowerCount)) return false;
    }
    return true;
}

bool filaments(const engine::render::Texture& mask) {
    // Minified coverage must converge to the same projected area. Each box
    // reduction introduces at most half an alpha code of rounding error.
    if (mask.width != mask.height || mask.width != studio::swatches * studio::pixels ||
        mask.levels == 0 || (1u << (mask.levels - 1)) != mask.width) return false;
    std::size_t offset = 0;
    double mean = 0;
    for (unsigned side = mask.width; side; side /= 2) {
        const auto end = offset + 4 * side * side;
        if (end > mask.bytes.size()) return false;
        std::uint64_t coverage = 0;
        for (auto i = offset + 3; i < end; i += 4) coverage += mask.bytes[i];
        const double area = double(coverage) / (side * side);
        if (offset && std::abs(area - mean) > .5) return false;
        mean = area;
        offset = end;
    }
    if (offset != mask.bytes.size() || mean == 0 || mean == 255) return false;
    for (unsigned j = 0; j < studio::swatches; ++j) {
        const auto alpha = [&](unsigned x, unsigned y) {
            return mask.bytes[4 * (x + j*studio::pixels + y*mask.width) + 3];
        };
        unsigned middle = 0, tip = 0;
        bool opaque = false, feathered = false;
        for (unsigned x = 0; x < studio::pixels; ++x) {
            const auto value = alpha(x,mask.height/2);
            opaque |= value >= 255 * (1 - studio::variation);
            feathered |= value > 0 && value < 255;
            middle += value;
            tip += alpha(x,mask.height-1);
        }
        if (!opaque || !feathered || tip >= middle) return false;
    }
    return true;
}

bool locks(const Review& stage) {
    using namespace studio;
    const auto& scene=stage.stage.scene;
    const auto& draw=scene.draws.back();
    const auto first=scene.indices.at(draw.firstIndex);
    constexpr auto nodes=hair::cfg::points;
    constexpr auto rows=nodes + crownPoints*(crownSteps-1) + collarPoints-crownPoints;
    const auto& brush=stage.guides;
    const auto count=brush.size()*(rows+nodes)+brush.parting().size()*(crownSteps+1);
    if (scene.vertices.size()!=first+2*count) return false;
    if (draw.indexCount!=6*(count-2*brush.size()-brush.parting().size())) return false;
    for (unsigned i=0;i<brush.size();++i) {
        auto section=first+2*i*(rows+nodes);
        const auto base=section;
        for (unsigned j=0;j<nodes;++j) {
            const auto& l=scene.vertices.at(section);
            const auto& r=scene.vertices.at(section+1);
            auto p=brush.point(i,j);
            if (j && j+1<nodes)
                p=(2.f*p+brush.point(i,j-1)+brush.point(i,j+1))*.25f;
            if (glm::distance((l.position+r.position)*.5f,p)>hair::cfg::epsilon) return false;
            unsigned n=j<crownPoints?crownSteps:j<collarPoints?2:1;
            for (unsigned k=0;k<n;++k,section+=2) {
                const auto& a=scene.vertices.at(section);
                const auto& b=scene.vertices.at(section+1);
                if (!(a.uv.x<b.uv.x && a.uv.y==b.uv.y)) return false;
                if (section!=base && a.uv.y<=scene.vertices[section-2].uv.y) return false;
                const vec3 widthAxis(a.tangent);
                if (std::abs(glm::dot(a.normal,widthAxis))>hair::cfg::epsilon ||
                    std::abs(glm::length(widthAxis)-1)>hair::cfg::epsilon) return false;
            }
        }
        if(section!=base+2*rows) return false;
    }
    auto offset=first+2*brush.size()*(rows+nodes);
    for (unsigned i=0;i<brush.parting().size();++i) {
        for (unsigned end=0;end<2;++end) {
            const auto at=offset+2*end*crownSteps;
            const vec3 a=scene.vertices.at(at).position;
            const vec3 b=scene.vertices.at(at+1).position;
            const vec3 p=brush.scalp()*glm::vec4(brush.parting()[i][end],1);
            if (!(glm::distance((a+b)*.5f,p)<=hair::cfg::epsilon)) return false;
            const float width=i<hair::cfg::guides?partWidth:midSpread;
            if (std::abs(glm::distance(a,b)-width*tipWidth)>hair::cfg::epsilon) return false;
        }
        offset+=2*(crownSteps+1);
    }
    return true;
}

// Recover each guide centre from the two strip edges. Use the guide
// order and knots from the groom, independent of the four-lane layout.
bool ribbons(const engine::render::Scene& scene, const hair::Guides& guides) {
    using namespace studio;
    using namespace hair::cfg;
    const auto& draw = scene.draws.back();
    auto cursor = scene.indices[draw.firstIndex];
    vec3 low = guides.point(0,0), high = low;
    for (unsigned i = cursor; i < scene.vertices.size(); ++i) {
        const auto& v = scene.vertices[i];
        if (!std::isfinite(glm::dot(v.position, v.normal)) || v.tangent.w != 1 ||
            std::abs(glm::dot(v.normal,vec3(v.tangent))) > epsilon) return false;
        low = glm::min(low,v.position);
        high = glm::max(high,v.position);
    }
    if (low != draw.minimum || high != draw.maximum) return false;
    for (unsigned i = 0; i < guides.size(); ++i) {
        for (unsigned j = 0; j < points; ++j) {
            const auto p = guides.point(i, j);
            const auto expected = (j && j + 1 < points)
                ? (guides.point(i,j-1) + p + p + guides.point(i,j+1)) * .25f : p;
            const auto& a = scene.vertices.at(cursor);
            const auto& b = scene.vertices.at(cursor+1);
            if (glm::distance((a.position+b.position)*.5f,expected) > epsilon ||
                a.uv.x >= b.uv.x || a.uv.y != b.uv.y || a.color.w != b.color.w ||
                a.normal != b.normal || a.tangent != b.tangent) return false;
            cursor += 2 * (j < crownPoints ? crownSteps : j < collarPoints ? 2 : 1);
        }
        cursor += 2 * points; // Loose layer
    }
    return cursor + 2 * guides.parting().size() * (crownSteps+1) == scene.vertices.size();
}

bool shortGroup(Review& stage, const std::filesystem::path& folder) {
    hair::Guides pair(folder / "her.hair.bin", hair::cfg::guides / 2);
    pair.seek(stage.take,0,false);
    engine::render::Scene scene;
    hair::Cards cards(scene,pair,0);
    cards.update(scene,pair,stage.take.runner.eyes(),glm::normalize(studio::diffuse));
    return ribbons(scene,pair);
}

bool volume(const hair::Guides& groom) {
    // Test both neighbours of every layer edge, including entry and exit.
    constexpr float limit = std::numeric_limits<float>::max();
    for (int j=0; j<=glm::vec4::length(); ++j) {
        const float edge = float(j)-.5f;
        for (float d : {std::nextafter(edge,-limit),edge,std::nextafter(edge,limit),float(j)}) {
            const auto f=hair::Opacity::crossed(d);
            for (int k=0; k<f.length(); ++k) {
                const float expected = d<=float(k)-.5f ? 0.f :
                    d>=float(k)+.5f ? 1.f : d-float(k)+.5f;
                if (f[k]!=expected) return false;
            }
        }
    }
    const auto origin = glm::vec3(groom.scalp()*glm::vec4(hair::cfg::colliders[0].b,1));
    hair::Opacity field;
    for (auto d : {glm::normalize(studio::diffuse), vec3(0,1,0), glm::normalize(studio::edge)}) {
        field.build(groom,origin,d);
        bool shaded=false;
        for (unsigned i=0;i<groom.size();++i) {
            const auto p=groom.point(i,hair::cfg::points/2);
            for (unsigned j=0;j<hair::cfg::points;++j) {
                const auto point=groom.point(i,j);
                const auto full=field.visibility(point);
                if (field.visibility(i,j)!=full || field.sunlight(point)!=full.x) return false;
                for (float sign:{-1.f,1.f}) {
                    const auto edge=point+(sign*.5f*studio::span)*d;
                    if (field.sunlight(edge)!=field.visibility(edge).x) return false;
                }
            }
            const auto escape=field.visibility(p);
            const auto front=field.visibility(p+studio::span*d).x;
            const auto back=field.visibility(p-studio::span*d).x;
            if (!(front>=escape.x-hair::cfg::epsilon && escape.x>=back-hair::cfg::epsilon &&
                  back>0 && front<=1 && escape.y>0 && escape.y<=1)) return false;
            shaded |= back<front;
        }
        if (!shaded) return false;
    }
    return true;
}

bool features(Review& stage) {
    const auto& scene = stage.stage.scene;
    const auto& take = stage.take;
    const auto& actor = take.her.actor;
    for (bool right : {false, true}) {
        for (auto f : {shockFrame, panicFrame, joyFrame, smileFrame}) {
            const auto cam = stage.place(f, {.view = View::face, .right = right}, float(width)/height);
            const auto origin = vec3(glm::inverse(scene.nodes[actor.node].world)*glm::vec4(cam.eye,1));
            const auto offset = origin-take.her.eyes();
            if (std::abs(glm::length(offset)-config::link)>floorLimit ||
                glm::dot(glm::normalize(offset),glm::normalize(take.runner.eyes()-take.her.eyes()))<1-floorLimit)
                return false;
            for (auto joint : {"eye_L", "eye_R"}) {
                const auto i = actor.rig.bone(joint);
                const auto bind = std::ranges::find(actor.rig.bindings, unsigned(i),
                                                   &engine::animation::Binding::bone);
                if (bind == actor.rig.bindings.end()) return false;
                const auto& m = take.her.joint(joint);
                const vec3 axis = glm::normalize(glm::mat3(m*bind->inverseBind)*vec3(0,0,1));
                const vec3 target = glm::normalize(take.runner.eyes() - vec3(m[3]));
                if (!(glm::dot(target,axis) > 1-floorLimit)) return false;
            }
            std::set<std::array<float,3>> cheek;
            bool leftEye = false, rightEye = false, tongue = false;
            std::array<unsigned,2> crownEnds{};
            for (auto i = actor.firstDraw; i < actor.firstDraw + actor.drawCount; ++i) {
                const auto& draw = scene.draws[i];
                const auto& name = scene.materials[draw.material].name;
                if (name == "portrait") {
                    for (unsigned j=draw.firstIndex; j<draw.firstIndex+draw.indexCount; ++j) {
                        const auto id=scene.indices[j];
                        float depth=scene.vertices[id].tangent.w;
                        if (!(depth>=-1 && depth<=studio::lipCut)) return false;
                        if (depth<0) continue;
                        if (!depth || id-actor.firstVertex>=actor.rig.vertices.size()) continue;
                        const auto p=actor.rig.vertices[id-actor.firstVertex].position;
                        if (std::abs(studio::lipCut-p.z-depth)>floorLimit) return false;
                        cheek.insert({p.x,p.y,p.z});
                    }
                }
                if (name != "Iris" && name != "Tongue" && name != "Enamel") continue;
                for (unsigned j=draw.firstIndex; j<draw.firstIndex+draw.indexCount; ++j) {
                    const auto id = scene.indices[j];
                    const auto& v = scene.vertices[id];
                    if (name == "Enamel") {
                        if (!(v.uv.x > 0 && v.uv.y >= 0 && v.uv.y <= 1)) return false;
                        if (std::abs(v.tangent.w)!=1) return false;
                        auto& ends = crownEnds[v.tangent.w > 0];
                        if (v.uv.y == 0) ends |= 1;
                        if (v.uv.y == 1) ends |= 2;
                        if (id - actor.firstVertex < actor.rig.vertices.size()) {
                            const auto p = actor.rig.vertices[id - actor.firstVertex].position;
                            if (p.z != v.uv.x) return false;
                        }
                        continue;
                    }
                    const auto p = actor.rig.vertices.at(id-actor.firstVertex).position;
                    if (name == "Tongue") {
                        if (v.uv != glm::vec2(p.z,p.y)) return false;
                        tongue = true;
                        continue;
                    }
                    if (!(std::abs(glm::length(v.normal)-1) < floorLimit)) return false;
                    if (!(v.tangent.w>=0 && v.tangent.w<=1)) return false;
                    const auto axis=vec3(v.tangent);
                    if (!(std::abs(glm::length(axis)-1)<floorLimit)) return false;
                    if (glm::dot(v.normal,axis)<=0 || glm::dot(stage.details.gaze(take.her),axis)<=0)
                        return false;
                    const auto u=v.uv.x-(p.x<0?.5f:0.f);
                    if (!(u>0 && u<.5f && v.uv.y>0 && v.uv.y<1)) return false;
                    leftEye |= p.x > 0;
                    rightEye |= p.x < 0;
                }
            }
            if (cheek.size()!=studio::liningPositions) return false;
            if (!(leftEye && rightEye && tongue)) return false;
            for (auto ends : crownEnds) if (ends != 3) return false;
        }
    }
    stage.place(0, {}, float(width) / height);
    return true;
}

bool weave(Review& stage) {
    const auto& scene=stage.stage.scene;
    const auto atlas=std::ranges::find(scene.textures,"Shirting",&engine::render::Texture::name);
    if (atlas==scene.textures.end() || atlas->format!=engine::render::Format::rgba8) return false;
    if (atlas->height!=atlas->width || 1u<<(atlas->levels-1)!=atlas->width) return false;
    std::size_t n=0;
    for(unsigned x=atlas->width;x;x/=2)n+=4*x*x;
    if (n!=atlas->bytes.size() || atlas->bytes.back()!=255) return false;
    for(int i=1;i<=3;++i)
        if (std::abs(int(atlas->bytes[n-1-i])-128)>int(atlas->levels)) return false;
    const auto index=atlas-scene.textures.begin();
    std::vector<std::pair<unsigned,glm::vec2>> points;
    bool hers=false,his=false;
    for (unsigned d=scene.deform.firstDraw;d<scene.draws.size();++d) {
        const auto& draw=scene.draws[d];
        if (scene.materials[draw.material].albedo!=index) continue;
        hers |= draw.node==stage.take.her.actor.node;
        his |= draw.node==stage.take.runner.actor.node;
        for (unsigned i=draw.firstIndex;i<draw.firstIndex+draw.indexCount;++i) {
            const auto id=scene.indices[i];
            const auto uv=scene.vertices[id].uv;
            if (!std::isfinite(glm::length(uv))) return false;
            points.emplace_back(id,uv);
        }
    }
    stage.place(leapFrame,{.right=true},float(width)/height);
    for (auto [i,uv] : points)
        if (scene.vertices[i].uv!=uv) return false;
    stage.place(0,{},float(width)/height);
    return hers && his;
}

bool shadows(Review& stage) {
    auto sample = [&](Light light, unsigned frame) {
        stage.place(frame, {.light=light}, float(width)/height);
        std::vector<unsigned> result;
        const auto& scene=stage.stage.scene;
        for (const auto& draw : scene.draws) {
            const auto& name=scene.materials[draw.material].name;
            if (name!="portrait" && !name.starts_with("Poplin")) continue;
            for (unsigned i=draw.firstIndex;i<draw.firstIndex+draw.indexCount;++i)
                result.push_back(unsigned(scene.vertices[scene.indices[i]].color.w));
        }
        return result;
    };
    const auto soft=sample(Light::soft,shockFrame);
    const auto edge=sample(Light::edge,shockFrame);
    const auto run=sample(Light::soft,0);
    if (soft.empty() || soft.size()!=edge.size() || soft.size()!=run.size() ||
        soft!=sample(Light::soft,shockFrame)) return false;
    bool shade=false,clear=false,shift=false,move=false;
    for (std::size_t i=0;i<soft.size();++i) {
        // Changing the sun cannot change ambient reach or the source bake.
        if ((soft[i]&65535)!=(edge[i]&65535)) return false;
        const auto ambient=(soft[i]>>8)&255;
        shade |= ambient<255;
        clear |= ambient==255;
        shift |= (soft[i]>>16)!=(edge[i]>>16);
        move |= ambient!=((run[i]>>8)&255);
    }
    stage.place(0, {}, float(width)/height);
    return shade && clear && move && shift;
}

bool floorLighting(const Review& stage) {
    const auto& scene = stage.stage.scene;
    const auto rigid = unsigned(std::ranges::count_if(quay::crossings, [](auto event) {
        return event.prop!=quay::Prop::girder;
    }));
    const auto total = stage.ground.count();
    if (total!=rigid+6) return false;
    unsigned enabled=0;
    for (unsigned i=total;i<scene.deform.firstDraw;++i) {
        const auto& d=scene.draws[i];
        const auto& m=scene.materials[d.material];
        if (m.name!="Setts" && m.name!="Pavers") continue;
        // Receiver bounds are translated in the stage axes.
        if (glm::mat3(scene.nodes[d.node].world)!=glm::mat3(1)) return false;
        enabled|=stage.ground.mask(scene,d);
    }
    if (enabled>>total) return false;
    float bottom=gi::infinity, mesh=gi::infinity;
    for (unsigned j=0;j<total;++j) {
        const auto& volume=scene.nodes[scene.draws[j].node];
        const auto& m=volume.world;
        if (volume.visible || !(m[0].x>=m[1].y && m[1].y>0 && m[2].z==m[1].y)) return false;
        const float y=m[3].y-m[1].y;
        if (y<floorLimit && !(enabled&(1u<<j))) return false;
        if (j>=rigid) bottom=std::min(bottom,y);
    }
    const auto& actor=stage.take.her.actor;
    for(unsigned j=actor.firstDraw;j<actor.firstDraw+actor.drawCount;++j) {
        const auto& draw=scene.draws[j];
        if(scene.materials[draw.material].name!="Rubber") continue;
        for (unsigned i=0;i<draw.indexCount;++i)
            mesh=std::min(mesh,scene.vertices[scene.indices[draw.firstIndex+i]].position.y);
    }
    return std::abs(bottom-mesh)<floorLimit;
}

bool shadowRate(Collar& collar, const rig::Performance& take) {
    if (Collar::tick(0)!=0 || Collar::tick(Collar::samples-1)!=lastFrame) return false;
    auto n=collar.points.size();
    const auto& mesh=take.her.actor.rig.vertices;
    unsigned previous=0;
    for (auto [id,w]:collar.points) {
        if (id>=mesh.size() || id<=previous || !(w>0 && w<=1)) return false;
        previous=id;
        const auto p=mesh[id].position;
        if (p.y>=studio::jawCentre.y || p.y<=studio::collarTop-studio::jawRadius) return false;
    }
    // The last interval may be shorter. Keep both colour bytes intact,
    // hit the two endpoints and sample the middle of every interval.
    auto receiver=std::ranges::max_element(collar.points,{},&Collar::Receiver::fraction);
    if (receiver->fraction!=1) return false;
    collar.points={*receiver};
    std::vector<engine::render::Vertex> vertices(mesh.size());
    auto& tint=vertices[collar.points.front().id].color.w;
    for (unsigned k=0;k<Collar::samples;++k) {
        auto value=static_cast<unsigned char>(k%2 ? 255:0);
        collar.bytes[k]=value;
        collar.bytes[Collar::samples+k]=255-value;
    }
    for (unsigned k=0;k+1<Collar::samples;++k) {
        unsigned a=Collar::tick(k),b=Collar::tick(k+1);
        if (!(a<b && b-a<=Collar::stride)) return false;
        for (bool right:{false,true}) {
            unsigned left=k+(right ? Collar::samples:0);
            unsigned pattern=0x125600;
            for (double t : {0.,.5,1.}) {
                tint=float(pattern|255);
                collar.apply(vertices,a+(b-a)*t,right);
                unsigned expected=unsigned(collar.bytes[left]*(1-t)+collar.bytes[left+1]*t+.5);
                if (unsigned(tint)!=(pattern|expected)) return false;
                tint=float(pattern);
                collar.apply(vertices,a+(b-a)*t,right);
                if (unsigned(tint)!=pattern) return false;
            }
        }
    }
    return n>0;
}

bool fingertips(const Review& stage) {
    const auto& scene = stage.stage.scene;
    for (auto* person : {&stage.take.her, &stage.take.runner}) {
        const auto& actor = person->actor;
        const auto& rig = actor.rig;
        std::set<std::string> edge, bed;
        for (unsigned i = 0; i < rig.influences.size(); ++i) {
            const auto& w = rig.influences[i];
            const auto index = std::ranges::max_element(w.weights) - w.weights.begin();
            const auto bone = rig.bindings[w.bindings[index]].bone;
            const auto& name = rig.bones[bone].name;
            if (!name.ends_with("_03_l") && !name.ends_with("_03_r")) continue;
            const auto& v = scene.vertices[actor.firstVertex + i];
            const auto coverage = (unsigned(v.color.w) >> 8) & 255u;
            if (!(v.tangent.w * rig.vertices[i].tangent.w >= 1)) return false;
            if (coverage <= 255/2) continue;
            const float distance = std::abs(v.tangent.w)-1;
            if (distance < 1) edge.insert(name);
            if (!(distance >= 0 && distance <= 1)) return false;
            if (distance == 1) bed.insert(name);
        }
        for (auto side : {"_03_l", "_03_r"})
            for (auto finger : {"thumb", "index", "middle", "ring", "pinky"}) {
                const auto name = std::string(finger) + side;
                if (!edge.contains(name) || !bed.contains(name)) return false;
            }
    }
    return true;
}

bool contacts(Review& stage) {
    auto& scene = stage.stage.scene;
    const auto palm = [&](std::string_view name) {
        double total = 0;
        unsigned count = 0;
        bool nail = false, palmar = false, dorsal = false, before = false, after = false;
        for (const auto& draw : scene.draws) {
            if (scene.materials[draw.material].name != name) continue;
            for (auto j = draw.firstIndex; j < draw.firstIndex + draw.indexCount; ++j) {
                const auto& v = scene.vertices[scene.indices[j]];
                const auto code = unsigned(v.color.w);
                const auto mask = (code >> 8) & 255u;
                nail |= mask == 255;
                if (name != "portrait" && mask < 127) {
                    const auto phase = std::abs(v.tangent.w) - 1;
                    if (!(phase >= 0 && phase <= 1)) return -1.;
                    before |= phase < .5f;
                    after |= phase > .5f;
                }
                palmar |= (code >> 16) == 255;
                dorsal |= (code >> 16) == 0;
                total += (code & 255u) / 255.;
                ++count;
            }
        }
        if (name != "portrait" && !(nail && palmar && dorsal && before && after)) return -1.;
        return count ? total / count : -1.;
    };
    for (bool right : {false, true}) {
        stage.place(0, {.right = right}, float(width) / height);
        if (!fingertips(stage)) return false;
        const double clasp = palm(right ? "palm-l" : "palm-r");
        const double free = palm(right ? "palm-r" : "palm-l");
        std::cout << "contact=" << clasp << " free=" << free << '\n';
        if (!(0 < clasp && clasp < free && free < 1)) return false;
        if (palm("forearm-l") <= 0 || palm("forearm-r") <= 0 || palm("portrait") <= 0) return false;
    }
    const std::filesystem::path damaged("invalid-visibility.test");
    const auto vertices = stage.take.her.actor.rig.vertices.size() + stage.take.runner.actor.rig.vertices.size();
    Collar collar(scene,stage.take);
    const auto expected = Visibility::code.size() + vertices * 2 * Visibility::frames.size() + collar.size();
    if (!shadowRate(collar,stage.take)) return false;
    for (auto n : {Visibility::code.size(), expected-1, expected}) {
        std::ofstream(damaged, std::ios::binary).seekp(n - 1).put(0);
        bool rejected = false;
        try {
            Visibility sample(damaged, stage.take, damaged, scene);
        } catch (const std::runtime_error&) {
            rejected = true;
        }
        std::filesystem::remove(damaged);
        if (!rejected) return false;
    }
    // A correct visibility file may be paired with an old or truncated mask.
    const std::filesystem::path ao("valid-visibility.test");
    const std::filesystem::path masks("invalid-hands.test");
    std::ofstream(ao, std::ios::binary).write(Visibility::code.data(), Visibility::code.size())
         .seekp(expected - 1).put(0);
    for (auto n : {Visibility::code.size(), vertices * 2 + 8 + 32}) {
        std::ofstream(masks, std::ios::binary).seekp(n - 1).put(0);
        try {
            Visibility sample(ao, stage.take, masks, scene);
            return false;
        } catch (const std::runtime_error&) {}
    }
    // A mask with the right size and header but no supported nail
    // surface cannot define a local frame for the distal phalanx.
    std::fstream(masks, std::ios::in | std::ios::out | std::ios::binary).write("HMHMSK01", 8);
    try {
        Visibility sample(ao, stage.take, masks, scene);
        return false;
    } catch (const std::runtime_error&) {}
    std::filesystem::remove(masks);
    std::filesystem::remove(ao);
    stage.place(0, {}, float(width) / height);
    return true;
}
} // namespace

int main(int argc, char** argv) try {
    if (argc < 2) return 1;
    const bool full = argc > 2;
    for (bool paris : {false, true}) {
        Track track(false);
        Review stage(track, argv[1], paris);
        if (!paris && !contacts(stage)) return 13;
        if (!volume(stage.guides)) return 22;
        if (!ribbons(track.scene,stage.guides)) return 33;
        if (!paris && !shortGroup(stage,argv[1])) return 34;
        if (!paris && !features(stage)) return 23;
        if (!paris && !shadows(stage)) return 24;
        if (!paris && !weave(stage)) return 26;
        const auto& scene = track.scene;
        if (paris != (stage.quay.sky >= 0) || paris != (stage.field.width > 0)) return 14;
        if (paris) {
            if (stage.field.width != 4 * gi::grid::atlasSize) return 15;
            const auto& skyMap = scene.textures.at(stage.quay.sky);
            if (skyMap.name != "Sky radiance" || !scene.instanceRuns) return 16;
            for (unsigned t:{leapFrame, slideFrame, joyFrame, 0u}) {
                stage.place(t, {}, float(width)/height);
                if (!floorLighting(stage)) return 27;
            }
            const auto barrel = std::ranges::find(scene.nodes, "Pass-0", &engine::render::Node::name);
            if (barrel == scene.nodes.end()) return 17;
            const float z = barrel->world[3].z;
            stage.place(1, {}, float(width) / height);
            if (std::abs(barrel->world[3].z - z - rig::course(1).metres) > floorLimit) return 18;
            stage.place(0, {}, float(width) / height);
        }
        for (const auto& v : scene.vertices)
            if (!std::isfinite(glm::length(v.normal))) return 2;
        for (const auto i : scene.indices) if (i >= scene.vertices.size()) return 3;
        if (std::ranges::any_of(scene.nodes, [](const auto& n) { return n.name == "Capsule"; })) return 4;
        if (!optics(stage)) return 31;
        if (!filaments(scene.textures.back()) || stage.guides.parting().size() <= hair::cfg::guides) return 10;
        const auto& hairDraw=scene.draws.back();
        for (unsigned i=hairDraw.firstIndex; i<hairDraw.firstIndex+hairDraw.indexCount; ++i) {
            const auto& v=scene.vertices[scene.indices[i]];
            if (!(v.uv.x>0 && v.uv.x<1 && v.uv.y>0 && v.uv.y<1)) return 25;
            if (!std::isfinite(glm::length(v.tangent)) || glm::any(glm::lessThan(v.position,hairDraw.minimum))
                || glm::any(glm::greaterThan(v.position,hairDraw.maximum))) return 21;
        }
        std::vector<vec3> previous;
        const auto tail = std::span(scene.vertices).subspan(scene.deform.firstVertex);
        for (const auto& v : tail) previous.push_back(v.position);
        stage.place(1, {}, float(width) / height);
        for (unsigned i = 0; i < tail.size(); ++i)
            if (vec3(tail[i].color) != previous[i] || tail[i].color.w < 0 || tail[i].color.w > 0xffffff)
                return 11;
        stage.stationary();
        for (const auto& v : tail)
            if (vec3(v.color) != v.position) return 12;
        for (bool right : {false, true}) {
            glm::vec2 low(1), high(0);
            const auto frames = full ? lastFrame : 0u;
            for (unsigned f = 0; f <= frames; ++f) {
                const auto camera = stage.place(f, {.right = right}, float(width) / height);
                if (!lashContact(stage)) return 32;
                if (paris && !floorLighting(stage)) return 27;
                const auto screen = camera.project(stage.grip);
                if (!screen || !screen->inside) return 5;
                low = glm::min(low, screen->uv);
                high = glm::max(high, screen->uv);
                if (f && f != shockFrame && f != panicFrame && f != leapFrame &&
                    f != slideFrame && f != joyFrame && f != smileFrame) continue;
                if (!locks(stage)) return 30;
                for (const auto view : {View::eyes, View::grip, View::palm, View::face,
                                        View::front, View::angle, View::rear, View::side}) {
                    for (const float aspect : {float(width)/height, float(height)/width}) {
                        const auto cam = stage.place(f, {.view = view, .right = right}, aspect);
                        if (!cam.valid()) return 6;
                        const bool body = view == View::side || view == View::angle || view == View::front ||
                                          view == View::rear;
                        const float expected = paris && body ? studio::studioRadius - float(config::link) :
                                                               studio::nearPlane;
                        if (cam.nearClip != expected) return 28;
                        if (paris && body) {
                            // The near plane must also clear every groom strip.
                            const auto& m = scene.nodes[hairDraw.node].world;
                            const auto axis = glm::transpose(glm::mat3(m)) * cam.forward;
                            const float depth = glm::dot(cam.forward, vec3(m[3]) - cam.eye);
                            for (unsigned k=0; k<hairDraw.indexCount; ++k) {
                                const auto id = scene.indices[hairDraw.firstIndex+k];
                                if (glm::dot(axis,scene.vertices[id].position) + depth <= expected) return 29;
                            }
                        }
                        if (view == View::eyes || view == View::grip || view == View::palm) {
                            auto grip = cam.project(stage.grip);
                            if (!grip || !grip->inside) return 7;
                            continue;
                        }
                        if (scene.nodes[stage.take.runner.actor.node].visible) return 8;
                        if (view == View::face) continue;
                        const auto& actor = stage.take.her.actor;
                        const auto& world = scene.nodes[actor.node].world;
                        for (unsigned j = 0; j < actor.rig.vertices.size(); ++j) {
                            const auto p = scene.vertices[actor.firstVertex + j].position;
                            const auto projected = cam.project(vec3(world * glm::vec4(p, 1)));
                            if (!projected || !projected->inside) {
                                std::cerr << "crop frame=" << f << " view=" << int(view)
                                          << " aspect=" << aspect << " vertex=" << j << '\n';
                                return 9;
                            }
                        }
                    }
                }
            }
            std::cout << "paris=" << paris << " right=" << right << " grip=" << low.x << ".."
                      << high.x << ", " << low.y << ".." << high.y << '\n';
        }
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
