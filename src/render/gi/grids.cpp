#include "grids.hpp"
#include <engine/materials/probes.hpp>
#include <algorithm>
#include <glm/packing.hpp>
#include <stdexcept>
#include <fstream>

namespace hmh::gi::grid {
namespace ibl = engine::materials::ibl;
namespace {
constexpr unsigned inner = reflectionSize - 2;
static_assert(nz * 3 <= side && nx * ny * 3 <= side && inner * 4 <= side);
static_assert(Probe{}.size() == 9);

std::size_t address(unsigned x, unsigned y, unsigned z, unsigned k) {
    const auto i = z + nz * (k % 3), j = y * nx + x + nx * ny * (k / 3);
    return ibl::channel(atlasSize, 10, 1 + i, 1 + j);
}
} // namespace

Environment load(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    const std::size_t size = 16 + 8 * 12 * atlasSize * atlasSize;
    if (!file || file.tellg() != std::streamoff(size))
        throw std::runtime_error("Missing or incomplete daylight pack");
    std::vector<std::byte> bytes(size);
    if (!file.seekg(0).read(reinterpret_cast<char*>(bytes.data()), std::streamsize(bytes.size())))
        throw std::runtime_error("Cannot read daylight pack");
    return engine::materials::decodeEnvironment(bytes);
}

Environment allocate() {
    Environment out{4 * atlasSize, 3 * atlasSize, std::vector<std::uint16_t>(48 * atlasSize * atlasSize)};
    for (std::size_t i = 3; i < out.rgba16f.size(); i += 4)
        out.rgba16f[i] = 0x3c00;
    return out;
}

vec3 location(unsigned x, unsigned y, unsigned z) {
    const auto at = start + stepMetres * vec3(x, y, z);
    return {at.x, at.y, -at.z};
}

void store(Environment& out, const Probe& p, unsigned x, unsigned y, unsigned z) {
    for (unsigned k = 0; k < p.size(); ++k) {
        const vec3 value = p[k] + (k == 0 ? 0.f : coefficientBias);
        if (!glm::all(glm::greaterThanEqual(value, vec3(0))) || !glm::all(glm::lessThan(value, vec3(65504))))
            throw std::runtime_error("Probe out of range at " + std::to_string(x) + "," + std::to_string(y) +
                                     "," + std::to_string(z) + " band " + std::to_string(k));
        ibl::store(out, address(x, y, z, k), value);
    }
}

Probe read(const Environment& atlas, unsigned x, unsigned y, unsigned z) {
    Probe p;
    for (unsigned k = 0; k < p.size(); ++k)
        for (unsigned c = 0; c < 3; ++c) {
            const auto half = atlas.rgba16f.at(address(x, y, z, k) + c);
            p[k][c] = glm::unpackHalf2x16(half).x - (k == 0 ? 0.f : coefficientBias);
        }
    return p;
}

void traceRow(Environment& atlas, const Tracer& tracer, unsigned z) {
    for (unsigned y = 0; y < ny; ++y)
        for (unsigned x = 0; x < nx; ++x)
            store(atlas, project(tracer.trace(location(x, y, z))), x, y, z);
}

// Shear the light plane onto X=0 to follow the long, narrow receiver.
// Three adjacent depths share a point fetch. A miss maps to the back plane.
void shadowRow(Environment& atlas, const Bvh& scene, vec3 sun, float maxX, unsigned y) {
    const float v = v0 + (y + .5f) * dv / rows;
    const vec3 begin = maxX / sun.x * sun;
    for (unsigned x = 0; x < columns; ++x) {
        vec3 depth(0);
        for (unsigned k = 0; k < channels; ++k) {
            const float u = u0 + (x * channels + k + .5f) * du / width;
            const vec3 p = begin + vec3(0, v, -u);
            const auto hit = scene.intersect(p, -sun, (maxX - minimumX) / sun.x);
            if (hit)
                depth[k] = std::max(0.f, maxX - minimumX - hit.t * sun.x);
        }
        const auto tile = (y / side) * 4 + x / side;
        ibl::store(atlas, ibl::channel(atlasSize, tile, 1 + x % side, 1 + y % side), depth);
    }
}

namespace {
// Trace over the pavement itself, including changes of kerb height. Cosine
// weight the upward half of the same equal-area bundle used by the solve.
float openGround(const Bvh& world, float x, float z) {
    const vec3 above{x, start.y, -z};
    const vec3 up{0, 1, 0};
    auto deck = world.intersect(above, -up, stepMetres);
    if (!deck)
        return 1;
    const vec3 p = above + (transport::offset - deck.t) * up;
    float sum = 0, area = 0;
    for (auto d : directions()) {
        if (d.y <= 0)
            continue;
        area += d.y;
        auto hit = world.intersect(p, d, stepMetres);
        // Blend out at a probe spacing. The irradiance field already
        // contains larger-scale shading from walls and trees.
        sum += d.y * (hit ? glm::smoothstep(0.f, stepMetres, hit.t) : 1.f);
    }
    return std::clamp(sum / area, 0.f, 1.f);
}

std::size_t contactAddress(unsigned x, unsigned y) {
    return ibl::channel(atlasSize, 11, 1 + x, 1 + integralSide + y);
}
} // namespace

void contactRow(Environment& atlas, const Bvh& world, unsigned y) {
    static_assert(2 * contactColumns == side);
    for (unsigned i = 0; i < side; ++i) {
        const float x = pavementX + (i % contactColumns + .5f) * pavementWidth / contactColumns;
        vec3 access;
        for (unsigned j = 0; j < 3; ++j) {
            const auto strip = 3 * (i / contactColumns) + j;
            const auto step = strip * (stripRows - 1) + y;
            const float z = start.z + step * (stepMetres * (nz - 1) / contactIntervals);
            access[j] = openGround(world, x, z);
        }
        // RSE1 integral tile requires R >= 1/4 and G <= R. Use two
        // disjoint half ranges and leave B in the full unit interval.
        ibl::store(atlas, contactAddress(i, y), {.5f + .5f * access.r, .5f * access.g, access.b});
    }
}

float readContact(const Environment& atlas, unsigned x, unsigned z) {
    if (x >= contactColumns || z > contactIntervals)
        throw std::out_of_range("Pavement contact coordinate");
    const auto strip = std::min(z / (stripRows - 1), 5u);
    const auto lane = strip % 3;
    const auto address = contactAddress(x + strip / 3 * contactColumns, z - strip * (stripRows - 1));
    float raw = glm::unpackHalf2x16(atlas.rgba16f.at(address + lane)).x;
    return lane == 0 ? 2 * raw - 1 : lane == 1 ? 2 * raw : raw;
}

void reflections(Environment& atlas, const Tracer& tracer, bool river) {
    const auto capture = river ? water : centre;
    const vec3 eye(capture.x, capture.y, -capture.z);
    if (river)
        for (auto direction : directions())
            if (direction.y >= 0 && tracer.surfaces().blocked(eye, direction, riverClearance))
                throw std::runtime_error("River reflection probe occluded by near geometry");
    unsigned index = 0;
    auto source = engine::materials::captureEnvironment(
        eye, [&](vec3 point, vec3 ray) { return tracer.radiance(point, ray, index++ % transport::paths); },
        atlasSize, atlasSize / 2, reflectionSize, transport::paths);
    const auto copy = [&](unsigned tile, unsigned x, unsigned y, std::size_t destination) {
        const auto src = ibl::channel(reflectionSize, tile, 1 + x, 1 + y);
        std::copy_n(&source.rgba16f[src], 4, &atlas.rgba16f[destination]);
    };
    for (unsigned k = 0; k < 10; ++k)
        for (unsigned y = 0; y < inner; ++y)
            for (unsigned x = 0; x < inner; ++x)
                copy(
                    k, x, y,
                    ibl::channel(atlasSize, river ? 9 : 8, 1 + x + (k % 4) * inner, 1 + y + (k / 4) * inner));
    if (river)
        return;
    for (unsigned y = 0; y < side; ++y)
        for (unsigned x = 0; x < side; ++x)
            copy(11, std::min(x, inner - 1), std::min(y, inner - 1),
                 ibl::channel(atlasSize, 11, 1 + x, 1 + y));
}

void finish(Environment& out) {
    for (unsigned tile = 0; tile < 12; ++tile)
        for (unsigned y = 0; y < atlasSize; ++y)
            for (unsigned x = 0; x < atlasSize; ++x)
                if (!x || !y || x == atlasSize - 1 || y == atlasSize - 1)
                    std::copy_n(&out.rgba16f[ibl::margin(atlasSize, tile, x, y)], 4,
                                &out.rgba16f[ibl::channel(atlasSize, tile, x, y)]);
    engine::materials::validateEnvironment(out);
}
} // namespace hmh::gi::grid
