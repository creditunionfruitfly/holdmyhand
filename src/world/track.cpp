#include "track.hpp"
#include <engine/render/mesh.hpp>
#include <engine/render/primitives.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace hmh {
namespace r = engine::render;
using namespace config;
using glm::vec3;

static glm::mat4 at(vec3 p) { return glm::translate(glm::mat4(1), p); }

Track::Track(bool standIn) {
    r::MeshBuilder build;
    auto surface = [&](const char* name, RGB rgb) {
        return build.material({.name = name, .base = {rgb.r, rgb.g, rgb.b, 1}});
    };
    const auto stone = surface("Limestone", limestone), paving = surface("Paving", pavement);
    const auto slate = surface("Slate", roof), paint = surface("Chalk", chalk);
    const auto jacket = surface("Lead", coral), sleeve = surface("Sleeve", ink);
    const auto grip = surface("Grip", gold), river = surface("River", water);
    const auto cube = build.geometry(r::box());
    const float half = trackWidth / 2, length = float(chunkMetres);
    for (unsigned i = 0; i < chunks; ++i) {
        auto root = build.group(glm::mat4(1), {}, "Quay");
        sections[i] = root.index();
        auto block = [&](vec3 position, vec3 size, auto material) {
            return build.mesh(cube, material, glm::scale(at(position), size), root);
        };
        block({0, -kerb / 2, 0}, {trackWidth, kerb, length}, paving);
        block({0, -railHeight, 0}, {avenueWidth, kerb, length}, river);
        block({0, 0, -length / 2}, {trackWidth, kerb / 8, kerb}, stone);
        for (float sign : {-1.f, 1.f}) {
            const float edge = sign * half;
            block({edge, 0, 0}, {kerb * 2, kerb, length}, stone);
            block({edge, railHeight, 0}, {kerb, kerb, length}, slate);
            for (float z : {-length / 2, -length / 4, 0.f, length / 4})
                block({edge, railHeight / 2, z}, {kerb, railHeight, kerb}, slate);
            block({edge - sign * kerb * 3, 0, 0}, {kerb, kerb / 4, length / 2}, paint);
            const float x = sign * avenueWidth / 2, top = facadeHeight / 2 + (i % 3) * attic;
            block({x, 0, 0}, {length, 2 * top, length - attic}, stone);
            block({x, top, 0}, {length + kerb, attic * 2, length - attic}, slate);
            block({x, top - attic, 0}, {length + kerb, kerb * 2, length - attic}, paint);
            for (float bay : {-length / 4, 0.f, length / 4}) {
                block({x - sign * length / 2, top - 2 * attic, bay}, {kerb, attic, attic}, slate);
                block({x - sign * length / 2, top - 4 * attic, bay}, {kerb, attic, attic}, slate);
            }
        }
        const auto lamp = build.group(at({half, 0, 0}), root, "Lamp");
        markers[i] = lamp.index();
        build.mesh(cube, slate, glm::scale(at({0, railHeight, 0}), {kerb, 2 * railHeight, kerb}), lamp);
        build.mesh(cube, grip, glm::scale(at({0, 2 * railHeight, 0}), vec3{kerb * 3}), lamp);
        build.mesh(cube, slate, glm::scale(at({0, 2 * railHeight + 2 * kerb, 0}), {4 * kerb, kerb, 4 * kerb}), lamp);
    }

    const auto player = build.group(glm::mat4(1), {}, "Rigid link");
    rig = player.index();
    // A daylight silhouette at the optical horizon, scaled from the public dimensions.
    const auto tower = build.group(glm::scale(at({0, 0, -towerDistance}), vec3{towerHeight / heightFt}), player);
    const float p = pillarFt;
    auto beam = [&](vec3 a, vec3 b, float thickness) {
        const auto pose = at((a + b) / 2.f) * glm::mat4_cast(glm::quat(vec3{0, 1, 0}, glm::normalize(b - a)));
        build.mesh(cube, sleeve, glm::scale(pose, {thickness, glm::distance(a, b), thickness}), tower);
    };
    for (float side : {-1.f, 1.f}) {
        const vec3 foot{side * (widthFt - p) / 2, 0, 0}, first{side * p, firstFt, 0};
        const vec3 second{side * p / 2, secondFt, 0}, third{side * p / 8, thirdFt, 0};
        beam(foot, first, p * .75f);
        beam(first, second, p / 2);
        beam(second, third, p / 4);
        beam({side * p * 1.5f, firstFt / 2, 0}, {0, firstFt, 0}, p / 4);
        beam(first, {-second.x, second.y, 0}, p / 8);
        beam(second, {-third.x, third.y, 0}, p / 8);
    }
    beam({0, thirdFt, 0}, {0, heightFt, 0}, p / 8);
    for (auto [y, span] : {std::pair{firstFt, 3 * p}, {secondFt, 2 * p}, {thirdFt, p / 2}})
        build.mesh(cube, sleeve, glm::scale(at({0, y, 0}), {span, p / 4, p}), tower);
    if (!standIn) {
        scene = build.finish();
        scene.updateWorld();
        return;
    }
    const float radius = shoulderWidth / 2;
    const vec3 lead{-shoulderWidth, stature / 2, -link};
    build.mesh(r::capsule(radius, stature - shoulderWidth), jacket, at(lead), player, "Capsule");
    const vec3 hand{radius, shoulder, -link / 2};
    auto arm = [&](vec3 start, auto material) {
        const auto axis = glm::normalize(hand - start);
        const auto pose = at((hand + start) / 2.f) * glm::mat4_cast(glm::quat(vec3{0, 1, 0}, axis));
        build.mesh(r::capsule(handWidth / 2, glm::distance(start, hand)), material, pose, player, "Arm");
    };
    arm({radius, nearShoulder, 0}, sleeve);
    arm({lead.x + radius, shoulder, -link}, jacket);
    build.mesh(r::sphere(handWidth), grip, at(hand), player, "Clasp");
    scene = build.finish();
    scene.updateWorld();
}

float Track::place(const Simulation& run, double distance) {
    // Keep the camera and the entire strip inside a single local coordinate range.
    const float z = -float(distance - double(run.chunk) * chunkMetres);
    scene.nodes[rig].local = at({0, 0, z});
    for (unsigned i = 0; i < chunks; ++i) {
        const auto slot = (run.chunk + i) % chunks;
        scene.nodes[sections[slot]].local = at({0, 0, -(float(i) + .5f) * float(chunkMetres)});
        scene.nodes[markers[slot]].local[3].x = (run.variants[slot] & 1 ? trackWidth : -trackWidth) / 2;
    }
    scene.updateWorld();
    return z;
}
} // namespace hmh
