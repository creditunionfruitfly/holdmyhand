#include "iris.hpp"
#include "gi/flood.hpp"
#include "gi/ice.hpp"
#include "temple-config.hpp"
#include <glm/packing.hpp>
#include <cstring>
#include <stdexcept>

namespace hmh::iris {
using namespace engine::render;
namespace {
constexpr unsigned fine = size * 2;
float det(vec2 a, vec2 b) {
    return a.x * b.y - a.y * b.x;
}
struct Sample {
    vec2 point;
    vec3 colour;
};

// Rasterise the artist's rings once. Keep the contrast of the collarette
// and the original gradient under the upper lid down to the smallest mip.
void paint(std::vector<vec3>& pixels, Sample a, Sample b, Sample c) {
    const vec2 u = b.point - a.point, v = c.point - a.point;
    const float area = det(u, v);
    if (area == 0)
        return;
    const auto low = glm::floor(glm::min(a.point, glm::min(b.point, c.point)));
    const auto high = glm::ceil(glm::max(a.point, glm::max(b.point, c.point)));
    for (unsigned y = unsigned(low.y); y < unsigned(high.y); ++y)
        for (unsigned x = unsigned(low.x); x < unsigned(high.x); ++x) {
            const auto p = vec2(x, y) + .5f - a.point;
            const float r = det(p, v) / area, s = det(u, p) / area;
            if (r >= 0 && s >= 0 && r + s <= 1)
                pixels[y * 2 * fine + x] = a.colour * (1 - r - s) + b.colour * r + c.colour * s;
        }
}

Texture mipChain(std::vector<vec3> pixels) {
    Texture t{"Iris pigment", size * 2, size, 0, Format::rgba16f, {}};
    unsigned w = fine * 2, h = fine;
    do {
        unsigned dest = 0;
        const unsigned row = h > 1 ? w : 0;
        for (unsigned y = 0; y < h; y += 2)
            for (unsigned x = 0; x < w; x += 2) {
                const unsigned k = w * y + x;
                const auto p = (pixels[k] + pixels[k + 1] + pixels[k + row] + pixels[k + row + 1]) * .25f;
                pixels[dest++] = p;
                const std::uint32_t rgba[]{glm::packHalf2x16({p.r, p.g}), glm::packHalf2x16({p.b, 1})};
                const auto start = t.bytes.size();
                t.bytes.resize(start + sizeof(rgba));
                std::memcpy(t.bytes.data() + start, rgba, sizeof(rgba));
            }
        ++t.levels;
        w /= 2;
        h = std::max(1u, h / 2);
    } while (w > 1);
    return t;
}
} // namespace

void prepare(Scene& scene, const rig::Performer& her) {
    const auto& actor = her.actor;
    const auto vertex = [&](unsigned i) {
        const auto& v = actor.rig.vertices.at(scene.indices.at(i) - actor.firstVertex);
        const bool right = v.position.x < 0;
        const vec2 p = vec2(v.position) - vec2(studio::eyeCentre) * vec2(right ? -1 : 1, 1);
        if (!(glm::length(p) < studio::cornealRadius))
            throw std::runtime_error("Iris beyond the optical cap");
        return Sample{tile(p, right) * vec2(2 * fine, fine), vec3(v.color)};
    };
    std::vector<vec3> pixels(2 * fine * fine, vec3(0));
    const auto index = int(scene.textures.size());
    for (unsigned i = actor.firstDraw; i < actor.firstDraw + actor.drawCount; ++i) {
        const auto& d = scene.draws.at(i);
        auto& m = scene.materials.at(d.material);
        if (m.name != "Iris")
            continue;
        if (d.indexCount % 3 || (m.albedo >= 0 && m.albedo != index))
            throw std::runtime_error("Unexpected iris material or geometry");
        for (auto j = d.firstIndex; j < d.firstIndex + d.indexCount; j += 3)
            paint(pixels, vertex(j), vertex(j + 1), vertex(j + 2));
        m.albedo = index;
    }
    scene.textures.push_back(mipChain(std::move(pixels)));
}
namespace {
float luminance(vec3 p) {
    using namespace gi::transport;
    return float(p.x * red + p.y * green + p.z * blue);
}
// Read L0 (spherical mean of cosine-convolved incident light) along
// the same route and in the same atlas as the skin shader. A gaze
// change or one specular glint must not pump the pupil.
enum class Region { river, clock, desert, city, beach, creek, landing, shelf };
float ambient(const gi::grid::Environment& atlas, vec3 at,Region area) {
    const bool inside=area==Region::clock, outside=area==Region::desert;
    const bool city=area==Region::city, coast=area==Region::beach;
    const auto inland=area==Region::creek;
    const auto pier=area==Region::landing;
    const bool shelf=area==Region::shelf;
    namespace ice=gi::frost;
    namespace night=gi::night;
    namespace bush=gi::ember;
    namespace beach=gi::tide;
    namespace quay=gi::grid;
    namespace lock=gi::flood;
    namespace sand=gi::erg;
    namespace rain=gi::neon;
    const glm::uvec3 count=shelf ? glm::uvec3(ice::nx,ice::ny,ice::nz) :
                            pier ? glm::uvec3(night::nx,night::ny,night::nz) :
                            inland ? glm::uvec3(bush::nx,bush::ny,bush::nz) :
                            coast ? glm::uvec3(beach::nx,beach::ny,beach::nz) :
                            city ? glm::uvec3(rain::nx,rain::ny,rain::nz) :
                            outside ? glm::uvec3(sand::nx,sand::ny,sand::nz) : inside ? glm::uvec3(lock::nx,lock::ny,lock::nz)
                                  : glm::uvec3(quay::nx,quay::ny,quay::nz);
    const auto offset=shelf ? ice::start : pier ? night::start : inland ? bush::start : coast ? beach::start : city ? rain::start : outside ? sand::start : inside ? lock::start : quay::start;
    const auto pitch=shelf ? ice::steps : pier ? night::steps : inland ? bush::steps : coast ? beach::steps : city ? rain::steps : outside ? sand::steps : inside ? lock::steps : vec3(quay::stepMetres);
    const auto r=glm::clamp((at-offset)/pitch,vec3(0),vec3(count-1u));
    const auto a=glm::min(glm::uvec3(r),count-2u);
    const auto f=r-vec3(a);
    const auto mean=[&](unsigned x,unsigned y,unsigned z) {
        if(shelf) return ice::ambient(atlas,x,y,z);
        if(area==Region::river) return quay::read(atlas,x,y,z)[0];
        const auto i=pier ? night::address(0,z,x,y) : inland ? bush::address(0,x,y,z) : coast ? beach::address(0,z,x+y*beach::nx) :
            city ? rain::address(rain::left+z,rain::top+x+y*rain::nx) :
            outside ? sand::address(0,z,x+y*sand::nx) : lock::address(lock::bandColumn(0)+z,x+y*lock::nx);
        vec3 colour;
        for(unsigned c=0;c<3;++c) colour[c]=glm::unpackHalf2x16(atlas.rgba16f.at(i+c)).x;
        return inside ? colour*lock::dayGain : colour;
    };
    const auto row=[&](unsigned y,unsigned z) { return glm::mix(mean(a.x,y,z),mean(a.x+1,y,z),f.x); };
    const auto plane=[&](unsigned z) { return glm::mix(row(a.y,z),row(a.y+1,z),f.y); };
    return luminance(glm::mix(plane(a.z),plane(a.z+1),f.z))/std::numbers::pi_v<float>;
}
} // namespace

float diameter(float ratio) {
    using namespace studio::pupil;
    // With fixed field area, divide the Stanley-Davies equation by
    // the value at rest to eliminate the unknown absolute luminance.
    const float k = (dark - rest) / (rest - bright);
    const float q = k * std::pow(std::max(ratio, 0.f), exponent);
    return bright + (dark - bright) / (1 + q);
}
vec2 focus(vec2 p, float opening) {
    // Move the collarette with the pupil. The dark outer rim stays put.
    const float outer = studio::irisRadius;
    const float r = glm::length(p), inner = opening * .5f, bind = studio::pupil::rest * .5f;
    if (r <= inner)
        return p * (bind / inner);
    return p * (glm::mix(bind, outer, (r - inner) / (outer - inner)) / r);
}
Adaptation::Adaptation(const gi::grid::Environment& field,bool journey,bool desert,bool city,bool coast,bool inland,bool river,bool ice)
    :byFrame(ice ? unsigned(polar::finishFrame)+2 : river ? unsigned(neva::finishFrame)+2 : inland ? unsigned(australia::finishFrame)+2 : coast ? unsigned(miami::finishFrame)+2 :
             city ? unsigned(tokyo::finishFrame)+2 : desert ? unsigned(sahara::finishFrame)+2 : journey ? unsigned(temple::finishFrame)+2 : config::lastFrame+1) {
    using namespace studio::pupil;
    if (field.rgba16f.empty()) {
        std::ranges::fill(byFrame,rest);
        return;
    }
    const float reference = luminance(skyColour) * skyIntensity;
    constexpr int lag = int(onset * config::hz + .5f);
    constexpr int end = int(minimum * config::hz + .5f);
    constexpr float openingStep = (dark - bright) / (recovery * config::hz);
    static_assert(lag >= 0 && end > lag && dark < 2 * studio::irisRadius && bright > 0 && bright < rest &&
                  rest < dark);
    // Integrate on the authored timeline before releasing the CPU atlas.
    // This is an optical cue only, independent of the runtime frame rate.
    std::vector<float> target(byFrame.size());
    for (int i = 0; i < int(target.size()); ++i) {
        const auto [lane, metres] = rig::course(i);
        const vec3 eye{-float(lane),studio::eyeCentre.y,float(metres+config::link)};
        // Integrate the broad entrance light. The narrow ripple in the
        // paving is deliberately excluded from the adaptation stimulus.
        const float weight=journey ? glm::smoothstep(float(temple::start),float(temple::end),eye.z) : 0.f;
        const float street=weight<1 ? ambient(field,eye,Region::river) : 0.f;
        const float chamber=weight>0 ? ambient(field,eye,Region::clock) : 0.f;
        const float sand=desert ? gi::erg::phase(eye.z) : 0.f;
        const auto flux=glm::mix(glm::mix(street,chamber,weight),
                                 sand>0 ? ambient(field,eye,Region::desert) : 0.f,sand);
        const auto rain=city ? gi::neon::phase(eye.z) : 0.f;
        const auto dusk=rain>0 ? glm::mix(flux,ambient(field,eye,Region::city),rain) : flux;
        const auto tide=coast ? gi::tide::phase(eye.z) : 0.f;
        const auto surf=tide>0 ? glm::mix(dusk,ambient(field,eye,Region::beach),tide) : dusk;
        const auto duskWeight=inland ? gi::ember::phase(eye.z) : 0.f;
        const auto outback=duskWeight>0 ? glm::mix(surf,ambient(field,eye,Region::creek),duskWeight) : surf;
        const auto june=river ? gi::night::phase(eye.z) : 0.f;
        const auto pier=june>0 ? glm::mix(outback,ambient(field,eye,Region::landing),june) : outback;
        const auto day=ice ? gi::frost::phase(eye.z) : 0.f;
        const auto totalFlux=day>0 ? glm::mix(pier,ambient(field,eye,Region::shelf),day) : pier;
        target[i] = diameter(totalFlux / reference);
        float total = 0;
        for (int delay = lag; delay <= end; ++delay)
            total += target[std::max(i - delay, 0)];
        const float average = total / (end - lag + 1);
        byFrame[i] = i ? std::min(average, byFrame[i - 1] + openingStep) : target[0];
    }
}
float Adaptation::at(double tick) const {
    const auto end=unsigned(byFrame.size()-1);
    const double t=std::clamp(tick,0.,double(end));
    const auto k=std::min(unsigned(t),end-1);
    return glm::mix(byFrame[k], byFrame[k + 1], float(t - k));
}
} // namespace hmh::iris
