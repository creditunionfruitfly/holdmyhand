#include "review.hpp"
#include "vertex_pool.hpp"
#include "rig/hold.hpp"
#include "lookdev.hpp"
#include "gi/day.hpp"
#include "gi/flood.hpp"
#include "gi/roofline.hpp"
#include "gi/orbital.hpp"
#include "gi/smoke.hpp"
#include "gi/squall.hpp"
#include <engine/render/mesh.hpp>
#include <engine/render/primitives.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

namespace hmh {
using namespace studio;
using namespace config;
using glm::vec3;
namespace r = engine::render;
namespace {
r::Scene& prepare(Review& review, const std::filesystem::path& folder, Review::Consumed consumed) {
    auto& track = review.stage;
    if (review.paris) {
        const auto stages = folder.parent_path() / "stages";
        // Each loader finishes synchronously and owns its decoded data.
        // Let the host relinquish the previous source before opening the
        // next one, even during the large geometry and light-map uploads.
        const char* previous=nullptr;
        const auto pack=[&](const char* name) {
            if (previous && consumed) consumed(previous);
            previous=name;
            return stages/name;
        };
        review.quay.load(track.scene, pack("paris.pack"));
        review.field = gi::grid::load(pack("paris-light.pack"));
        if (review.journey) {
            review.passage.prepare(track.scene, pack("temple.pack"));
            gi::flood::load(review.field, pack("temple-light.pack"));
        }
        if (review.desert) {
            review.passage.prepareSand(track.scene,pack("sahara.pack"));
            gi::erg::load(review.field,pack("sahara-light.pack"));
        }
        if (review.city) {
            const auto before=track.scene.vertices.size();
            review.passage.prepareCity(track.scene,pack("tokyo.pack"));
            Walkers::removeProxies(track.scene,review.passage);
            auto district=std::span(track.scene.vertices).subspan(before);
            auto road=gi::neon::load(review.field,pack("tokyo-light.pack"),district);
            gi::neon::attach(road,pack("scramble-light.pack"));
            gi::neon::bind(track.scene,std::move(road));
        }
        if (review.coast) {
            review.passage.prepareBeach(track.scene,pack("miami.pack"));
            gi::squall::bind(track.scene,gi::squall::load(pack("miami-sky.pack")));
            review.solar=gi::tide::bind(track.scene,gi::tide::load(review.field,pack("miami-light.pack")));
        }
        if (review.inland) {
            review.passage.prepareCreek(track.scene,pack("australia.pack"));
            // Keep the stems and both moving roots. Only the bake and
            // the modelling turntable need the opaque flame proxies.
            std::erase_if(track.scene.draws,[&](const auto& draw) {
                return track.scene.materials[draw.material].name=="Ember Wick";
            });
            gi::smoke::bind(track.scene,gi::smoke::load(pack("australia-sky.pack")));
            review.dry=gi::ember::bind(track.scene,gi::ember::load(review.field,pack("australia-light.pack")));
        }
        if (review.river) {
            review.passage.prepareNeva(track.scene,pack("neva.pack"));
            gi::pearl::bind(track.scene,gi::pearl::load(pack("neva-sky.pack")));
            review.quayLight=gi::night::bind(track.scene,gi::night::load(review.field,pack("neva-light.pack")));
        }
        if(review.ice) {
            const auto first=track.scene.vertices.size();
            review.passage.prepareIce(track.scene,pack("polar.pack"));
            gi::cirrus::bind(track.scene,gi::cirrus::load(pack("polar-sky.pack")));
            auto vertices=std::span(track.scene.vertices).subspan(first);
            review.shelfLight=gi::frost::bind(track.scene,vertices,
                gi::frost::load(review.field,pack("polar-light.pack"),vertices.size()));
        }
        if(review.finale) {
            const auto first=track.scene.vertices.size();
            review.passage.prepareFlight(track.scene,pack("flight.pack"));
            auto vertices=std::span(track.scene.vertices).subspan(first);
            review.orbitalShadows=gi::orbital::bind(vertices,
                gi::orbital::read(pack("flight-light.pack"),vertices.size()));
            review.planet=gi::arc::bind(track.scene,pack("flight-sky.pack"));
            review.landmark=gi::arc::town::build(track.scene);
            shareStageVertices(track.scene);
        }
        if (consumed) consumed(previous);
        review.ground.prepare(track.scene,review.quay,&review.passage);
        return track.scene;
    }
    r::MeshBuilder build;
    const auto floor = build.material({.name = "Studio floor", .base = {roof.r, roof.g, roof.b, 1}});
    const auto line = build.material({.name = "Lane", .base = {chalk.r, chalk.g, chalk.b, 1}});
    const auto cube = build.geometry(r::box());
    const auto group = build.group(glm::mat4(1), {}, "Studio");
    const auto plane = glm::translate(glm::mat4(1), vec3(0, -kerb / 2, 0));
    build.mesh(cube, floor, glm::scale(plane, vec3(farClip, kerb, farClip)), group);
    auto marks = build.group(glm::mat4(1), group, "Metres");
    track.rig = marks.index();
    for (float side : {-1.f, 1.f}) {
        const float x = side * laneEdge;
        auto m = glm::translate(glm::mat4(1), {x, 0, 0});
        build.mesh(cube, line, glm::scale(m, vec3(lineWidth, paintDepth, farClip)), group);
        for (float z = -float(chunkMetres); z <= chunkMetres; ++z) {
            auto pose = glm::translate(m, vec3(0, 0, z));
            build.mesh(cube, line, glm::scale(pose, vec3(markWidth, paintDepth, lineWidth)), marks);
        }
    }
    track.scene = build.finish();
    return track.scene;
}
} // namespace

Review::Review(Track& track, const std::filesystem::path& folder, bool bridge, bool live, unsigned stride, bool through, bool toSahara, bool toTokyo, bool toBeach, bool toCreek, bool toNeva, bool toIce, bool toSpace, Consumed consumed)
    : stage(track), paris(bridge), journey(through || toSahara || toTokyo || toBeach || toCreek || toNeva || toIce || toSpace),
      desert(toSahara || toTokyo || toBeach || toCreek || toNeva || toIce || toSpace), city(toTokyo || toBeach || toCreek || toNeva || toIce || toSpace), coast(toBeach || toCreek || toNeva || toIce || toSpace), inland(toCreek || toNeva || toIce || toSpace), river(toNeva || toIce || toSpace), ice(toIce || toSpace), finale(toSpace),
      take(prepare(*this, folder, consumed), folder),
      visibility(folder / "visibility.pack", take, folder / "hands.pack", track.scene),
      contact(track.scene, take.her), pupil(field,journey,desert,city,coast,inland,river,ice), details(track.scene, take.her),
      lids(track.scene, take.her), weave(track.scene),
      contours(track.scene),
      guides(folder / "her.hair.bin",live ? stride : hair::cfg::guideStride),
      cards(track.scene, guides, take.her.actor.node) {
    if (city) walkers.load(track.scene,folder.parent_path() / "stages",ground.firstCrossing());
    if (inland) mobs.load(track.scene,folder.parent_path()/"stages");
    if (paris) ground.bind(track.scene, take.her.actor);
    if (!live) guides.load(folder / "sway.pack");
    place(0, {}, float(width) / height);
}

void Review::finish() {
    auto& scene = stage.scene;
    // Account for any remaining wait and transfer, once, before submission.
    timings.lap(FrameTimes::locks);
    if (guides.streaming()) contact.cover(scene, guides);
    contact.beam(scene, cards.opacity());
    timings.lap(FrameTimes::contact);
    weave.update(scene);
    contours.update(scene);
    // This also publishes the woven seam duplicates, contour changes
    // and the asynchronously filled cards. Leave untouched pedestrian
    // buffers resident when their clips are offscreen or at rest.
    const auto end=city ? walkers.firstVertex() : unsigned(scene.vertices.size());
    scene.deform.record(scene.deform.firstVertex,end-scene.deform.firstVertex);
    scene.updateWorld();
    timings.lap(FrameTimes::contours);
}

void Review::stationary() {
    auto& scene = stage.scene;
    for (auto& v : std::span(scene.vertices).subspan(scene.deform.firstVertex))
        v.color = glm::vec4(v.position, v.color.w);
    ++scene.deform.revision;
    scene.deform.record(scene.deform.firstVertex,unsigned(scene.vertices.size())-scene.deform.firstVertex);
}

r::Perspective Review::place(double frame, const ReviewOptions& options, float aspect, hair::Dispatch send) {
    auto& scene = stage.scene;
    const float sign = options.right ? -1.f : 1.f;
    auto [lane, metres] = rig::course(frame);
    rig::Hold hold{};
    double lightFrame = frame;
    if (race) {
        if (guides.streaming() && !send) throw std::logic_error("Live groom needs a receiver");
        if (hand != options.right) throw std::logic_error("Changed hands during a run");
        const run::Pose pose(*race,race->alpha());
        hold = rig::follow(take,pose,hand);
        guides.sample(take.her,float(race->alpha()));
        lane = -pose.her - sign * run::rules::centre;
        lightFrame = pose.flight.still==1 ? pose.face.weight>0 && pose.flight.air>0 ? pose.face.frame : 0. :
                     pose.dominant().frame;
    } else {
        guides.seek(take, frame, options.right);
        hold.centre = take.grip();
    }
    timings.lap(FrameTimes::guides);
    if (paris) {
        const bool home=finale && metres>=flight::flare;
        quay.place(scene,home ? 0 : frame,home ? gi::arc::approach(metres) : glm::vec2(0));
        crossings(home ? 0 : frame);
        if(finale) scene.nodes[planet].visible=metres>=flight::start && metres<flight::acting::plant;
        if (journey && race) passage.place(scene,*race,frame);
    } else {
        scene.nodes[stage.rig].local[3].z = float(metres - std::floor(metres));
    }
    const auto placement = glm::scale(glm::translate(glm::mat4(1), vec3(-lane, 0, 0)), vec3(-1, 1, -1));
    const auto world = glm::translate(placement,hold.root);
    const auto transform = [world](vec3 p) -> vec3 { return world * glm::vec4(p, 1); };
    timings.lap(FrameTimes::stage);
    const auto centre = hold.centre;
    grip = transform(centre);
    if(finale && metres>=flight::end) {
        faceShade=gi::orbital::shade(orbitalShadows,transform(take.her.eyes()),metres);
        gripShade=gi::orbital::shade(orbitalShadows,grip,metres);
    } else if(inland) {
        const auto& a=scene.textures.at(solar).bytes;
        const auto& b=scene.textures.at(dry).bytes;
        const auto shade=[&](vec3 at){
            const auto clay=river && metres>=neva::end ? 0.f : gi::ember::shade(a,b,at,metres);
            const auto june=river && (!ice || metres<polar::end) ?
                gi::night::shade(clay,scene.textures.at(quayLight).bytes,at,metres) : clay;
            return ice ? gi::frost::shade(june,scene.textures.at(shelfLight).bytes,at,metres) : june;
        };
        faceShade=shade(transform(take.her.eyes()));
        gripShade=shade(grip);
    } else if(coast) {
        const auto& sun=scene.textures.at(solar).bytes;
        faceShade=gi::tide::shade(sun,transform(take.her.eyes()),metres);
        gripShade=gi::tide::shade(sun,grip,metres);
    }
    const auto view = options.view;
    const bool clasp = view == View::grip || view == View::palm;
    scene.nodes[take.runner.actor.node].visible = view == View::eyes || clasp;
    vec3 eye, aim;
    float lens = bodyLens;
    std::optional<r::Perspective> live;
    if (race && view == View::eyes) {
        const run::Pose pose(*race,race->alpha());
        live = follower.view(take.runner.eyes(),hold,pose,hand,aspect,comfort);
        eye = live->eye;
        aim = eye + live->forward;
    } else if (view == View::eyes) {
        eye = take.runner.eyes() + hold.runner;
        aim = eye + vec3(sign * yawOffset, paris ? -quaySlope : -downOffset, 1);
    } else if (clasp) {
        const vec3 mirror(sign, 1, 1);
        vec3 offset = handEye;
        if (view == View::palm) offset = vec3(-offset.x, -offset.y, offset.z);
        eye = centre + offset * mirror;
        aim = centre + handAim * mirror;
        lens = gripLens;
    } else if (view == View::face) {
        aim = take.her.eyes() - vec3(0, focusBelowEye, 0);
        eye = take.her.eyes() + details.gaze(take.her) * float(config::link);
        lens = faceLens;
    } else {
        const auto pelvis = vec3(take.her.joint("pelvis")[3]);
        aim = {pelvis.x, aimHeight + std::max(0.f, pelvis.y - aimHeight), 0};
        const vec3 dir = view == View::rear ? vec3(0, 0, -1) : view == View::side ?
            vec3(-sign, 0, 0) : view == View::angle ? glm::normalize(vec3(-sign, 0, 1)) : vec3(0, 0, 1);
        eye = vec3(aim.x, studioHeight, 0) + dir * studioRadius;
    }
    if(finale) gi::arc::town::setView(scene,planet+1,landmark,metres,transform(eye));
    const auto key = finale && metres>=flight::start ? gi::arc::Light(metres).direction :
                     ice ? gi::frost::key(metres) : river ? gi::night::key(metres) : inland ? gi::ember::key(metres) : coast ? gi::tide::key(metres) : city ? gi::neon::key(metres) : desert ? gi::erg::key(metres) : paris ? gi::sunlight() : options.light == Light::edge ? studio::edge :
                     options.light == Light::low ? studio::low : studio::diffuse;
    // Joint transforms and the camera are known before either mesh is built.
    const auto source = glm::normalize(glm::transpose(glm::mat3(world)) * key);
    if (send) {
        cards.dispatch(send, scene, guides, eye, source);
        timings.lap(FrameTimes::locks);
    }
    // finish() extends the last published range over the foreground.
    // Keep both adjacent Tokyo groups in one write while either crosses.
    // Publish the distant mobs first so their updates stay separate.
    if (inland && race) mobs.place(scene,*race,frame);
    take.publish(scene, world, true);
    if (city && race) walkers.place(scene,*race,frame);
    if (race) scene.nodes[take.runner.actor.node].local = glm::translate(world,hold.runner);
    timings.lap(FrameTimes::skin);
    if (paris) ground.update(scene,world,inland ? &mobs : nullptr);
    timings.lap(FrameTimes::ground);
    visibility.apply(scene, lightFrame, options.right);
    const auto opening=finale && metres>=flight::flare
        ? glm::mix(pupil.at(frame),pupil.at(0),gi::arc::Light(metres).land) : pupil.at(frame);
    details.update(scene, take.her, eye, opening);
    lids.update(scene, take.her);
    timings.lap(FrameTimes::detail);
    if (!send) {
        cards.update(scene, guides, eye, source);
        timings.lap(FrameTimes::locks);
    }
    if (!guides.streaming()) contact.cover(scene, guides);
    timings.lap(FrameTimes::contact);
    if (!send) finish();
    if (live) {
        live->eye = transform(eye);
        live->forward = glm::mat3(world)*live->forward;
        live->up = glm::mat3(world)*live->up;
        return *live;
    }
    float fovy = view == View::eyes ? glm::radians(fov) :
        2 * std::atan(gate / (2 * lens * std::min(aspect, 1.f)));
    if (clasp || view == View::face)
        fovy = 2 * std::atan(gate / (2 * lens * std::min(aspect, float(width) / height)));
    // The long-lens inspection cameras can sit behind street furniture.
    // Keep one link in front of the subject, clear of the measured
    // envelope of the take, including the airborne groom.
    const bool inspection = !clasp && view != View::eyes && view != View::face;
    const auto clipDistance = paris && inspection ? studioRadius - float(config::link) : nearPlane;
    return {transform(eye), glm::normalize(transform(aim) - transform(eye)), fovy, aspect, clipDistance,
            paris ? hmh::quay::farPlane : farClip};
}
} // namespace hmh
