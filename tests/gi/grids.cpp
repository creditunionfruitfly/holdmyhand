#include "render/gi/road.hpp"
#include <glm/packing.hpp>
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
    // Test the whole ground field in the actual bake. Every section
    // includes both lit pavement and receivers next to furniture.
    for (unsigned strip = 0; strip < 6; ++strip) {
        float high = 0, low = 1;
        for (unsigned y = 0; y < g::stripRows; ++y)
            for (unsigned x = 0; x < g::contactColumns; ++x) {
                const unsigned z = strip * (g::stripRows - 1) + y;
                const float access = g::readContact(atlas, x, z);
                if (!(access >= 0 && access <= 1))
                    return 9;
                low = std::min(low, access);
                high = std::max(high, access);
            }
        if (high != 1 || low >= .5f)
            return 10;
    }
    const auto readField = [&](unsigned tile, unsigned x, unsigned y) {
        const auto i = g::ibl::channel(g::atlasSize, tile, 1 + g::reachSide + x, 1 + g::reachSide + y);
        return glm::unpackHalf2x16(atlas.rgba16f.at(i)).x;
    };
    bool sunlit = false, partial = false, shade = false, openings = false;
    for (unsigned x = 0; x < g::reachSide; ++x) {
        float previous = 0;
        for (unsigned y = 0; y < g::reachSide; ++y) {
            const float energy = readField(9, x, y);
            if (energy > 1)
                return 13;
            sunlit |= energy == 1;
            shade |= energy == 0;
            partial |= energy > 0 && energy < 1;
            if (y >= g::integralSide) {
                // One new hit at most per increment of the vertical integral.
                float current = readField(8, x, y);
                if (current < previous || current > previous + 1 || (y == g::integralSide && current != 0))
                    return 14;
                previous = current;
            }
        }
        openings |= previous > 0 && previous < g::archIntervals;
    }
    if (!(sunlit && partial && shade && openings))
        return 15;
    // Decode the final atlas independently of the baker. Verify every
    // overlap (including RG and GB transitions) and every coarse sample
    // against the box average on the fine lattice.
    const auto component = [&](auto address, unsigned k) {
        return glm::unpackHalf2x16(atlas.rgba16f.at(address + k)).x;
    };
    constexpr float tolerance = 1.f / 1024;
    std::vector<float> road(g::roadPixels);
    float lo = 1, hi = 0;
    for (unsigned strip = 0; strip < 3 * g::roadTiles; ++strip)
        for (unsigned row = 0; row < g::integralSide; ++row)
            for (unsigned i = 0; i < g::integralSide; ++i) {
                const auto k = strip % 3;
                const float v = component(g::roadAddress(strip / 3, i, row), k);
                const float visibility = k == 0 ? 2 * v - 1 : k == 1 ? 2 * v : v;
                auto& stored = road.at((strip * (g::integralSide - 1) + row) * g::integralSide + i);
                if (!(visibility >= 0 && visibility <= 1))
                    return 16;
                if (strip && row == 0 && std::abs(stored - visibility) > tolerance)
                    return 17;
                stored = visibility;
                lo = std::min(lo, stored);
                hi = std::max(hi, stored);
            }
    if (lo != 0 || hi != 1)
        return 18;
    for (auto level : g::reductions)
        for (unsigned k = 0; k < 3; ++k)
            for (unsigned j = 0; j <= level.intervals(); ++j)
                for (unsigned i = 0; i < level.columns(); ++i) {
                    double sum = 0;
                    int centre = int((j + level.intervals() * k) * level.along);
                    const int radius = int(level.along / 2);
                    for (int q = centre - radius; q <= centre + radius; ++q) {
                        const auto z = std::clamp(q, 0, int(g::roadSteps));
                        for (unsigned x = i * level.across; x < (i + 1) * level.across; ++x)
                            sum += road.at(z * g::integralSide + x);
                    }
                    const float actual = component(level.address(i, j), k);
                    if (!(std::abs(sum / (level.across * level.along) - actual) <= tolerance))
                        return 19;
                }
    auto temp = g::allocate();
    // A completely open plane gives unit access.
    const float r = g::riverClearance;
    const vec3 deckPoint(g::pavementX, 0, -g::start.z);
    const auto plate = [&](float y) {
        return Triangle{deckPoint + vec3(-r, y, -r), deckPoint + vec3(0, y, r), deckPoint + vec3(r, y, -r)};
    };
    g::contactRow(temp, Bvh({plate(0)}), 0);
    if (g::readContact(temp, 0, 0) != 1)
        return 11;
    // A board above the ray origin but still within one probe spacing.
    g::contactRow(temp, Bvh({plate(0), plate(2 * g::start.y)}), 0);
    // Intersect the infinite plane analytically. The test triangle
    // covers the entire hemisphere out to the probe spacing.
    double weighted = 0, area = 0;
    for (unsigned i = 0; i < transport::paths / 2; ++i) {
        const double cosine = 1 - (2 * i + 1.) / transport::paths;
        const auto t = std::min(1., (2 * g::start.y - transport::offset) / (cosine * g::stepMetres));
        area += cosine;
        weighted += cosine * t * t * (3 - 2 * t);
    }
    // At most half a half-precision step in [0.5,1], then unpack red.
    if (std::abs(g::readContact(temp, 0, 0) - weighted / area) > 1. / 2048)
        return 12;
    Probe p{};
    for (unsigned i = 0; i < p.size(); ++i)
        p[i] = vec3(float(i), .5f, i ? -1.f : 0.f);
    g::store(temp, p, g::nx - 1, g::ny - 1, g::nz - 1);
    if (g::read(temp, g::nx - 1, g::ny - 1, g::nz - 1) != p)
        return 6;
    // Emulate a deck over the reflection probe. Catch a regression even
    // if the pack has not yet been regenerated after moving a barge.
    const auto origin = vec3(g::water.x, g::water.y + g::stepMetres, -g::water.z);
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
