#include "render/gi/day.hpp"
#include "world/paris.hpp"
#include "daylight.hpp"
#include <cmath>
#include <numbers>
#include <iostream>

using namespace hmh::gi;

int main(int argc, char** argv) try {
    if (argc != 2)
        return 1;
    engine::render::Scene scene;
    hmh::quay::Paris set;
    set.load(scene, argv[1]);
    Hemisphere sky(scene.textures.at(set.sky));
    const auto disc = sky.sample(sunlight());
    if (disc.x <= sky.sample({0, 1, 0}).x || !(disc.x > disc.y && disc.y > disc.z))
        return 2;
    const double step = 2 * std::numbers::pi / sky.width;
    glm::dvec3 open{};
    for (unsigned y = 0; y < sky.height; ++y) {
        const double colatitude = step * (y + .5);
        const double solid = step * step * std::sin(colatitude);
        for (unsigned x = 0; x < sky.width; ++x) {
            const auto l = solid * glm::dvec3(sky.pixels[y * sky.width + x]);
            open += std::cos(colatitude) * l;
        }
    }
    // The full image and separate emitters must give the same total on
    // a horizontal plane up to the half-texel footprint of the scaled EXR.
    const auto expected = glm::dvec3(day::horizontal + day::diffuse);
    const auto relative = glm::abs(open / expected - 1.);
    std::cout << "horizontal " << open.x << ", " << open.y << ", " << open.z << " relative error "
              << relative.x << ", " << relative.y << ", " << relative.z << '\n';
    if (glm::any(glm::greaterThan(relative, glm::dvec3(step / 2))))
        return 3;
    const auto range = day::direct * std::sin(glm::radians(day::exclusion));
    if (glm::any(glm::greaterThan(glm::abs(day::horizontal - day::direct * sunlight().y), range)))
        return 6;
    // Sky reduction must preserve radiant energy even in the polar rows.
    const auto integral = [](const Hemisphere& h) {
        const double arc = 2 * std::numbers::pi / h.width;
        glm::dvec3 sum{};
        for (unsigned y = 0; y < h.height; ++y) {
            const double area = arc * (std::cos(y * arc) - std::cos((y + 1) * arc));
            for (unsigned x = 0; x < h.width; ++x)
                sum += area * glm::dvec3(h.pixels[x + y * h.width]);
        }
        return sum;
    };
    const auto before = integral(sky);
    const auto after = integral(sky.reduce());
    if (glm::any(glm::greaterThan(glm::abs(after / before - 1.),
                                  glm::dvec3(std::numeric_limits<float>::epsilon()))))
        return 7;
    const SolarDisc emitter(sky);
    const auto openSun = emitter.visible(Bvh({}), {});
    const float summation = float(emitter.samples.size()) * std::numeric_limits<float>::epsilon();
    if (emitter.samples.empty() || glm::any(glm::lessThan(openSun, vec3(1 - summation))))
        return 8;
    // A large vertical flag in front of the sun removes every ray.
    Bvh flag({{{-2, -2, -1}, {0, 2, -1}, {2, -2, -1}}});
    if (emitter.visible(flag, {}) != vec3(0))
        return 9;
    auto light = std::move(sky).split();
    const auto fringe = light.diffuseSky(light.sun, std::numbers::pi_v<float> / transport::paths);
    if (!(fringe.r > 0 && fringe.r < disc.r) || light.diffuseSky({0, -1, 0}, 1) != vec3(0))
        return 10;
    if (light.sky(light.sun) != vec3(0) || light.sky({0, -1, 0}) != vec3(0))
        return 4;
    Tracer empty({}, light);
    if (empty.radiance({}, light.sun, 0) != vec3(0))
        return 5;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
