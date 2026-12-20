#include "grids.hpp"
#include <engine/materials/probes.hpp>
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
            copy(11, x * inner / side, y * inner / side, ibl::channel(atlasSize, 11, 1 + x, 1 + y));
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
