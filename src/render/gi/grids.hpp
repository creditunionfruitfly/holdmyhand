#pragma once
#include "field.hpp"
#include "trace.hpp"
#include <engine/materials/environment.hpp>
#include <filesystem>

namespace hmh::gi::grid {
using engine::materials::Environment;
// The game uses the validated RSE1 texture on the differential-motion profile.
// Tiles 0..7 store orthographic sun depth. 8 and 9 contain filtered radiance
// from the street and river. Tile 10 is the continuous L2 field. Tile 11
// retains the environment BRDF integral. One-texel borders stay intact.
constexpr unsigned side = atlasSize - 2;
constexpr unsigned columns = side * 4;
constexpr unsigned rows = side * 2;
constexpr unsigned channels = 3;
constexpr unsigned width = columns * channels;
constexpr unsigned samples = nx * ny * nz;

Environment allocate();
Environment load(const std::filesystem::path& path);
void traceRow(Environment& atlas, const Tracer& tracer, unsigned z);
void shadowRow(Environment& atlas, const Bvh& scene, vec3 sun, float maxX, unsigned row);
void reflections(Environment& atlas, const Tracer& tracer, bool river);
void finish(Environment& atlas);
void store(Environment& atlas, const Probe& p, unsigned x, unsigned y, unsigned z);
Probe read(const Environment& atlas, unsigned x, unsigned y, unsigned z);
vec3 location(unsigned x, unsigned y, unsigned z);
} // namespace hmh::gi::grid
