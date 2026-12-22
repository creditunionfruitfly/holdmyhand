#include "render/pipeline.hpp"
#include "ui/board.hpp"
#include "ui/panel.hpp"
#include "density.hpp"
#include "audio/clock.hpp"
#include "journey.hpp"
#include "maps.hpp"
#include <emscripten/emscripten.h>

namespace {
std::unique_ptr<hmh::Player> player;
std::string adapter, failure;
glm::vec2 hand;
std::optional<hmh::ui::PanelArt> preview;

// The input packs are now represented by validated scene data. Free
// their browser-owned copies before expanding maps or staging GPU uploads.
EM_JS(int, prepareUpload, (), {
    Module['releasePacks']();
    return Module['expandMaps'] ? 1 : 0;
});

EM_JS(void, consumed, (const char* name), {
    Module['consumePack']('assets/stages/'+UTF8ToString(name));
});

void upload(engine::render::Scene& scene) {
    if (prepareUpload()) hmh::web::unpackMaps(scene);
}

EM_JS(void, startJob, (const void* pose, unsigned bytes, void* vertices, unsigned size,
                       void* lo, void* hi, unsigned stride, void* shadow, unsigned count), {
    Module['send'](pose, bytes, vertices, size, lo, hi, stride, shadow, count);
});

EM_JS(void, trajectory, (const void* plan, unsigned bytes, void* out, unsigned size), {
    Module['capture'](plan, bytes, out, size);
});

void send(hmh::hair::Job job) {
    static hmh::hair::Packet packet;
    packet.capture(job);
    if (job.groom.streaming())
        job.groom.consume([](const auto& plan, auto out) {
            trajectory(&plan, sizeof(plan), out.data(), out.size_bytes());
        });
    startJob(&packet, packet.bytes(job.groom), job.vertices.data(), job.vertices.size_bytes(),
             &job.draw.minimum, &job.draw.maximum, sizeof(glm::vec3), job.shadow.data(), job.shadow.size());
}
}

// Copy from Wasm memory. Later asset uploads can invalidate any view of the heap.
EM_JS(void, beginTake, (const float* p, unsigned count), {
    Module['soundData'] = { levels: HEAPF32.slice(p>>2, (p>>2)+count), voices: [] };
});
EM_JS(void, sourcePath, (unsigned id, unsigned at, const float* p, unsigned count), {
    Module['soundData'].voices.push({ id, at, curve: HEAPF32.slice(p>>2, (p>>2)+count) });
});
EM_JS(void, publishBars, (const unsigned* p, unsigned count), {
    Module['scoreData'] = HEAPU32.slice(p>>2, (p>>2)+count);
});

extern "C" {
EMSCRIPTEN_KEEPALIVE int soundPlan(int right) try {
    using namespace hmh::audio;
    static_assert(sizeof(Knot) == 6 * sizeof(float) && sizeof(Levels) == 3 * sizeof(float));
    if (!player || !player->parisTake())
        return -1;
    const Plan plan(*player->parisTake(), right != 0);
    beginTake(&plan.levels[0].music, plan.levels.size() * 3);
    for (const auto& v : plan.voices)
        sourcePath(unsigned(v.sound), v.arrival, &v.curve.front().relative.x, v.curve.size() * 6);
    return int(plan.voices.size());
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE int tempo(unsigned tier, unsigned writable) try {
    using namespace hmh::audio;
    static Clock music(takeTier,player && player->journey(),player && player->desert(),player && player->city(),
                       player && player->coast(),player && player->inland(),player && player->river(),player && player->ice(),
                       player && player->finale());
    static_assert(sizeof(Bar) == 5 * sizeof(unsigned));
    const auto start = music.request(tier, writable);
    publishBars(&music.sequence()[0].first, music.sequence().size() * 5);
    return int(start);
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE int startRun(unsigned width, unsigned height, std::uint32_t seed,
                                  int review, int paris, unsigned stride, unsigned samples, int journey) try {
    if (journey<0 || journey>int(hmh::run::Route::returnDive) || (journey && (!paris || review<2))) throw std::invalid_argument("Journey requires a live player");
    if (review==3) preview.emplace(); else preview.reset();
    player = std::make_unique<hmh::Player>(
        engine::gpu::Config{.width = width, .height = height, .shaderDirectory = "/shaders",
                            .canvas = "#view"}, seed, review != 0, paris != 0, false, review >= 2, stride, samples,
        preview ? &*preview : nullptr, journey!=0, journey>=2, journey>=3, journey>=4, journey>=5, journey>=6, journey>=7, journey==int(hmh::run::Route::returnDive), upload, consumed);
    adapter = player->adapter();
    return 0;
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE double drawRun(double seconds, unsigned width, unsigned height) try {
    player->frame(seconds, width, height);
    return double(player->state().tick);
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE int queueTake(double frame, unsigned width, unsigned height, unsigned view,
                                  unsigned light, int right, int cut, int separate) try {
    if (view > unsigned(hmh::View::angle) || light > unsigned(hmh::Light::edge))
        throw std::invalid_argument("Invalid review selection");
    player->prepare(frame, width, height, {hmh::View(view), hmh::Light(light), right != 0},
                    cut != 0, separate ? send : nullptr);
    return 0;
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE int parisCamera(float fov, float pull, float bob, float shake, float kick,
                                     int fringe, int shutter) try {
    player->comfort({fov,pull,bob,shake,kick,fringe != 0,shutter != 0});
    return 0;
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE int parisStart(unsigned seed, int right, int motion, int practice) try {
    if (available && !selectEntry(entry,practice)) throw std::invalid_argument("Unavailable start");
    player->restart(seed,right != 0,motion != 0,practice != 0,
        available ? std::optional(hmh::run::Route(entry-1)) : std::nullopt);
    EM_ASM({ Module['scoreData']=null; });
    return 0;
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE void parisMix(float strength) {
    using namespace hmh::audio;
    const auto& mix = player->mix();
    const auto& state = player->race().now;
    const auto motors = haptics(state.tether.tension,state.impact,strength);
    static_assert(sizeof(Point) == 9 * sizeof(float) && offsetof(Point,knot) == 3 * sizeof(float));
    // Each point is a serial number, clip ID, arrival sample and one knot.
    // Tempo changes can grow the heap before the next sound update.
    EM_ASM({
        const points = [];
        for (let p = $0 >> 2, n = $1; n; --n, p += 9)
            points.push({serial:HEAPU32[p], id:HEAPU32[p+1], at:HEAPU32[p+2],
                         knot:HEAPF32.slice(p+3,p+9)});
        Module['mix'] = ({points, sample:$2, tier:$3, levels:[$4,$5,$6], low:$7, high:$8});
    }, mix.points.data(), mix.points.size(), mix.sample, mix.tier, mix.levels.music,
       mix.levels.ambience, mix.levels.master, motors.low, motors.high);
}

EMSCRIPTEN_KEEPALIVE int continueJourney() try {
    player->nextLap();
    EM_ASM({ Module['scoreData']=null; });
    return 0;
} catch (const std::exception& error) {
    failure=error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE void parisRelease() { player->release(); }

EMSCRIPTEN_KEEPALIVE int parisStep(double dt, double axis, unsigned edge, unsigned w, unsigned h,
                                   unsigned view, int cut, int separate, double tap) try {
    using namespace hmh;
    if (edge > unsigned(run::Action::slide) || view > unsigned(View::angle))
        throw std::invalid_argument("Invalid action or camera");
    player->play(dt,{axis,run::Action(edge),tap},w,h,View(view),cut,separate ? send : nullptr);
    const auto& race = player->race();
    const auto& s = race.now;
    const auto b = ui::Board(race);
    if (available && journal.observe(race,b.stage)) publishJourney();
    const run::Pose pose(race,race.alpha());
    EM_ASM({
        Module['board'] = ({tick:$0, course:$1, metres:$2, outcome:$3, hearts:$4, score:$5,
            multiplier:$6, chaos:$7, chain:$8, best:$9, nearMisses:$10, tension:$11,
            action:$12, reaction:$13, gap:$14, passed:$15});
    }, s.tick,s.course,rig::course(s.course).metres,int(s.finish),s.hearts,s.score,
       s.multiplier(),s.meter(),s.streak,s.best,s.narrow,s.tether.tension,
       int(s.move.kind),int(pose.reaction),pose.gap,b.passed);
    EM_ASM({
        Object.assign(Module['board'], {cue:$0, prop:$1, countdown:$2, line:$3, low:$4, high:$5,
            approach:$6, visible:!!$7, ready:!!$8, positioned:!!$9, award:$10, age:$11,
            mirrored:!!$12, impact:$13, timing:$14, count:$15});
    }, b.cue,b.prop,b.countdown,b.line,b.safeLow,b.safeHigh,b.approach,int(b.visible),
       int(b.ready),int(b.positioned),int(b.award),b.age,int(race.mirrored),pose.impact,b.timing,b.count);
    EM_ASM({
        Object.assign(Module['board'], {poseTick:$0, x:$1, runnerX:$2, herX:$3, actionWeight:$4, stageIndex:$5, lap:$6, airborne:$7, inFlight:!!$8, homecoming:!!$9,
            stage:["paris","temple","sahara","tokyo","miami","australia","neva","polar","sky","station","return"][$5-1]});
    }, race.before.tick+race.alpha(),pose.his,s.tether.his.x,s.tether.her.x,pose.action.weight,b.stage,race.laps+1,pose.flight.air,
       int(b.stage>unsigned(run::Route::sky)),int(race.finale() && distanceAt(s.course)>=flight::acting::plant));
    return 0;
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE int showTake(unsigned screen) try {
    if (preview) {
        hmh::ui::Menu view;
        // Practice starts at a nonzero course tick, including in the foyer.
        if(screen>unsigned(hmh::ui::Screen::lost)) throw std::invalid_argument("Invalid HUD screen");
        view.show(hmh::ui::Screen(screen));
        hand = player->composite(*preview,view,hmh::density::modes[0].width);
    } else hand = player->present();
#ifdef HMH_GPU_TIMING
    const auto& times = player->cpuTimes();
    EM_ASM({ Module['cpuTimes'] = HEAPF64.slice($0 >> 3, ($0 >> 3) + $1); }, times.ms.data(), times.ms.size());
#endif
    return 0;
} catch (const std::exception& error) {
    failure = error.what();
    return -1;
}

EMSCRIPTEN_KEEPALIVE double gripX() { return hand.x; }
EMSCRIPTEN_KEEPALIVE double gripY() { return hand.y; }
EMSCRIPTEN_KEEPALIVE int samplesPerStill() { return int(engine::render::ViewInput{}.period); }
EMSCRIPTEN_KEEPALIVE double metres() { return player->state().metres; }
EMSCRIPTEN_KEEPALIVE const char* gpuAdapter() { return adapter.c_str(); }
EMSCRIPTEN_KEEPALIVE int gpuTracing() { return player->tracing(); }
EMSCRIPTEN_KEEPALIVE const char* runError() { return failure.c_str(); }
}
