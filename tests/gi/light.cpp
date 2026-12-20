#include "render/gi/trace.hpp"
#include <iostream>
#include <numbers>
#include <stdexcept>

using namespace hmh::gi;
constexpr auto pi = std::numbers::pi_v<float>;
const auto sky = [](vec3) { return vec3(1); };

std::vector<Triangle> box(vec3 rho, vec3 light) {
    std::vector<Triangle> room;
    for (unsigned k = 0; k < 3; ++k)
        for (float sign : {-1.f, 1.f}) {
            vec3 p{}, u{}, v{};
            p[k] = sign;
            u[(k + 1) % 3] = 1;
            v[(k + 2) % 3] = 1;
            room.push_back({p - u - v, p + u - v, p + u + v, rho, light});
            room.push_back({p - u - v, p - u + v, p + u + v, rho, light});
        }
    return room;
}
int main() try {
    const Tracer empty({}, {.sky = sky});
    const auto white = project(empty.trace({}));
    for (auto n : directions())
        if (evaluate(white, n) != vec3(pi))
            return 1;
    const vec3 up{0, 1, 0};
    const Triangle ground{{-1, 0, -1}, {1, 0, -1}, {0, 0, 1}, vec3(.5f)};
    const Lighting day{up, vec3(pi), sky};
    const Tracer lit({ground}, day);
    // Albedo * (sun / pi + uniform sky), secondaries all escape.
    const auto r = lit.radiance(up, -up, 0);
    if (glm::distance(r, vec3(1)) > std::numeric_limits<float>::epsilon())
        return 2;
    Triangle roof = ground;
    for (auto p : {&roof.a, &roof.b, &roof.c})
        p->y = 2;
    // With one scattering event a black ceiling and black sky return zero.
    const auto black = [](vec3) { return vec3(0); };
    roof.reflectance = {};
    if (Tracer({ground, roof}, {up, vec3(pi), black}).radiance(up, -up, 0) != vec3(0))
        return 3;
    const auto room = box(vec3(.5f), vec3(1));
    const Tracer walls(room, {.sky = black});
    const auto samples = walls.trace({});
    if (samples != walls.trace({}))
        return 4;
    // Constant emission on every wall. Each extra bounce adds half the
    // preceding contribution. Check the combined area and BSDF estimator.
    const unsigned count = transport::paths * transport::paths;
    glm::dvec3 mean{};
    for (unsigned i = 0; i < count; ++i)
        mean += glm::dvec3(walls.radiance({}, directions()[i % transport::paths], i));
    mean /= double(count);
    const double expected = 2 - std::ldexp(1., -int(transport::bounces));
    std::cout << "box=" << mean.x << " expected=" << expected << '\n';
    if (std::abs(mean.x - expected) > expected / std::sqrt(double(count)))
        return 5;
    const Tracer colours({}, {.sky = [](vec3 d) { return vec3(1 + d.y, 1, 1 - d.y); }});
    const auto probe = project(colours.trace({}));
    const auto zenith = evaluate(probe, up), nadir = evaluate(probe, -up);
    if (zenith.r <= zenith.b || nadir.r >= nadir.b || zenith.g != pi || nadir.g != pi)
        return 6;
    // A bright point and an off-axis quadrupole must stay nonnegative
    // between samples, without changing the mean or creating a colour cast.
    Probe pulse{};
    pulse[0] = vec3(1);
    pulse[1] = {2, 1, 0};
    pulse[5] = {0, 0, 4};
    const float w = dering(pulse);
    if (!(w > 0 && w <= .5f && pulse[0] == vec3(1) && pulse[1].g == w))
        return 7;
    for (auto n : directions()) {
        if (glm::any(glm::lessThan(evaluate(pulse, n), vec3(0))))
            return 8;
    }
    for (unsigned i = 0; i < transport::paths; ++i) {
        Bundle one{};
        one[i] = vec3(1);
        const auto spike = project(one);
        for (auto n : directions())
            if (evaluate(spike, n).x < 0)
                return 9;
    }
    try {
        Bundle bad{};
        bad[0].x = infinity;
        project(bad);
        return 10;
    } catch (const std::invalid_argument&) {
    }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
