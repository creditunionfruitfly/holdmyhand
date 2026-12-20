#include "render/gi/grids.hpp"
#include <fstream>
#include <iostream>

using namespace hmh::gi;
namespace g = hmh::gi::grid;
int main(int argc, char** argv) try {
    if (argc != 2)
        return 1;
    const auto atlas = g::load(argv[1]);
    if (atlas.width != 4 * g::atlasSize)
        return 3;
    const auto sky = [](const auto& atlas, unsigned x, unsigned y, unsigned z) {
        return evaluate(g::read(atlas, x, y, z), {0, 1, 0});
    };
    const auto lit = sky(atlas, g::nx / 2, g::ny / 2, 0);
    unsigned changes = 0;
    for (unsigned z = 0; z < g::nz; ++z)
        for (unsigned x = 0; x < g::nx; ++x) {
            const auto colour = sky(atlas, x, 0, z);
            if (glm::any(glm::lessThan(colour, vec3(0))))
                return 4;
            if (colour != lit)
                ++changes;
        }
    if (lit.x <= 0 || !changes)
        return 5;
    auto temp = g::allocate();
    Probe p{};
    for (unsigned i = 0; i < p.size(); ++i)
        p[i] = vec3(float(i), .5f, i ? -1.f : 0.f);
    g::store(temp, p, g::nx - 1, g::ny - 1, g::nz - 1);
    if (g::read(temp, g::nx - 1, g::ny - 1, g::nz - 1) != p)
        return 6;
    // Emulate a deck over the reflection probe. Catch a regression even
    // if the pack has not yet been regenerated after moving a barge.
    const auto origin = vec3(g::water.x, g::water.y + g::stepMetres, -g::water.z);
    const float r = g::riverClearance;
    const Triangle deck{origin + vec3(-r, 0, -r), origin + vec3(0, 0, r), origin + vec3(r, 0, -r)};
    const Tracer obstructed({deck}, {{0, 1, 0}, {}, [](vec3) { return vec3(0); }});
    try {
        g::reflections(temp, obstructed, true);
        return 8;
    } catch (const std::runtime_error& error) {
        if (!std::string_view(error.what()).starts_with("River reflection probe"))
            throw;
    }
    auto bytes = engine::materials::encodeEnvironment(atlas);
    bytes.back() ^= std::byte(1);
    try {
        (void)engine::materials::decodeEnvironment(bytes);
        return 7;
    } catch (const std::invalid_argument&) {
    }
    std::cout << g::samples << " irradiance probes, " << g::rows * g::width << " static depth samples\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
