#include "hair/guides.hpp"
#include "hair/air.hpp"
#include "rig/hold.hpp"
#include "../sim/journey.hpp"
#include "render/gi/bvh.hpp"
#include "lookdev.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>

using namespace hmh;

namespace {
// Trace each whole chord, including fast-moving tips. Testing only its two
// endpoints misses entry and exit through the fold of a bent knee.
bool clear(const gi::Bvh& surface, const hair::Guides& guides, unsigned frame, bool right) {
    for (unsigned i = 0; i < guides.size(); ++i) {
        auto a = guides.point(i, 0);
        for (unsigned j = 1; j < hair::cfg::points; ++j) {
            const auto b = guides.point(i, j);
            const float length = glm::distance(a, b);
            // The follicle lies on the bind-pose scalp. Allow one unit
            // of the recorded motion at that shared surface only.
            const float inset = j == 1 ? hair::cfg::recordStep : 0.f;
            const auto direction = length > inset ? (b - a) / length : glm::vec3(0);
            if (!(length > inset) || surface.blocked(a + direction * inset, direction, length - inset)) {
                std::cerr << (right ? "right" : "left") << " frame " << frame
                          << " guide " << i << " segment " << j << " count " << guides.size() << '\n';
                return false;
            }
            a = b;
        }
    }
    return true;
}

// Reject triangles outside the volume of the current pose before building
// the tree. One box encloses both ends of every segment at both densities.
struct Envelope {
    glm::vec3 low{gi::infinity}, high{-gi::infinity};

    void include(const hair::Guides& guides) {
        for (unsigned i = 0; i < guides.size(); ++i) {
            for (unsigned j = 0; j < hair::cfg::points; ++j) {
                const auto point = guides.point(i, j);
                low = glm::min(low, point);
                high = glm::max(high, point);
            }
        }
    }
    bool overlaps(glm::vec3 a, glm::vec3 b, glm::vec3 c) const {
        const auto lo = glm::min(a, glm::min(b, c));
        const auto hi = glm::max(a, glm::max(b, c));
        return glm::all(glm::lessThanEqual(lo, high + hair::cfg::epsilon)) &&
               glm::all(glm::greaterThanEqual(hi, low - hair::cfg::epsilon));
    }
};

gi::Bvh surfaces(const engine::render::Scene& scene, const rig::Performance& take, const Envelope& box) {
    auto p = [&](unsigned k) { return scene.vertices.at(scene.indices.at(k)).position; };
    std::vector<gi::Triangle> triangles;
    constexpr std::array<std::string_view, 8> names{
        "Twill", "portrait", "Poplin", "Runner", "palm-l", "palm-r", "forearm-l", "forearm-r"};
    std::array<bool, names.size()> present{};
    for (const auto* actor : {&take.her.actor, &take.runner.actor}) {
        for (unsigned i = actor->firstDraw; i < actor->firstDraw + actor->drawCount; ++i) {
            const auto& draw = scene.draws[i];
            const auto& name = scene.materials.at(draw.material).name;
            const auto part = std::ranges::find_if(names, [&](auto prefix) { return name.starts_with(prefix); });
            if (part == names.end() || !draw.indexCount) continue;
            present[part - names.begin()] = true;
            for (unsigned j = draw.firstIndex; j < draw.firstIndex + draw.indexCount; j += 3) {
                const auto a = p(j), b = p(j + 1), c = p(j + 2);
                if (box.overlaps(a, b, c)) triangles.push_back({a, b, c});
            }
        }
    }
    for (unsigned i = 0; i < names.size(); ++i)
        if (!present[i]) throw std::runtime_error("Missing animated surface " + std::string(names[i]));
    return gi::Bvh(std::move(triangles));
}
void live(engine::render::Scene& scene, rig::Performance& take, const std::filesystem::path& source,
          bool all, bool through, bool precision, bool sand, bool sink) {
    unsigned count{};
    for (bool right : {false,true}) {
        run::Race race(config::seed,through,sand);
        bool low=false,high=false,stalled=false,recovered=false;
        bool west{}, east{};
        hair::Guides groom(source);
        rig::follow(take,run::Pose(race,0),right);
        groom.begin(take.her);
        while (race.now.finish == run::Finish::live) {
            auto input=precision ? journey::precision(race) : journey::clean(race);
            if(sink && !stalled && race.now.next>=run::Race::dunes &&
               input.press==run::Action::jump) input={};
            race.step(input);
            const auto& a = race.before;
            const auto& b = race.now;
            const run::Pose pose(race,1);
            const auto hold = rig::follow(take,pose,right);
            const auto metres = rig::course(b.course).metres;
            const auto air = through ? hair::draft(metres,sand) : glm::vec3{};
            groom.step(take.her,b.tether.her.x-a.tether.her.x,
                       metres-rig::course(a.course).metres,air);
            const auto z = metres + config::link;
            const auto previous = rig::course(a.course).metres + config::link;
            const auto centre = temple::bay*(std::floor(z/temple::bay)+.5);
            const bool wind=sand && z>sahara::start;
            const bool crest=!wind && air.x!=0 && previous<centre && z>=centre;
            const bool desert=wind && z>=sahara::end;
            if(desert) {
                if(!(air.x<0 && air.x>=-sahara::sandWind && air.y==0))
                    throw std::runtime_error("Flow reversed in the sand");
                high|=-air.x>hair::cfg::crosswind;
                low|=-air.x<hair::cfg::crosswind;
            }
            const bool recoil=a.stuck!=0 && !b.stuck;
            const bool caught=!a.stuck && b.stuck;
            stalled|=caught;
            recovered|=recoil;
            const bool gust=desert && -air.x>hair::cfg::crosswind && z>=centre && previous<centre;
            if (!wind && air.x != 0 && (z <= temple::start || air.y >= 0 ||
                (z >= temple::galleryBegin && z < temple::galleryEnd)))
                throw std::runtime_error("Unexpected flow in the gallery or Paris");
            west |= crest && air.x > 0;
            east |= crest && air.x < 0;
            // Cover the two live turn boundaries at the ear in CI. The
            // longer test sweeps each tick and its preceding half-step.
            const auto near = [](double x, double y) { return std::abs(x-y) < run::rules::beat; };
            const auto& turn = run::rules::turns[unsigned(run::Reaction::exhilaration)];
            if (sand && z<sahara::start) continue;
            if (!all && !crest && !gust && !caught && !recoil && !(pose.reaction == run::Reaction::exhilaration &&
                          (near(pose.face.frame,turn.first) || near(pose.face.frame,turn.last)))) continue;
            for (float alpha : {1.f,.5f}) {
                const auto sub = alpha == 1 ? hold : rig::follow(take,run::Pose(race,alpha),right);
                groom.sample(take.her,alpha);
                Envelope box;
                box.include(groom);
                take.publish(scene,glm::mat4(1));
                const auto& actor = take.runner.actor;
                for (unsigned j = 0; j < actor.rig.vertices.size(); ++j)
                    scene.vertices[actor.firstVertex+j].position += sub.runner;
                if (!clear(surfaces(scene,take,box),groom,b.tick,right))
                    throw std::runtime_error("Live hair crosses the paired rig");
                ++count;
            }
        }
        if (sand && (!low || !high || stalled!=sink || recovered!=sink))
            throw std::runtime_error("Missed gust or wet restart");
        if (through && (!west || !east || race.now.finish != run::Finish::won))
            throw std::runtime_error("Missed spillway or incomplete course");
    }
    if (!count) throw std::runtime_error("No live hair trace");
    std::cout << count << " paired poses clear\n";
}
} // namespace

int main(int argc, char** argv) try {
    using namespace hmh::config;
    const bool full = argc == 3 && std::string_view(argv[2]) == "--full";
    const auto mode = argc == 3 ? std::string_view(argv[2]) : std::string_view{};
    const bool sand = mode=="--sahara" || mode=="--sahara-full" || mode=="--sahara-miss-full";
    const bool through = sand || mode == "--journey" || mode == "--journey-full" || mode == "--journey-brush-full";
    const bool playing = through || mode == "--live" || mode == "--live-full";
    if (argc != 2 && !full && !playing) return 2;
    engine::render::Scene scene;
    const std::filesystem::path folder(argv[1]);
    rig::Performance take(scene, folder);
    const auto source = folder / "her.hair.bin";
    if (playing) {
        live(scene,take,source,mode.ends_with("-full"),through,!through || mode == "--journey-brush-full",
             sand,mode=="--sahara" || mode=="--sahara-miss-full");
        return 0;
    }
    hair::Guides clip(source), guides(source, 1);
    clip.load(folder / "sway.pack");
    const auto step = unsigned(std::ceil(double(hz) / cadence));
    unsigned count = 0;
    for (bool right : {false, true}) {
        for (unsigned frame = 0; frame <= lastFrame; ++frame) {
            // In CI, check each review cue and the step into the slide.
            if (!full && (frame + step < slideFrame || frame > slideFrame) &&
                !std::ranges::contains(hmh::studio::cues, frame))
                continue;
            clip.seek(take, frame, right);
            Envelope box;
            box.include(clip);
            if (full) {
                guides.seek(take, frame, right);
                box.include(guides);
            }
            take.publish(scene, glm::mat4(1));
            const auto tree = surfaces(scene, take, box);
            if (!clear(tree, clip, frame, right) ||
                (full && !clear(tree, guides, frame, right))) return 1;
            ++count;
        }
    }
    std::cout << count << " poses clear, " << clip.size() << " playback guides and "
              << (full ? guides.size() : 0) << " full-density guides per pose\n";
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
