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
    auto light = std::move(sky).split();
    if (light.sky(light.sun) != vec3(0) || light.sky({0, -1, 0}) != vec3(0))
        return 4;
    Tracer empty({}, light);
    if (empty.radiance({}, light.sun, 0) != vec3(0))
        return 5;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
