#pragma once
#include "field.hpp"
#include "trace.hpp"
#include <engine/materials/environment.hpp>
#include <filesystem>

namespace hmh::gi::grid {
using engine::materials::Environment;
// The game uses the validated RSE1 texture on the differential-motion profile.
// Tiles 0..7 store orthographic sun depth. 8 and 9 contain filtered radiance
// from the street and river, the bridge integral and solar visibility.
// Tile 10 contains L2 with filtered ground shadows below. Tile 11 stores
// the native BRDF integral and a pavement visibility field. See road.hpp
// for the allocation of spare space in tiles 8, 9 and 11 to penumbrae.
constexpr unsigned side = atlasSize - 2;
constexpr unsigned columns = side * 4;
constexpr unsigned rows = side * 2;
constexpr unsigned channels = 3;
constexpr unsigned width = columns * channels;
constexpr unsigned samples = nx * ny * nz;

// One overlapping row per strip, so a filtered read stays in one channel.
// The spare part of the integral tile holds these six strips in two columns.
constexpr unsigned integralSide = reflectionSize - 2;
constexpr unsigned contactColumns = side / 2;
constexpr unsigned stripRows = side - integralSide;
constexpr unsigned contactIntervals = 6 * (stripRows - 1);
void contactRow(Environment& atlas, const Bvh& scene, unsigned row);
float readContact(const Environment& atlas, unsigned x, unsigned z);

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
