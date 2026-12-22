import { mkdirSync, readFileSync, writeFileSync as write } from "node:fs";

import { display } from "./engine/display.mjs";
import { graspData } from "./character/grasp.mjs";
import { audioSettings } from "./audio/configure.mjs";

const out = process.argv[2];
// Updating one material should not rebuild the simulation and tests.
function writeFileSync(path, value) {
  try { if (readFileSync(path, "utf8") === value) return; }
  catch (error) { if (error.code !== "ENOENT") throw error; }
  write(path, value);
}
const read = name => JSON.parse(readFileSync(`data/${name}.json`, "utf8"));
const { _source, sfc32, replay, paris:play, ...run } = read("run");
const { view, palette, blockout, tower, name, chunk_m } = read("stages");
const { sunDirection, ...dimensions } = blockout;
const tether = read("tether"), presets = read("presets");
const { _source: source, ...strings } = read("strings");
const input = read("input");
const performance = read("performance"), grip = read("grip");

// Compile the same source measurements into both players. No runtime filesystem reads.
let header = ["#pragma once", "namespace hmh::config {", "struct RGB { float r, g, b; };"];
function constants(type, values) {
  for (const [key, value] of Object.entries(values)) {
    if (key === "_source") continue;
    const fields = Array.isArray(value) ? value : [value];
    if (!/^[a-zA-Z]\w*$/.test(key) || !fields.every(Number.isFinite))
      throw new Error(`Invalid setting ${key}`);
    const numbers = fields.map(n => ["float", "RGB", "glm::vec3"].includes(type)
      ? `${n}${Number.isInteger(n) ? ".0" : ""}f` : n);
    header.push(`inline constexpr ${type} ${key}{${numbers.join(", ")}};`);
  }
}
constants("unsigned", {
  hz: run.hz, seed: run.seed, smokeTicks: run.autoplay_seconds * run.hz, ...sfc32, ...replay,
  width: view.width, height: view.height, samples: presets[presets.active].scene_samples,
  shadowSize: presets.shadow_resolution, chunks: Math.ceil(view.farClip / chunk_m) + 1
});
constants("double", { maxFrame: run.max_frame_seconds, speed: run.speed_mps, chunkMetres: chunk_m });
const markers = performance.markers;
constants("unsigned", { lastFrame: performance.frames - 1, shockFrame: markers.shock,
  panicFrame: markers.panic, joyFrame: markers.exhilaration, smileFrame: markers.amusement,
  leapFrame: markers.leap, slideFrame: markers.slide });
constants("double", performance.course);
constants("double", performance.validation);
const drive = tether.drive;
const [neutral, rest, turn] = [drive.neutralStation, drive.restStation, drive.turnStation]
  .map(station => grip.wrists_m[station]);
const limit = grip.wrists_m.at(-1), recoil = drive.recoilPeriods / performance.course.cadence;
if (!(neutral > 0 && neutral < rest && rest < turn && turn < limit &&
      Number.isSafeInteger(tether.substeps) && tether.substeps > 0 &&
      recoil > 1 / (tether.substeps * run.hz) && drive.followPeriods >= drive.recoilPeriods &&
      drive.steerPeriods > 0)) throw Error("Invalid tether drive");
constants("unsigned", { tetherSteps: tether.substeps });
constants("double", {
  neutralGap: neutral, restGap: rest, rigidGap: limit, lookPull: (turn-rest)/(limit-rest),
  compliance: 2 * recoil * recoil, recoil, follow: drive.followPeriods / performance.course.cadence,
  strafeSpeed: performance.course.dodgeMetres * performance.course.cadence / drive.steerPeriods
});
const stance = Array(performance.frames).fill(0);
for (const [side, code] of [["left", 1], ["right", 2]]) {
  for (const [start, end] of performance.stances[side]) {
    if (!(Number.isInteger(start) && start >= 0 && Number.isInteger(end) && end >= start &&
          end < stance.length && !stance.slice(start, end + 1).some(Boolean)))
      throw new Error("Invalid or overlapping stance");
    stance.fill(code, start, end + 1);
  }
}
header.push(`inline constexpr unsigned char footPlant[]{${stance.join(",")}};`);
constants("float", { minGap: grip.wrists_m[0], maxGap: grip.wrists_m.at(-1),
  herReach: grip.reach_m.her[0] + grip.reach_m.her[1],
  runnerReach: grip.reach_m.runner[0] + grip.reach_m.runner[1] });
constants("float", {
  eyeHeight: run.eye_height_m, link: tether.link_m, ...tether.standIn, ...dimensions, ...tower,
  fov: view.fov, nearClip: view.nearClip, farClip: view.farClip
});
constants("float", { sunX: sunDirection[0], sunY: sunDirection[1], sunZ: sunDirection[2] });
constants("RGB", palette);
header.push("}");
mkdirSync(out, { recursive: true });
writeFileSync(`${out}/config.hpp`, header.join("\n") + "\n");
writeFileSync(`${out}/grasp.hpp`, graspData(
  JSON.parse(readFileSync("art/character/rig/skeleton.json","utf8")), grip, read("handhold")));
header = ["#pragma once", "#include <glm/vec3.hpp>", "namespace hmh::hair::cfg {"];
const hair = read("hair");
const { guideStride, substeps, settle, ...motion } = hair.preview;
constants("unsigned", { guides: hair.guides, points: hair.points_per_guide, strands: hair.strands,
  guideStride, substeps, settle });
constants("float", { damping: hair.damping, gravity: read("gait").gravity_mps2, ...motion });
header.push("struct Proxy { const char* joint; glm::vec3 a,b; float radius; };",
  "inline const Proxy colliders[]{");
for (const { joint, a, b, r } of hair.colliders) {
  const vec = p => "{" + p.map(n => n.toFixed(6) + "f").join(",") + "}";
  if (!/^\w+$/.test(joint) || !(r > 0)) throw Error("Invalid hair collision proxy");
  header.push(`  {"${joint}",${vec(a)},${vec(b)},${r}f},`);
}
header.push("};", "}");
writeFileSync(`${out}/groom.hpp`, header.join("\n") + "\n");
const { paths, bounces, sh_order, partition, sampler, ray } = read("gi");
header = ["#pragma once", "namespace hmh::gi::transport {"];
constants("unsigned", { paths, bounces, order: sh_order, buckets: partition.buckets });
constants("float", { cost: partition.cost, ...ray });
constants("double", sampler);
header.push("}");
writeFileSync(`${out}/transport-config.hpp`, header.join("\n") + "\n");
const { programs, finish, optics, adaptation, eyelids, weave, plates: nails } = read("portrait");
finish.plateWidth = [nails.herDepth, nails.hisDepth];
if (!finish.plateWidth.every(v => Number.isFinite(v) && v > 0)) throw Error("Invalid nail depth");
// Axial curvature of the globe plus the parabolic corneal cap.
const [rx, ry, rz] = optics.globeRadii;
finish.cornealPower = optics.cornealRise *
  (rz / (rx * ry) + 2 * optics.cornealRise / optics.cornealRadius ** 2);
finish.textureSteps = weave.texels;
finish.cottonCount = weave.poplin;
finish.cuffCount = weave.chambray;
const comfort = read("comfort");
const opticsBudget = comfort.optics;
if (!(opticsBudget.flashThreshold > 0 && opticsBudget.flashThreshold <= 0.1 &&
      Number.isInteger(comfort.max_flashes_per_second) && comfort.max_flashes_per_second > 0 &&
      comfort.max_flashes_per_second <= 3)) throw Error("Invalid flash budget");
finish.effectLimit = opticsBudget.flashThreshold / 4;
finish.irisLuma = [sampler.red, sampler.green, sampler.blue];
finish.keyVector = read("lookdev").lighting.diffuse;
finish.melaninAmount = -Math.log(1 - hair.melanin);
finish.redFraction = hair.redness;
finish.strandSpread = read("lookdev").cards.variation;
if (new Set(programs).size !== programs.length || programs.length > 255 ||
    programs.some(name => !/^[a-z]+$/.test(name))) throw Error("Invalid material program table");
writeFileSync(`${out}/programs.hpp`,
  `#pragma once\nnamespace hmh { enum class Program { ${programs.join(", ")} }; }\n`);
const shader = programs.map((name, i) => `static const uint SURFACE_${name} = ${i};`);
for (const [key, value] of Object.entries({ ...finish, ...read("daylight").grade })) {
  if (key === "_source") continue;
  const values = [value].flat();
  if (!/^[A-Za-z]\w*$/.test(key) || !values.every(Number.isFinite)) throw Error(key);
  const type = values.length === 1 ? "float" : "float" + values.length;
  shader.push(`static const ${type} ${key} = ${type}(${values.join(", ")});`);
}
writeFileSync(`${out}/portrait.slang`, shader.join("\n") + "\n");
const { cards, camera, lighting, contour, contact } = read("lookdev");
const { pigment, root, pixels, swatches, crownPoints, collarPoints, crownSteps, dye, across, rearward, ...fibres } = cards;
const { handEye, handAim, ...lenses } = camera;
header = ["#pragma once", "#include <glm/vec3.hpp>", "namespace hmh::studio {"];
constants("unsigned", { liningPositions: finish.liningPositions, pixels, swatches, crownPoints, collarPoints, crownSteps, contourPasses: contour.passes, stillSamples: presets.Cinematic.scene_samples });
constants("float", { ...fibres, ...lenses, nearPlane: read("character").camera.near_m });
constants("glm::vec3", { pigment, root, handEye, handAim, dye, across, rearward });
constants("glm::vec3", lighting);
const { eyeCentre, globeRadii, irisSpokes, ...lens } = optics;
constants("glm::vec3", { eyeCentre, globeRadii });
constants("unsigned", { irisSpokes });
const { herDepth, hisDepth, herFolds, hisFolds, ...plates } = nails;
header.push("namespace plates {");
constants("float", { herDepth, hisDepth });
constants("glm::vec3", { herFolds, hisFolds });
for (const [name, values] of Object.entries(plates)) {
  if (name === "_source") continue;
  if (!/^(his|her)(Aspect|Radius)$/.test(name) || values.length !== 5 ||
      !values.every(v => Number.isFinite(v) && v > 0)) throw Error(name);
  header.push("inline constexpr float " + name + "[]{" + values.map(v => v.toPrecision(8) + "f").join(",") + "};");
}
header.push("}");
header.push("namespace lid {");
const { upper, lower, liner, tear, maxOffset, upperRadius, lowerRadius, ...lashes } = eyelids;
for (const [name, ids] of Object.entries({ upper, lower, liner, tear })) {
  const pair = Array.isArray(ids[0]);
  if (ids.length !== 2 || (pair && ids[0].length !== ids[1].length) ||
      !ids.flat().every(i => Number.isSafeInteger(i) && i >= 0)) throw Error(name);
  const shape = pair ? "[2][" + ids[0].length + "]" : "[2]";
  header.push("inline constexpr unsigned " + name + shape +
    JSON.stringify(ids).replaceAll("[", "{").replaceAll("]", "}") + ";");
}
constants("unsigned", lashes);
constants("float", { maxOffset, upperRadius, lowerRadius });
header.push("}");
header.push("namespace pupil {");
constants("float", { ...adaptation, skyIntensity: finish.skyIntensity });
constants("glm::vec3", { skyColour: finish.skyColour });
header.push("}");
constants("float", { ...lens, eyeIOR: finish.eyeIOR, lipCut: finish.lipCut, mouthZ: finish.oralDepth[0], incisorY: finish.crownHeight[1] });
constants("unsigned", { collarStride: contact.collarStride });
constants("float", { collarTop: contact.collarTop, floorRatio: finish.floorColour[1] / finish.skyColour[1] });
constants("float", { jawRadius: contact.jawRadius, fibreLength: hair.guide_range_m[1] });
constants("glm::vec3", { jawCentre: contact.jawCentre });
header.push("namespace yarn {");
constants("unsigned", { yarns: weave.yarns, texels: weave.texels });
constants("float", { poplin: weave.poplin, chambray: weave.chambray, roughness: weave.roughness });
header.push("}");
header.push(`inline constexpr bool enabled = ${read("flags").character_review};`);
const { _source: markerSource, ...cues } = markers;
header.push(`inline constexpr unsigned cues[]{${Object.values(cues).join(",")}};`);
header.push("}");
writeFileSync(`${out}/lookdev.hpp`, header.join("\n") + "\n");
const fovStops = read("character").camera.vertical_fov_deg;
const standard = comfort.standard;
const [minimum, base, maximum] = fovStops;
if (!(minimum < base && base < maximum && base === view.fov)) throw Error("Invalid FOV limits");
header = ["#pragma once", "namespace hmh::lens {"];
constants("unsigned", { flashLimit:comfort.max_flashes_per_second });
constants("float", { open:opticsBudget.shutterAngle/360, split:opticsBudget.splitPixels,
  blurRadius:opticsBudget.maxBlurPixels });
constants("float", { minimum, base, maximum, vibration:standard.haptics, crop:comfort.crop, pull:standard.camera_motion,
  bob:standard.head_bob, shake:standard.shake, kick:standard.fov_kick });
header.push(`inline constexpr bool fringe = ${standard.chromatic_aberration}, shutter = ${standard.motion_blur};`);
header.push("}");
writeFileSync(`${out}/comfort.hpp`, header.join("\n") + "\n");
const { _source: keySource, ...keys } = input.keys;
const { _source: padSource, ...pad } = input.pad;
writeFileSync(`${out}/display.hpp`,display(read("lettering"),strings));
const commands = Object.keys(keys);
const list = xs=>xs.map(x=>JSON.stringify(x)).join(",");
if (commands.some(id=>!strings.bindings[id] || !keys[id].length || !Number.isInteger(pad[id]) ||
    pad[id]<0 || pad[id]>=input.buttons.length)) throw Error("Incomplete native controls");
const asciiButtons = input.buttons.map(b=>({"←":"Left","→":"Right","↑":"Up","↓":"Down"}[b]??b));
header=["#pragma once","#include <array>", "namespace hmh::input {",
  "enum class Command { "+commands.join(", ")+", none };",
  "inline constexpr const char* titles[]{"+list(commands.map(id=>strings.bindings[id]))+"};",
  "inline constexpr const char* buttons[]{"+list(asciiButtons)+"};",
  "inline constexpr unsigned defaults[]{"+commands.map(id=>pad[id]).join(",")+"};",
  "struct Slot { Command command; const char* name; };",
  "inline constexpr Slot slots[]{"];
for(const id of commands)
  for(const code of keys[id]) header.push(`    {Command::${id}, "${code}"},`);
header.push("};");
constants("int",{dead:input.stick.dead,range:input.stick.range});
header.push("}");
writeFileSync(`${out}/commands.hpp`,header.join("\n")+"\n");
const controls = { keys, pad, finale:read("flags").finale, polar:read("flags").polar, neva:read("flags").neva, australia:read("flags").australia, miami:read("flags").miami, tokyo:read("flags").tokyo, sahara:read("flags").sahara, journey:read("flags").journey, stick:input.stick, buttons:input.buttons, enabled: read("flags").paris_play, hearts: play.hearts };
const { _source: standardNotes, ...normal } = standard;
const { _source: stillNotes, ...reduced } = comfort.reduced_motion;
controls.comfort = {standard:normal,reduced,fov:fovStops};
const { _source: densityNotes, ...densities } = presets.movingGuides;
const strides = Object.fromEntries(Object.entries(densities).map(([name,count])=>{
  const stride = hair.guides / count;
  if (!Number.isSafeInteger(stride) || stride < guideStride || count % guideStride)
    throw Error("Groom does not fit the player or partition count");
  return [name,stride];
}));
const { _source: sizeNotes, ...widths } = presets.widths;
const modes = Object.keys(strides);
if (modes.some((key,i)=> !Number.isSafeInteger(widths[key]) ||
    (key==="smooth" ? widths[key]!==widths.performance : widths[key] <= (widths[modes[i-1]] ?? 0)) ||
    !strings.renderer.names[key]))
  throw Error("Invalid renderer settings");
controls.widths = widths;
controls.autoWidth = presets.autoWidth;
controls.strides = strides;
controls.samples = Object.fromEntries(Object.keys(strides).map(key=>{
  const name = key[0].toUpperCase()+key.slice(1);
  const samples = presets[name].scene_samples;
  if (samples !== 1 && samples !== 4) throw Error("Invalid sample count");
  return [key,samples];
}));
header = ["#pragma once", "namespace hmh::density {"];
constants("unsigned", { ...strides, vertexBufferBytes: presets.vertexBufferBytes });
header.push("struct Mode { unsigned width, stride, samples; };", "inline constexpr Mode modes[]{");
for (const key of modes)
  header.push(`    {${widths[key]},${key},${controls.samples[key]}},`);
header.push("};");
header.push("}");
writeFileSync(`${out}/density.hpp`, header.join("\n") + "\n");
const web = { game:controls, budget: process.argv[3] === "ON" ? read("performance-budget") : null, run, strings, stage: name, pauseKey: input.pause, view: { width: view.width, height: view.height },
  review: { enabled: read("flags").character_review, frames: performance.frames, cues } };
writeFileSync(`${out}/settings.mjs`, Object.entries(web)
  .map(([key, value]) => `export const ${key} = ${JSON.stringify(value)};\n`).join(""));

const { set, landmark } = read("paris");
const { placements, piano, barrel } = read("hazards");
header = ["#pragma once", "#include <array>", "namespace hmh::quay {"];
constants("unsigned", { whiteKeys: piano.whiteKeys, blackKeys: piano.blackKeys });
constants("float", piano.keyboard);
constants("double", { pivot: set.lampHeight, lowPoint: piano.height, leadSteps: piano.leadSteps,
  gravity: read("gait").gravity_mps2, rollFraction: barrel.rollFraction,
  barrelRadius: barrel.large[1] / 2, kegRadius: barrel.small[1] / 2 });
constants("float", { farPlane: landmark.far, barrelLength: barrel.large[0], kegLength: barrel.small[0],
  caseWidth: piano.width, caseDepth: piano.depth });
header.push("enum class Prop { piano, barrel, keg, girder };",
  "struct Crossing { Prop prop; unsigned frame; double x; bool pass; };",
  `inline constexpr std::array<Crossing, ${placements.length}> crossings{{`);
for (const [prop, frame, x, action] of placements) {
  if (!["piano", "barrel", "keg", "girder"].includes(prop) || !Number.isInteger(frame) ||
      frame <= 0 || frame >= performance.frames || !Number.isFinite(x)) throw Error("Invalid Paris event");
  header.push(`    {Prop::${prop}, ${frame}, ${x}, ${action === "pass"}},`);
}
header.push("}};", "}");
writeFileSync(`${out}/paris-config.hpp`, header.join("\n") + "\n");

function playConfig() {
  const rules = read("chaos");
  const manifest = JSON.parse(readFileSync("audio/score/manifest.json", "utf8"));
  const [base, top] = rules.tempo.map(id => manifest.tiers.find(t => t.id === id).bpm);
  const params = read("hazards").play;
  const warn = ["piano", "barrel", "keg", "girder"];
  const step = run.hz / performance.course.cadence;
  function ordered(range, count) {
    if (range.length !== count || !range.every((v,i) => Number.isSafeInteger(v) &&
        v > (range[i-1] ?? 0) && v < performance.frames)) throw Error("Invalid play interval");
    return "{" + range.join(", ") + "}";
  }
  header = ["#pragma once", "#include <array>", "namespace hmh::run::rules {",
    "struct Move { unsigned first, clear, peak, lastClear, last; };",
    "struct Look { unsigned first, peak, last; };",
    "enum class Cue { left, right, jump, centre, slide, pass };",
    "struct Warning { Cue cue; double frames; };",
    `inline constexpr Move leap${ordered(play.jump,5)}, duck${ordered(play.slide,5)};`,
    "inline constexpr Look turns[]{" + play.looks.map(r => ordered(r,3)).join(", ") + "};",
    `inline constexpr bool enabled = ${read("flags").paris_play};`,
    `inline constexpr std::array<Warning,${placements.length}> signals{{`];
  for (const [prop,,,move] of placements) {
    const lead = step * params.warnings[warn.indexOf(prop)];
    if (!["left","right","centre","jump","slide","pass"].includes(move) || !(lead > 0))
      throw Error("Missing play cue");
    header.push(`    {Cue::${move}, ${lead}},`);
  }
  header.push("}};");
  constants("unsigned", { hearts: play.hearts, buffer: Math.ceil(play.bufferSteps * step),
    blend: play.plantFade, loop: play.neutral, initial: rules.initial, points: rules.clearPoints,
    combo: rules.chainSteps, nearUnits: rules.nearUnits, tiers: manifest.tiers.length });
  const smoke = play.smoke;
  if (![...smoke.steer,play.brush].every(([a,b,x])=>Number.isInteger(a)&&a>=0&&Number.isInteger(b)&&a<b&&Math.abs(x)===1))
    throw Error("Invalid Paris smoke replay");
  header.push("struct Pulse { unsigned start,end; int axis; };",
    "inline constexpr Pulse brush{"+play.brush.join(",")+"};",
    "inline constexpr Pulse demoSteer[]{"+smoke.steer.map(v=>"{"+v.join(",")+"}").join(",")+"};");
  constants("unsigned", { demoJump:smoke.jump, demoSlide:smoke.slide });
  constants("double", { closeGap: rules.nearHands * tether.standIn.handWidth, beat: step,
    assist: params.alignSteps * step, radius: params.radius, centre: params.centre, front: params.front,
    speedup: top / base - 1, beamWidth: read("hazards").girder.width });
  header.push("}");
  writeFileSync(`${out}/play.hpp`, header.join("\n") + "\n");
}
playConfig();

// The live course continues at constant distance per course frame after
// the take's opening ramp. Keep positions in metres in the art tools.
function journeyConfig() {
  const { finish, chambers, join, bays, field } = read("world");
  const { crossings, ...sizes } = read("hazards").temple;
  const { takeSpeed, cadence, rampSteps, dodgeMetres } = performance.course;
  const frameAt = z => run.hz * (z/takeSpeed + rampSteps/(2*cadence));
  const start = join[0] * chunk_m, end = join[1] * chunk_m;
  const { warnings, radius } = read("hazards").play;
  const last = chunk_m * finish;
  const [nx, ny, nz] = field.counts;
  const dim = read("gi").quay.reflectionSize - 2;
  if (!(join.length===2 && join[0]===chambers[0] && start<end && end<last &&
        frameAt(start)>placements.at(-1)[1] && frameAt(start)<performance.frames &&
        chambers.every((n,i)=>Number.isSafeInteger(n) && n>(chambers[i-1]??0)) &&
        finish<chambers.at(-1) && bays>0 && field.start[2]<=start &&
        field.start[2]+(nz-1)*field.steps[2]>=last && nz<=dim && nx*ny<=dim)) throw Error("Invalid stage span or light field");
  header = ["#pragma once", '#include "play.hpp"', "namespace hmh::temple {",
    "enum class Trap { boulder, blade, floor, darts };",
    "struct Gate { Trap trap; double frame, metres, x; unsigned chunk; run::rules::Warning signal; };",
    "inline constexpr bool enabled = " + read("flags").journey + ";",
    "inline constexpr std::array<Gate, " + crossings.length + "> gates{{"];
  const cues = {boulder:"left",blade:"slide",floor:"jump",darts:"slide"};
  for (const [i,[kind,z,x]] of crossings.entries()) {
    const roll = kind==="boulder";
    const move = roll && x<0 ? "right" : cues[kind];
    const lead = (run.hz/cadence)*warnings[move==="slide"?3:roll?1:2];
    if (!Object.hasOwn(cues,kind) || !Number.isFinite(x) ||
        !(z>(crossings[i-1]?.[1]??end) && z<last && frameAt(z)-lead>frameAt(end)) ||
        (roll ? !(Math.abs(x)<sizes.stoneRadius+radius &&
          Math.abs(x)+dodgeMetres>sizes.stoneRadius+radius) : x!==0)) throw Error("Invalid gate " + i);
    header.push("    {Trap::" + kind + ", " + [frameAt(z),z,x,Math.floor(z/chunk_m)].join(", ")+
      ", {run::rules::Cue::" + move + ", " + lead + "}},");
  }
  header.push("}};");
  constants("double",{start,end,last,finishFrame:frameAt(last),bay:chunk_m/bays,...sizes});
  const {kit,mechanism,garden} = read("temple");
  if (!(chambers.length===4 && Number.isInteger(garden.banks) && garden.banks>1))
    throw Error("Invalid spillway rhythm");
  constants("double",{galleryBegin:chambers[1]*chunk_m,galleryEnd:chambers[2]*chunk_m});
  constants("unsigned",{banks:garden.banks});
  if (!(mechanism.flights>0 && mechanism.flights<32 && mechanism.flights%2===1))
    throw Error("The centre bolt must have a socket");
  constants("unsigned",{flights:mechanism.flights,teeth:mechanism.teeth});
  constants("double",{trackWidth:blockout.trackWidth,water:read("paris").set.water,
    swing:mechanism.swing,dropLead:mechanism.fallSteps,joint:kit.joint,
    scenery:chambers.at(-1)*chunk_m+kit.reach-last});
  header.push("}");
  writeFileSync(out+"/temple-config.hpp",header.join("\n")+"\n");
}
journeyConfig();

// Distances along the Salt Road use the same clock as the first two
// sets. A recovery changes the rate of travel, never the gate positions.
function saharaConfig() {
  const { join:[start,end], sections, finish:last, kit:{reach:scenery}, sail:{fly} }=read("sahara");
  const { sahara, play:{warnings,radius} }=read("hazards");
  const { crossings, holdSteps, releaseSteps, ...sizes }=sahara;
  const { takeSpeed,cadence,rampSteps,dodgeMetres }=performance.course;
  const frameAt=z=>run.hz*(z/takeSpeed+rampSteps/(2*cadence));
  const steps=beats=>Math.round(run.hz*beats/cadence);
  if (!(start===sections[0] && end<sections[1] && last<sections.at(-1) &&
        start<end && last>sections.at(-2) && end-start===chunk_m*2 &&
        start>read("hazards").temple.crossings.at(-1)[1]+tether.link_m &&
        sections.every((v,i)=>v>(sections[i-1]??0)) && steps(releaseSteps)>0 && steps(holdSteps)>0))
    throw Error("Invalid desert run-out");
  header=["#pragma once",'#include "play.hpp"',"namespace hmh::sahara {",
    "enum class Hazard { tumble, squall, silt };",
    "struct Gate { Hazard hazard; double frame, metres, x; unsigned chunk; run::rules::Warning signal; };",
    "inline constexpr bool enabled = "+read("flags").sahara+";",
    "inline constexpr std::array<Gate, "+crossings.length+"> gates{{"];
  for (const [i,[kind,z,x]] of crossings.entries()) {
    const stone=kind==="tumble";
    const cue=stone ? (x>0 ? "left" : "right") : kind==="silt" ? "jump":"slide";
    const lead=run.hz/cadence*warnings[stone ? 1 : kind==="silt" ? 2 : 3];
    if (!(["tumble","silt","squall"].includes(kind) && z<last &&
        frameAt(z)-lead>frameAt(i?crossings[i-1][1]:end) &&
        (stone ? Math.abs(x)<sizes.stoneRadius+radius &&
        Math.abs(x)+dodgeMetres>sizes.stoneRadius+radius : x===0)))
      throw Error("Invalid desert crossing "+i);
    header.push("    {Hazard::"+kind+", "+[frameAt(z),z,x,Math.floor(z/chunk_m)].join(", ")+
      ", {run::rules::Cue::"+cue+", "+lead+"}},");
  }
  header.push("}};");
  const deflection=Math.atan2(fly[2],2*fly[1]);
  constants("double",{start,end,last,finishFrame:frameAt(last),scenery,deflection,...sizes});
  const {wind,front}=read("sahara").look;
  constants("float",{sandWind:wind,front});
  constants("unsigned",{hold:steps(holdSteps),release:steps(releaseSteps)});
  header.push("}");
  writeFileSync(out+"/sahara-config.hpp",header.join("\n")+"\n");
}
saharaConfig();

// These sets have moving props that settle on an authored
// footprint before the first shoulder can enter it.
function gateArray(name,layouts,crossings,sizes,last,end,station,flag) {
  const {play:{radius,warnings},girder}=read("hazards");
  const {cadence,dodgeMetres}=performance.course;
  const kinds=Object.keys(layouts);
  header=["#pragma once",'#include "play.hpp"',"namespace hmh::"+name+" {",
    "enum class Hazard { "+kinds.join(", ")+" };",
    "struct Gate { Hazard hazard; double frame, metres, x, halfWidth, halfDepth; unsigned chunk; run::rules::Warning signal; };",
    "inline constexpr bool enabled = "+read("flags")[flag]+";",
    "inline constexpr std::array<Gate, "+crossings.length+"> gates{{"];
  for(const [i,[kind,z,x]] of crossings.entries()) {
    const layout=layouts[kind];
    const jump=layout==="jump", duck=layout==="slide";
    const cue=jump?"jump":duck?"slide":x<0?"right":"left";
    const [w,d]=jump||duck ? [blockout.trackWidth,jump?sizes.bandDepth:girder.width] : layout;
    const lead=run.hz/cadence*warnings[jump?2:duck?3:0];
    if(!(kinds.includes(kind) && w>0 && d>0 && z+d/2+tether.link_m<last &&
        station(z)-lead>station(i?crossings[i-1][1]:end) && Number.isFinite(x) &&
        (jump || duck ? x===0 : Math.abs(x)===w/2 && dodgeMetres>radius && w<blockout.trackWidth/2)))
      throw Error("Invalid "+name+" crossing "+i);
    header.push("    {Hazard::"+kind+", "+[station(z),z,x,w/2,d/2,
      Math.floor(z/chunk_m)].join(", ")+", {run::rules::Cue::"+cue+", "+lead+"}},");
  }
  header.push("}};");
}
function crossingConfig(name, clear, layouts) {
  const {join:[start,end],finish:last,sections}=read(name);
  const {[name]:{crossings,...sizes},sahara}=read("hazards");
  const {takeSpeed,cadence,rampSteps}=performance.course;
  const station=z=>run.hz*(z/takeSpeed+rampSteps/(2*cadence));
  const kinds=Object.keys(layouts);
  if (!(start===sections[0] && start>clear && end-start===2*chunk_m && end<sections[1] &&
        sections.every((v,i)=>Number.isFinite(v) && v>(sections[i-1]??0)) &&
        last>sections.at(-2) && last+chunk_m===sections.at(-1) &&
        sizes.underside===sahara.clothLow && sizes.bandDepth===sahara.wetDepth &&
        crossings.length===placements.length && kinds.every(kind=>crossings.some(c=>c[0]===kind))))
    throw Error("Invalid route through "+name);
  gateArray(name,layouts,crossings,sizes,last,end,station,name);
  constants("double",{start,end,last,finishFrame:station(last),...sizes});
  return {crossings,last,end};
}

function tokyoConfig() {
  const {tokyo:t,sahara}=read("hazards");
  const prior=sahara.crossings.at(-1);
  const clear=prior[1]+(tether.link_m+sahara.stoneRadius)/(1+barrel.rollFraction);
  const {crossings,last,end}=crossingConfig("tokyo",clear,{
    arcade:[t.caseSpan,t.caseRise], cans:"jump", awning:"slide", vend:[t.caseSpan,t.caseDepth],
    crowd:[t.crowdSpan,t.crowdSpan], whisker:"slide", wake:"jump"
  });
  const {kit,rail,fish,motion,look}=read("tokyo");
  const {pose,walkers,drop:[slacken,taut],...swing}=motion;
  const {cars,pitch,deck,ratio,lead}=rail;
  const {length,girth,wide,rings,head,split,fins,bells,mark,answer,glide}=fish;
  const {shoulderWidth,stature}=tether.standIn;
  constants("unsigned",{cars,rings,fins,bells,walkers});
  constants("double",{slacken,taut,pitch,deck,ratio,lead,length,girth,wide,head,split,mark,answer,...swing,
    street:read("gi").quay.settsWidth,railX:kit.viaduct,curb:kit.curb,joint:kit.joint,walk:kit.walk,
    top:kit.awning,arm:shoulderWidth/2,hip:stature/2,scenery:kit.reach});
  constants("float",{rainWind:look.rainWind});
  if (glide.length!==pose.length || glide.at(-1)<last || glide[0]<=end ||
      crossings.find(c=>c[0]==="awning")[1]!==lead || mark!==crossings.at(-2)[1] ||
      answer!==crossings.at(-1)[1]) throw Error("Invalid Rain Bell cue");
  header.push("struct Pose { double at, x, y, ahead, yaw, pitch, roll; };",
    "inline constexpr Pose poses[]{");
  for (const [i,key] of pose.entries()) {
    if(!(glide[i]>(glide[i-1]??0) && key.length===6 && key.every(Number.isFinite)))
      throw Error("Invalid Rain Bell pose");
    header.push("    {"+[glide[i],...key].join(", ")+"},");
  }
  header.push("};");
  header.push("}");
  writeFileSync(out+"/tokyo-config.hpp",header.join("\n")+"\n");
}
tokyoConfig();

function miamiConfig() {
  const {tokyo,miami:m}=read("hazards");
  const clear=tokyo.crossings.at(-1)[1]+tether.link_m+tokyo.bandDepth/2;
  const {crossings}=crossingConfig("miami",clear,{
    parasol:[m.parasolSpan,m.parasolDepth], boards:"jump", banner:"slide",
    breaker:"jump", cooler:[m.chestSpan,m.chestDepth]
  });
  if (crossings.filter(([kind])=>kind==="breaker").length!==2 ||
      read("miami").join[0]>read("tokyo").finish)
    throw Error("Bad approach to Miami Beach");
  const {kit,boat,weather,look,squares}=read("miami");
  const {length,beam,abscissa,ratio,runup,brace,travel}=boat;
  constants("double",{...weather,length,beam,abscissa,ratio,runup,brace,travel,scenery:kit.reach,
                      water:look.waterLine,kerb:kit.kerb,swell:squares.Ripples[1]});
  header.push("}");
  writeFileSync(out+"/miami-config.hpp",header.join("\n")+"\n");
}
miamiConfig();

function australiaConfig() {
  const {australia:a,miami,sahara}=read("hazards");
  const {kit,hop,join,motion,station,look}=read("australia");
  const clear=miami.crossings.at(-1)[1]+miami.bandDepth/2+tether.link_m;
  const diameter=2*a.stoneRadius;
  const {crossings,last}=crossingConfig("australia",clear,{
    stone:[diameter,diameter], log:"jump", mob:[a.mobSpan,a.mobDepth],
    bough:"slide", fire:[a.flameSpan,a.bandDepth]
  });
  if(join[0]>read("miami").finish || kit.road!==blockout.trackWidth ||
     kit.ground+chunk_m!==join[0] || kit.reach!==last+view.farClip ||
     a.stoneRadius!==sahara.stoneRadius || hop.planted<=0 || hop.ticks<=hop.planted)
    throw Error("Bad floodway, stone or gait in Ember Creek");
  for(const type of ["mob","fire"]) {
    const pair=crossings.filter(([kind])=>kind===type);
    if(pair.length!==2 || pair[0][2]!==-pair[1][2])
      throw Error("Ember Creek needs opposing "+type+" lanes");
  }
  const fronts=crossings.filter(([kind])=>kind==="fire").map(([,m,x])=>[Math.sign(x),m]);
  if(JSON.stringify(fronts)!==JSON.stringify(motion.fronts) || station.turn<=0 ||
      motion.flameHeight<a.underside || motion.breathe<=0 || motion.beat<=0)
    throw Error("Ember Creek motion marks");
  constants("double",{scenery:kit.reach,hopSpeed:hop.speed,turn:station.turn,
    joint:kit.joint,breeze:motion.breeze,beats:motion.beat,fireline:motion.fireline,
    crosswind:look.crosswind,updraft:look.updraft,reach:look.range});
  const stops=hop.mobs.map(cast=>cast.map(([,colour,size,y,z,first,n],i)=>{
    if(!(hop.coats[colour] && size>0 && size<=hop.body && (i ? y>blockout.trackWidth/2 : y===0 && z===0) &&
         first>=0 && Number.isInteger(first) && Number.isInteger(n) && n>0))
      throw Error("Ember Creek cast marks");
    return first+n*hop.ticks+hop.planted;
  }));
  if(stops.length!==fronts.length || !stops.every(mob=>mob[0]===Math.max(...mob) &&
      mob[0]===stops[0][0] && mob.length===stops[0].length) || !(hop.ready>0 && hop.ready<1))
    throw Error("Ember Creek crossing timing");
  constants("double",{ready:hop.ready});
  constants("unsigned",{period:hop.ticks,plant:hop.planted,landing:stops[0][0],
    hold:hop.hold,members:stops[0].length});
  // Keep an acoustic mark at each toe plant. Convert the two groups to
  // their common local coordinates before mirroring in the player.
  const stride=hop.speed*hop.ticks/run.hz;
  header.push("struct Touch { unsigned group, tick, coat; double across, ahead; };",
    "inline constexpr Touch contacts[]{");
  for(const [group,cast] of hop.mobs.entries()) {
    for(const [,coat,,y,z,first,count] of cast) for(let j=1;j<=count;++j) {
      const foot=y-stride*(count-j);
      header.push("    {"+[group,first+j*hop.ticks,coat,foot,z].join(", ")+"},");
    }
  }
  header.push("};","struct Hub { double x,y,metres; };","inline constexpr Hub pumps[]{");
  for(const hub of station.hubs) header.push("    {"+hub.join(", ")+"},");
  header.push("};");
  header.push("}");
  writeFileSync(out+"/australia-config.hpp",header.join("\n")+"\n");
}
australiaConfig();

function nevaConfig() {
  const {neva:n,australia:a}=read("hazards");
  const {join,kit,action,sections,bridge,lion,pier,harbour,audience,
    strike,surge,props,look}=read("neva");
  const clear=a.crossings.at(-1)[1]+a.bandDepth/2+tether.link_m;
  const stand=[n.tripodSpan,n.tripodDepth], box=[n.chestSpan,n.chestDepth];
  const {crossings,last}=crossingConfig("neva",clear,{
    tripod:stand, casework:box, banner:"slide", ball:"jump", bitts:box,
    canopy:"slide", hawser:"jump", fenders:stand, hinge:"jump"
  });
  const [first,steps,landing,straight,impact]=sections;
  const [photo,,,other,sphere,bitts,,,,hinge]=crossings;
  if (join[0]!==read("australia").finish || first!==kit.ground+chunk_m ||
      kit.road!==blockout.trackWidth || kit.reach!==last+view.farClip ||
      !(kit.water<kit.landing && kit.landing<0 && kit.bend>0 && kit.bend<90) ||
      photo[0]!=="tripod" || other[0]!=="tripod" || photo[2]!==-other[2] ||
      sphere[0]!=="ball" || !(steps<sphere[1] && sphere[1]<landing && bitts[1]<straight) ||
      hinge[0]!=="hinge" || hinge[1]!==action.crest || action.impact!==impact ||
      !(straight<action.streak && action.streak<impact && impact<action.crest) ||
      lion.at[1]!==sphere[1] ||
      (action.crest-straight)%pier.raft || kit.landing!==-pier.risers*blockout.kerb ||
      pier.turnSegments!==straight-landing || !(bridge.length>bridge.opening && bridge.opening>0 &&
      bridge.sweep>0 && bridge.openingAngle+bridge.sweep<90 && bridge.centre>last))
    throw Error("White Night needs a clear run from the lion to a single impact");
  constants("double",{steps,landing,straight,drop:kit.landing,bend:kit.bend,water:kit.water,
    joint:kit.joint,road:kit.road,scenery:kit.reach,...action,
    raft:pier.raft,rail:kit.rail,bridge:bridge.centre,span:bridge.opening,skew:bridge.skew,leaf:bridge.openingAngle,
    lift:bridge.sweep,ball:lion.ball,seat:lion.seat,wind:lion.wind,paw:lion.lift,
    ledge:lion.plinth+lion.stand,toss:lion.toss,skip:lion.skip});
  const [bob,phase,heel]=harbour.motion, [dx,dy,dz]=strike.drift;
  constants("double",{bob,phase,heel,glance:audience.turn,raise:audience.raise,
    hitX:strike.x,hitY:strike.y,rock:strike.radius,dx,dy,dz,spin:strike.spin,
    tail:strike.trail,sink:strike.submerge,heat:strike.heat,
    rise:surge.rise,hang:surge.hang,jet:surge.throw,collar:surge.collar,spread:surge.spread,
    surge:surge.reach,travel:surge.travel,buoy:surge.buoy,spill:surge.spill,
    crosswind:look.crosswind,updraft:look.back,opening:props.opening,sole:props.sole,release:props.release,wing:pier.wing,
    cabinet:props.caseTop});
  constants("unsigned",{plumes:surge.plumes,viewers:audience.poses.length,boats:harbour.skiffs.length});
  header.push("}");
  writeFileSync(out+"/neva-config.hpp",header.join("\n")+"\n");
}
nevaConfig();

function polarConfig() {
  const {polar:p,neva:n}=read("hazards");
  const {join,kit,sections,arc,look:wind}=read("polar");
  const clear=n.crossings.at(-1)[1]+n.bandDepth/2+tether.link_m;
  const ice=[p.bladeSpan,p.bladeDepth];
  const {crossings,last}=crossingConfig("polar",clear,{
    slot:"jump",blade:ice,arch:"slide",column:ice,powder:[p.fanSpan,p.fanDepth],fracture:"jump"
  });
  const [,entry,deep,climb,exit,breakAt,impact]=sections;
  const [,blade,low,,gap,high,first,,second,crack]=crossings;
  if (join[0]!==read("neva").finish || kit.ground+chunk_m!==join[0] || kit.reach!==last+view.farClip ||
      kit.road!==blockout.trackWidth || !(kit.water<kit.drop && kit.drop<0) ||
      !(blade[1]<entry && entry<low[1] && low[1]<deep && deep<gap[1] && gap[1]<climb &&
        climb<high[1] && high[1]<exit && exit<first[1] && second[1]<breakAt && impact<crack[1]) ||
      low[0]!=="arch" || high[0]!=="arch" || first[0]!=="powder" || second[0]!=="powder" ||
      !(first[1]<arc.begin && arc.begin<second[1] && second[1]<arc.end && arc.end<impact &&
        arc.degrees>0 && arc.degrees<view.fov) ||
      first[2]!==-second[2] || crack[0]!=="fracture")
    throw Error("Blue Passage needs two low arches, two avalanches and one calving");
  constants("double",{entry,deep,climb,mouth:exit,breakAt,impact,crack:crack[1],drop:kit.drop,
    turn:arc.begin,straight:arc.end,bend:arc.degrees,crosswind:wind.crosswind,updraft:wind.updraft,
    water:kit.water,joint:kit.joint,road:kit.road,shoulder:kit.edge,scenery:kit.reach});
  const {apron,rookery:r,tongues:t,calve:c,fall:f,acting}=read("polar");
  const [cross,rest]=r.crossing, [across,forward,height]=f.source;
  if(!(cross<rest && r.steps>0 && r.steps%2===0 && f.lead>f.rest && f.rest>0 && f.plumes>1 &&
       c.rise>0 && c.rise<c.hang && c.rise<c.cooling && c.jets>0 && c.delay<c.rise &&
       c.pieces%2===1 && c.spread>0 && c.drain>0 && f.rollers>0 &&
       r.birds.every(row=>row[3]>0 && [0,1].includes(row[4]) && row.every(Number.isFinite))))
    throw Error("Invalid ice animation range");
  header.push("namespace pose {");
  constants("double",{wind:apron.wind,flutter:apron.flutter,bob:t.bob,tilt:t.tilt,freq:t.freq,
    ledgeX:r.ledge[0],ledgeZ:r.ledge[1],ledgeHeight:r.ledge[2]+r.height,
    splitX:c.contact[0],splitZ:c.contact[1],cross,rest,step:r.stride,lift:r.lift,roll:r.roll,beat:r.beat,look:r.turn,
    across,forward,height,lead:f.lead,settle:f.rest,lip:f.height,width:f.width,
    fan:f.fan,drift:f.drift,trail:f.trail,tumble:f.tumble,
    keel:c.foot,rotation:c.rotation,slump:c.slump,split:c.split,crumble:c.crumble,
    delay:c.delay,cooling:c.cooling,rebound:c.bob,fling:c.fling,hang:c.hang,rise:c.rise,
    spread:c.spread,drain:c.drain,jetBase:c.lip,...acting});
  constants("unsigned",{steps:r.steps,pieces:c.pieces,jets:c.jets,rollers:f.rollers,plumes:f.plumes});
  header.push("struct Pivot { double x, y, z; };");
  constants("Pivot",{foot:r.foot,wings:r.wings,head:r.pivot});
  header.push("struct Bird { double size; bool walks; };",
     "inline constexpr std::array<Bird,"+r.birds.length+"> birds{{",
     ...r.birds.map(row=>"    {"+row[3]*r.height+", "+Boolean(row[4])+"},"),"}};","}");
  header.push("}");
  writeFileSync(out+"/polar-config.hpp",header.join("\n")+"\n");
}
polarConfig();

const flightLayouts={
  drop:"side",flyer:"side",tow:"jump",silk:"slide",
  pod:"side",boom:"jump",hatch:"side",spar:"slide",vent:"side",panel:"side"
};
function flightConfig() {
  const {join,collar,shield,home,counts,spacing}=read("flight");
  const {flight:{crossings,...sizes},polar}=read("hazards");
  const {takeSpeed,cadence,rampSteps}=performance.course;
  const station=z=>run.hz*(z/takeSpeed+rampSteps/(2*cadence));
  const layouts=Object.fromEntries(Object.entries(flightLayouts).map(([k,v])=>[k,v==="side"?[sizes.span,sizes.depth]:v]));
  const seams=[join,collar,shield];
  const sky=new Set(["drop","flyer","tow","silk"]);
  if (!(join[0]===read("polar").finish && sizes.span===polar.bladeSpan && sizes.depth===polar.bladeDepth &&
        sizes.bandDepth===polar.bandDepth && sizes.underside>read("flight").kit.head &&
        counts[0]===counts[1] && counts[2]>counts[0] && spacing[2]<spacing[0] &&
        counts.reduce((a,b)=>a+b)===crossings.length && crossings.at(-1)[1]===home[0] &&
        home[1]===home[0]+4*chunk_m && Object.keys(layouts).every(k=>crossings.some(c=>c[0]===k))))
    throw Error("The Long Way Home needs three complete flights and a clear landing");
  let at=0;
  for (const [j,[start,end]] of seams.entries()) {
    if (end-start!==2*chunk_m || (at && start<=crossings[at-1][1]+tether.link_m)) throw Error("Blocked dissolve");
    for (let i=0;i<counts[j];++i) {
      const [kind,z]=crossings[at++];
      if (sky.has(kind)===(j===1) || z!==end+chunk_m+i*spacing[j])
        throw Error("Flight gate outside the formation at "+z);
    }
  }
  const [start,end]=join, [dock,orbit]=collar, [entry,clouds]=shield, [flare,last]=home;
  gateArray("flight",layouts,crossings,sizes,last,end,station,"finale");
  constants("double",{start,end,dock,orbit,entry,clouds,flare,last,skyFrame:station(dock),
    dockFrame:station(entry),finishFrame:station(last),...sizes});
  constants("unsigned",{first:counts[0],second:counts[1],encore:counts[2]});
  const {clips,...acting}=read("flight").acting;
  const {brake,upright,plant,compression,settle}=acting;
  if (!(flare<brake && brake<upright && upright<plant && plant<compression && compression<settle && settle<last))
    throw Error("Plant before compressing, then settle");
  header.push("namespace acting {");
  constants("float",acting);
  const columns="roll,yaw,arch,neck,spread,shin,toe,elbow,wrist,sweep";
  header.push("struct Key { float "+columns+"; };");
  for (const name of ["spread","coast","cup","spear","open"]) {
    if (clips[name].length!==columns.split(",").length) throw Error("Missing flight key "+name);
    constants("Key",{[name]:clips[name]});
  }
  header.push("}}");
  writeFileSync(out+"/flight-config.hpp",header.join("\n")+"\n");
}
flightConfig();

function airspaceConfig() {
  const {formation,approach}=read("airspace");
  const {kit}=read("flight");
  const {load,suit}=read("formation");
  const {skeleton,collar}=read("orrery");
  if (!(approach.appear>approach.formed && approach.formed>approach.line &&
      approach.line>approach.yieldStart && approach.yieldStart>approach.yieldEnd &&
      approach.yieldEnd>tether.link_m && formation.glimpse>formation.resolve))
    throw Error("Airborne approaches must leave time for a signal and for both hands to pass");
  header=["#pragma once","namespace hmh::flight::motion {"];
  constants("double",{...formation,...approach,clearance:kit.clear,low:kit.low,eye:kit.head,
    tolerance:kit.joint,chest:suit.belt,freight:load.level,
    firstCollar:collar.centres[0],tail:(skeleton.long+2)*skeleton.bay/2});
  header.push("}");
  writeFileSync(out+"/flight-blocking.hpp",header.join("\n")+"\n");
}
airspaceConfig();

{
  const {volume}=read("atmosphere");
  const {side,height,workers,layers,cells,...medium}=volume;
  if (height*16!==side || cells*2**(layers+1)!==side ||
      (side&(side-1)) || layers<8 || workers<1 || medium.passes!==3 || medium.forward+medium.ambient!==1)
    throw Error("Misaligned flight volume");
  header=["#pragma once","namespace hmh::skyfall {"];
  constants("unsigned",{side,height,workers,layers,cells});
  constants("float",medium);
  header.push("}");
  writeFileSync(out+"/skyfall.hpp",header.join("\n")+"\n");
}

{
  const {maps:{quays:q},volume:{side}}=read("atmosphere");
  const {promenade:p,city,track,approach:a}=read("daybreak");
  const {set,arcade,landmark}=read("paris");
  const scale=2*q.water*side/set.riverWidth;
  const [walk,wall,canopy,street]=q.terrace;
  const {pale,slate,road,river,leaf,sinuosity}=q;
  const {districtWidth,districtLength,squares,parcels,spanSteps,upper,dormer,harbour,roofLight,
         copper,bark,canvas}=p;
  const {riverX,riverY,closeView,wide,cloudOut}=city;
  const {incline,approachTilt}=track;
  if(!(a.fadeRadius<a.blendRadius && a.blendRadius<districtLength && squares>1 &&
       parcels>1 && spanSteps>1 && q.piers>1 && q.sinuosity.length===3 &&
       street>canopy && canopy>wall && wall>walk && walk>0 && scale>0))
    throw Error("Invalid river approach");
  header=["#pragma once","#include <glm/vec3.hpp>","namespace hmh::gi::arc::town {"];
  constants("unsigned",{squares,parcels,spanSteps,arches:arcade.arches,relief:a.relief});
  constants("float",{districtWidth,districtLength,upper,dormer,harbour,roofLight,
    riverX,riverY,closeView,wide,cloudOut,incline,approachTilt,delivery:city.delivery,
    walk,wall,canopy,street,scale,water:q.water*side,period:side/q.piers,deck:q.bridge,
    barge:set.bargeLength*scale,beamWidth:set.bargeBeam*scale,tree:set.treeHeight*scale,
    cornice:set.corniceHeight*scale,base:-set.water*scale,step:arcade.frontage*scale,
    garden:q.islets,alley:q.width,lightWell:q.wing,
    towerSpan:tower.widthFt*landmark.metresPerFoot*scale,
    towerX:landmark.towerX*scale,distance:landmark.towerDistance*scale});
  constants("glm::vec3",{pale,slate,road,river,leaf,copper,bark,canvas,sinuosity,verdure:a.verdure});
  header.push("}");
  writeFileSync(out+"/aerial.hpp",header.join("\n")+"\n");
}

{
  const {maps:{sun,sky,shadow,quays},volume:{side}}=read("atmosphere");
  const {set,landmark}=read("paris");
  const {join,collar,shield,home,acting}=read("flight");
  const {track,day,limb,city,approach,promenade,corona}=read("daybreak");
  const {capture,image}=read("afterglow");
  const omit=({_source,...record})=>record;
  const settings={...omit(image),bandLo:capture.bottom,bandHi:capture.top,...omit(track),...omit(day),...omit(limb),...omit(city),...omit(approach),...omit(corona),
    backdropSize:landmark.far,roofLight:promenade.roofLight,
    spacing:1/quays.piers,bank:quays.water,
    caster:4*quays.water*side*set.corniceHeight/set.riverWidth,
    beamColour:sun,skyColour:sky,shadowColour:shadow,pitch:1/side,enter:join[0],leave:join[1],
    dock:collar[0],orbit:collar[1],entry:shield[0],clouds:shield[1],home:home[0],end:home[1],
    plant:acting.plant,upright:acting.upright,brake:acting.brake};
  if(2*Math.hypot(limb.altitude,Math.sqrt(2*limb.altitude*limb.radius))>=limb.earthWidth ||
     track.fall*3>collar[0]-join[0] || track.landing<=0 || acting.upright>=acting.plant ||
     corona.core>=corona.fringe) throw Error("Invalid approach or orbital view");
  header=["#pragma once","#include <glm/vec3.hpp>","namespace hmh::gi::arc {"];
  constants("float",{landing:track.landing,runIn:track.runIn,wake:corona.wake,wakeEnd:corona.wakeEnd});
  constants("glm::vec3",{sun:day.sun,direct:day.direct,key:limb.key,beam:limb.beam,
                         fire:corona.flame,ember:corona.ember});
  header.push("}");
  writeFileSync(out+"/daybreak.hpp",header.join("\n")+"\n");
  const shader=Object.entries(settings).map(([key,v])=>{
    if(![v].flat().every(Number.isFinite)) throw Error("Bad flight colour "+key);
    const type=Array.isArray(v)?"float3":"float";
    return "static const "+type+" arc_"+key+" = "+type+"("+[v].flat().join(", ")+");";
  });
  writeFileSync(out+"/daybreak.slang",shader.join("\n")+"\n");

  const {columns,rows,span,levels,bottom,top,disc,samples,...quality}=capture;
  if(columns*span*levels<=0 || levels!==3 || !(top>bottom) ||
     columns*(shield[1]-collar[0])!==span*rows || samples<disc || disc<=0)
    throw Error("Invalid station light field");
  const {mean,kit}=read("flight");
  header=["#pragma once",'#include "flood-config.hpp"',"namespace hmh::gi::orbital {"];
  constants("unsigned",{columns,rows,levels,disc,samples});
  constants("float",{...quality,span,bottom,top,from:collar[0],epsilon:kit.joint,
     hue:image.hullTint,blockade:image.blockade});
  constants("glm::vec3",{up:day.up,down:day.down,star:day.sun,warm:day.direct,
    earthshine:limb.earthshine,deep:limb.darkSky,pole:limb.axis,key:limb.key,beam:limb.beam});
  header.push("inline constexpr flood::Return paint[]{");
  for(const [key,v] of Object.entries(mean)) if(key!=="_source") {
    if(!/^[A-Za-z]+$/.test(key) || v.length!==3 || !v.every(n=>n>=0 && n<=1))
      throw Error("Invalid flight return");
    header.push('    {"'+key+'-colour", {'+v.map(n=>n.toFixed(7)+'f').join(', ')+'}},');
  }
  header.push("};","}");
  writeFileSync(out+"/afterglow.hpp",header.join("\n")+"\n");
}

// A guarded region of zero river visibility holds a 3 by 3 array of
// coefficient strips. Keep the virtual eyes in the street's material.
{
  const {field,mirror,look,mean,join:[enter,leave],finish}=read("tokyo");
  const {counts:[nx,ny,nz],spare:[left,top],bias,start,steps,capture,skyTop,skyBase,sun,direct}=field;
  const {zero,stride,columns,tiles,cols,rows,slope,taps,depth}=mirror;
  if (zero>enter || zero+stride*(tiles-1)<finish || tiles%columns || cols!==rows*2 ||
      start[2]>enter || start[2]+(nz-1)*steps[2]<finish || bias!==read("gi").quay.coefficientBias)
    throw Error("Incomplete city field");
  const {commuters,wetCast,interior,motion:strideInfo}=read("tokyo");
  const {rounds:windowBounces,rolloff:windowRings,roofGain:reflector,floorGain:shopFloor,
         surfaceGain:shopExposure,limit:windowRange,prior:shopPrior}=interior;
  if(windowBounces<1 || windowBounces>read("gi").bounces || windowRings<0 ||
     windowRange<=0 || shopPrior<0 || shopPrior>1) throw Error("Invalid shop relighting");
  const {crowdSpan}=read("hazards").tokyo;
  const {frames:walkFrames,contactRows,taps:walkTaps,columns:walkColumns}=wetCast;
  const streams=commuters.cast.length;
  if(walkColumns!==columns || streams*walkFrames!==2*tiles || rows%2 ||
     contactRows*4!==rows/2 || walkTaps<1 || walkFrames<2 || strideInfo.walkers+2!==columns)
    throw Error("Crossing reflections and street sheet do not match");
  const size={nx,ny,nz,left,top,columns,tiles,cols,rows,taps,walkFrames,contactRows,walkTaps,streams};
  const scales={bias,zero,stride,slope,depth,spacing:crowdSpan,spread:crowdSpan*columns};
  const vectors={start,steps,capture,skyTop,skyBase,sun,direct};
  header=["#pragma once",'#include "flood-config.hpp"',"namespace hmh::gi::neon {"];
  constants("unsigned",{windowBounces,windowRings});
  constants("float",{windowRange,reflector,ceilingLow:look.shopHeight-start[1],ceilingHigh:look.shopHeight});
  constants("glm::vec3",{shopLeft:look.warm,shopRight:look.cool});
  constants("float",{shopReturn:look.windowGain});
  constants("unsigned",size);
  constants("float",scales);
  constants("glm::vec3",vectors);
  header.push("inline constexpr flood::Return paint[]{");
  for(const [key,value] of Object.entries(mean)) if(key!=="_source"){
    if(!/^[A-Za-z]+$/.test(key) || value.length!==3 || !value.every(n=>n>=0 && n<=1))
      throw Error("Invalid Tokyo surface mean");
    header.push('    {"'+key+'-colour", {'+value.map(v=>v.toFixed(7)+'f').join(', ')+'}},');
  }
  header.push("};","}");
  writeFileSync(out+"/neon-config.hpp",header.join("\n")+"\n");
  const {_source,...air}=look;
  const {palette,kit,rail,ink,motion,squares}=read("tokyo");
  const lamps={pupil:[motion.eyeSpan,motion.eyeLift,motion.eyeOut],
    amber:ink.gold,foam:ink.aqua,lamp:ink.white,tube:palette.Tube[2],
    street:read("gi").quay.settsWidth,band:kit.curb/2,
    bead:(read("hazards").barrel.small[1]-kit.joint)/look.crestRadii,
    beam:[rail.width/6,rail.height/3,-rail.nose/16],wheel:rail.wheel};
  const defs={...size,...vectors,...scales,...air,...lamps,rough:squares.Rain[5],enter,leave,
    windowRange,shopFloor,shopExposure,shopPrior};
  const shader=Object.entries(defs).map(([key,value])=>{
    const type=Array.isArray(value)?"float"+value.length:key in size?"uint":"float";
    return "static const "+type+" city_"+key+" = "+type+"("+[value].flat().join(", ")+");";
  });
  writeFileSync(out+"/neon.slang",shader.join("\n")+"\n");
}


// Miami fills zero-visibility regions above and beside the Tokyo strips.
// Keep the traced sun separate so it can retain its full ground resolution.
{
  const {field,mean,join:[enter,leave],finish,solar,look,squares,studio,kit,boat,mirror,cloud}=read("miami");
  const {counts:[nx,ny,nz],bias,start,steps,sun,direct,skyTop,skyBase,capture,
    patchA,patchB,patchC,patchD,gloss}=field;
  const {across,along,from,extent,height,sub,spread}=solar;
  const {shaftSides,channel,reef,promenade}=kit;
  if (!(start[2]<=enter && start[2]+(nz-1)*steps[2]>=finish+tether.link_m &&
        bias===read("gi").quay.coefficientBias &&
        across*extent[1]===along*extent[0] && from[1]+extent[1]>=finish &&
        boat.abscissa>reef+boat.beam && boat.brace>0 && boat.brace<1 &&
        sun.join()=== [studio.directions[0],studio.directions[2],-studio.directions[1]].join()))
    throw Error("Check the Riptide Radio probe, channel and caster bounds");
  const locations={A:patchA,B:patchB,C:patchC,D:patchD,gloss};
  const points=Object.fromEntries(Object.entries(locations).flatMap(([k,[x,y]])=>[[k+"x",x],[k+"y",y]]));
  const launches=read("hazards").miami.crossings.filter(([kind])=>kind==="breaker").length;
  const piers=kit.towers.map(([x,z],i)=>({x,z,i})).filter(t=>t.z>channel);
  const size={nx,ny,nz,...points,across,along,sub,samples:solar.disc,contact:solar.sky,
              launches,mirrorViews:shaftSides,mirrorTile:mirror.tile,mirrorRows:launches+piers.length};
  const floats={bias,reach:kit.rise,bank:kit.reef,left:from[0],back:from[1],height,spread,sx:extent[0],sz:extent[1],
                mirrorSpan:chunk_m,mirrorGain:cloud.gain,bridge:boat.freeboard,deck:kit.towerDeck};
  const vectors={start,steps,sun,direct,skyTop,skyBase,capture};
  header=["#pragma once",'#include "flood-config.hpp"',"namespace hmh::gi::tide {"];
  constants("unsigned",size);
  constants("float",floats);
  constants("glm::vec3",vectors);
  header.push("struct Mirror { const char* node; const char* extra; float lateral, centre, elevation; };",
              "inline constexpr Mirror mirrors[]{");
  for(let i=0;i<launches;i++)
    header.push(`    {"Boat-${i}", "", ${boat.abscissa.toFixed(6)}f, bridge, ${(run.eye_height_m-look.waterLine).toFixed(6)}f + bridge},`);
  for(const {x,i} of piers)
    header.push(`    {"Rescue-${i}", "Post-${i}", ${x.toFixed(6)}f, deck, ${(run.eye_height_m-2*look.waterLine).toFixed(6)}f + deck},`);
  header.push("};","inline constexpr flood::Return paint[]{");
  for (const [key,value] of Object.entries(mean)) if(key!=="_source"){
    if(!/^[A-Za-z]+$/.test(key) || value.length!==3 || !value.every(n=>n>=0 && n<=1))
      throw Error("Invalid beach material mean");
    header.push('    {"'+key+'-colour", {'+value.map(v=>v.toFixed(7)+'f').join(', ')+'}},');
  }
  header.push("};","struct Finish { const char* name; float rough,metal; };",
              "inline constexpr Finish tiles[]{");
  for(const [key,row] of Object.entries(squares)) if(key!=="_source") {
    if(!Object.hasOwn(mean,key) || !row.slice(5).every(v=>v>=0 && v<=1)) throw Error("Beach finish");
    header.push('    {"'+key+'-arm", '+row[5].toFixed(5)+'f, '+row[6].toFixed(5)+'f},');
  }
  header.push("};","}");
  writeFileSync(out+"/tide-config.hpp",header.join("\n")+"\n");
  const {_source,...air}=look;
  const defs={...size,...floats,...vectors,...air,enter,leave,channel,reef,promenade,
              edgeSand:kit.ocean,spanHull:boat.length,beamHull:boat.beam,keel:boat.draft,hut:kit.hut,
              grain:kit.joint,kerb:kit.kerb,disc:shaftSides,
              rough:squares.Pavers[5],waterRough:squares.Ripples[5],swell:squares.Ripples[1]};
  const shader=Object.entries(defs).map(([key,value])=>{
    const type=Array.isArray(value)?"float"+value.length:key in size?"uint":"float";
    return "static const "+type+" tide_"+key+" = "+type+"("+[value].flat().join(", ")+");";
  });
  writeFileSync(out+"/tide.slang",shader.join("\n")+"\n");
}

// Two half-length strips per probe row share one station at the join.
// The last three rows stack in a single verified column beyond Sahara.
{
  const {field,join:[enter,leave],finish,mean,kit,solar,squares,cloud,look,ink,motion,palette,combustion}=read("australia");
  const {counts:[nx,ny,nz],start,steps,sun,direct,capture,bias,strips,rows,threshold,gloss}=field;
  const {across,along,from,extent,height,sub,spread}=solar;
  const side=read("gi").quay.atlasSize-2;
  const half=(nz+1)/2, pitch=nx*2, row=rows[0], stack=rows[1];
  const cut=strips.length-1-((row-stack)/pitch);
  if(!(Number.isInteger(half) && Number.isInteger(cut) && ny===4 && ny*9===strips.length &&
       row+pitch===read("sahara").relief.row0 && threshold>bias &&
       strips.every((x,i)=>Number.isInteger(x) && x%side+half<=side &&
         (i===0 || (i<=cut ? x>=strips[i-1]+half : x===strips[cut]))) &&
       start[0]===-kit.shoulder && start[0]+steps[0]*(nx-1)===kit.shoulder &&
       start[2]<=enter && start[2]+steps[2]*(nz-1)>=finish+tether.link_m &&
       bias>0 && across*extent[1]===along*extent[0] &&
       from[1]<enter && from[1]+extent[1]>finish && solar.disc%(sub*sub)===0 &&
       sun[1]>0 && Math.max(Math.abs(sun[0]),Math.abs(sun[2]))/sun[1]<cloud.radius-1))
    throw Error("Invalid Ember Creek field or sun projection");
  const [[first,ax,ay],[last,bx,by]]=gloss;
  const ints={nx,ny,nz,half,row,stack,first,ax,ay,last,bx,by,across,along,sub,samples:solar.disc,contact:solar.sky};
  const floats={bias,threshold,reach:kit.rail,left:from[0],back:from[1],height,spread,sx:extent[0],sz:extent[1]};
  const vectors={start,steps,sun,direct,capture};
  header=["#pragma once",'#include "flood-config.hpp"',"namespace hmh::gi::ember {"];
  constants("unsigned",ints);
  constants("float",floats);
  constants("glm::vec3",vectors);
  const places=strips.map((x,i)=>[x,i>=cut ? stack+(i-cut)*pitch : row]);
  header.push("struct Strip { unsigned x,y; };","inline constexpr Strip bands[]{");
  for(const [x,y] of places) header.push("    {"+x+", "+y+"},");
  header.push("};","inline constexpr flood::Return paint[]{");
  for(const [key,v] of Object.entries(mean)) if(key!=="_source") {
    if(!/^[A-Za-z]+$/.test(key) || v.length!==3 || !v.every(n=>n>=0 && n<=1))
      throw Error("Invalid bush material mean");
    header.push('    {"'+key+'-colour", {'+v.map(n=>n.toFixed(7)+'f').join(', ')+'}},');
  }
  header.push("};","struct Finish { const char* name; float rough,metal; };",
              "inline constexpr Finish tiles[]{");
  for(const [key,v] of Object.entries(squares)) if(key!=="_source") {
    if(!Object.hasOwn(mean,key) || !v.slice(5).every(n=>n>=0 && n<=1)) throw Error("Ember Creek finish");
    header.push('    {"'+key+'-arm", '+v[5].toFixed(5)+'f, '+v[6].toFixed(5)+'f},');
  }
  header.push("};","}");
  writeFileSync(out+"/ember-config.hpp",header.join("\n")+"\n");
  const {_source,...air}=look;
  const {australia:{flameSpan,bandDepth}}=read("hazards");
  const {_source:card,layers,...fire}=combustion;
  if(layers%2!==1 || layers<1 || !(motion.fireline>flameSpan) || !(motion.sparkCount>0) ||
     !(motion.plumes>=1) || !(fire.rise>0 && fire.rise<=motion.flameHeight) ||
     ![fire.curl,fire.veil,fire.nap,fire.escape,...fire.vermilion].every(x=>x>=0 && x<=1) ||
     !(fire.returnGain>=0) || motion.fronts.length!==2)
    throw Error("Invalid Ember Creek plume study");
  ints.layers=layers;
  const defs={...ints,...floats,...vectors,...air,enter,leave,depthColumn:strips[cut],gain:cloud.gain,inv:4/cloud.width,
              clear:cloud.clear,rim:cloud.rim,wet:cloud.wet,grain:kit.joint,
              drift:look.crosswind/(performance.course.takeSpeed*chunk_m*cloud.depth/2),
              horizon:view.farClip,dust:ink.sun,coal:ink.char,heart:ink.heart,span:flameSpan,
              rail:kit.rail,band:bandDepth,plume:motion.flameHeight,outer:motion.fireline,
              ...fire,hearth:palette.Wick[2],sparkStep:2*motion.fireline/motion.sparkCount,
              spacing:flameSpan/motion.plumes,layerDepth:bandDepth/layers,
              wind:look.crosswind*motion.breathe/performance.course.cadence,
              period:motion.breathe*performance.course.takeSpeed/performance.course.cadence};
  const shader=Object.entries(defs).map(([key,v])=>{
    const type=Array.isArray(v)?"float"+v.length:key in ints?"uint":"float";
    return "static const "+type+" ember_"+key+" = "+type+"("+[v].flat().join(", ")+");";
  });
  // Bake the atlas gutters into the coordinates once. Two hardware
  // bilinear taps per coefficient give full trilinear interpolation.
  for(const [id,fn] of [["col",([x])=>x+2*Math.floor(x/side)],["line",([,y])=>y]]) {
    shader.push("static const float4 ember_"+id+"[9] = {");
    for(let j=0;j<places.length;j+=ny)
      shader.push("    float4("+places.slice(j,j+ny).map(fn).join(", ")+"),");
    shader.push("};");
  }
  writeFileSync(out+"/ember.slang",shader.join("\n")+"\n");
}

{
  const {field,cloud,kit,access,reflection,pier,mean,squares,join,sections,finish,quay,
    action,strike,surge,bridge,look,facade,glints}=read("neva");
  const {counts:[nx,ny,nz],start,steps,bias,capture,sun,direct,rim,face,gloss}=field;
  const {across,along,span,from,height,disc,sky,reach,spread}=access;
  const {across:columns,rows:lines,views,base,arc,elevation,gain,range,sub}=reflection;
  const [enter,leave]=join;
  const [,stairs,landing,straight]=sections;
  const strip=rim/nz;
  if(!(nx===5 && ny===3 && Number.isInteger(strip) && strip*4>=ny*9 &&
       start[0]+steps[0]*(nx-1)===kit.road/2 && start[2]===kit.ground &&
       start[2]+(nz-1)*steps[2]>=finish+tether.link_m && sun[1]>0 &&
       from+span*along/across>=finish+tether.link_m && from===kit.ground &&
       disc%(sub*sub)===0 && columns>0 && lines*views<=along &&
       from+(views-1)*chunk_m===sections.at(-1) && cloud.width===read("australia").cloud.width))
    throw Error("Invalid Neva probe, reflection or soft light bounds");
  const ints={nx,ny,nz,strip,rim,face,gloss,across,along,disc,sky,columns,lines,views,sub};
  const floats={bias,span,from,height,spread,reach,base,arc,elevation,gain,range};
  const {_source:facadeNotes,...accents}=facade;
  const {_source:glintNotes,...shimmer}=glints;
  if(Object.values(accents).some(v=>v.length!==3 || !v.every(x=>x>0 && x<=gain)))
    throw Error("White Night accent out of reflection range");
  const vectors={start,steps,sun,direct,capture,...accents};
  header=["#pragma once",'#include "flood-config.hpp"',"namespace hmh::gi::night {"];
  constants("unsigned",ints);
  constants("float",floats);
  constants("glm::vec3",vectors);
  header.push("inline constexpr flood::Return paint[]{");
  for(const [key,v] of Object.entries(mean)) if(key!=="_source") {
    if(!/^[A-Za-z]+$/.test(key) || v.length!==3 || !v.every(n=>n>=0 && n<=1))
      throw Error("Invalid White Night return");
    header.push('    {"'+key+'-colour", {'+v.map(n=>n.toFixed(7)+'f').join(', ')+'}},');
  }
  header.push("};","struct Finish { const char* name; float rough,metal; };",
              "inline constexpr Finish tiles[]{");
  for(const [key,v] of Object.entries(squares)) if(key!=="_source") {
    if(!Object.hasOwn(mean,key) || !v.slice(5).every(n=>n>=0 && n<=1)) throw Error("Bad pier material");
    header.push('    {"'+key+'-arm", '+v[5].toFixed(5)+'f, '+v[6].toFixed(5)+'f},');
  }
  header.push("};","}");
  writeFileSync(out+"/night-config.hpp",header.join("\n")+"\n");
  const {water,bend,joint,edge,rail,landing:drop}=kit;
  const [dx,dy,dz]=strike.drift;
  const {_source,...grade}=look;
  if(Object.values(grade).flat().some(v=>!Number.isFinite(v)||v<=0)) throw Error("Invalid June grade");
  const defs={...shimmer,...grade,...ints,...floats,...vectors,enter,leave,stairs,landing,straight,
    sink:strike.submerge,step:performance.course.takeSpeed,reachSet:kit.reach,
    bridgeExtent:bridge.length,halfSpan:bridge.opening/2,pivot:bridge.base,deckWidth:bridge.width,
    skew:bridge.skew,datum:bridge.elevation,parapet:bridge.post,brace:bridge.halo,
    glass:quay.lamp-4.4*quay.globe,secondRow:quay.second[0],gapA:quay.second[5],gapB:quay.second[6],
    water,bend,joint,edge,rail,drop,chunk:chunk_m,road:kit.road,wall:pier.seaWall,
    balance:cloud.gain,inv:4/cloud.width,clear:cloud.clear,haze:cloud.rim,wet:cloud.wet,
    first:quay.first,spacing:quay.spacing,lamp:quay.lamp,globe:quay.globe,
    stop:quay.lights.at(-1),lampX:-kit.edge+pier.cap/2+4*quay.globe,
    otherX:kit.road-pier.cap-4*quay.globe,bridge:bridge.centre,
    impact:action.impact,crest:action.crest,streak:action.streak,
    impactPoint:[strike.x,water,-strike.y],rock: strike.radius,drift:[dx,dz,-dy],
    rise:surge.rise,hang:surge.hang,travel:surge.travel,heat:strike.heat,
    tail:strike.trail,collar:surge.collar,jet:surge.throw,swell:surge.spread};
  for(const [key,value] of Object.entries({...shimmer,...grade,...vectors}))
    if(defs[key]!==value) throw Error("Shadowed June parameter "+key);
  const shader=Object.entries(defs).map(([key,v])=>{
    const type=Object.hasOwn(ints,key)?"uint":Array.isArray(v)?"float3":"float";
    return "static const "+type+" wn_"+key+" = "+type+"("+[v].flat().join(", ")+");";
  });
  writeFileSync(out+"/night.slang",shader.join("\n")+"\n");
}

{
  const {field,cloud,access,reflection,mean,squares,kit,sections,arc:turn,join,finish,look,
    calve,vault,fall}=read("polar");
  const {_source:colourNotes,...colour}=look;
  const {counts:[nx,ny,nz],start,steps,bias,capture,inside,sun,direct,face}=field;
  const {across,along,span,from,height,disc,sky,reach,spread}=access;
  const {across:columns,rows:lines,base,arc,elevation,gain,range,sub,hide,show,rapid,tail}=reflection;
  const [enter,leave]=join;
  const [,entry,deep,climb,mouth,split,impact,far]=sections;
  const {begin:curve,end:tangent,degrees:bend}=turn;
  const {water,joint,edge,road,drop}=kit;
  const spacing=steps[2],recovery=chunk_m/2;
  const hidden=(hide-from)/chunk_m,emerge=hidden+1;
  const burst=emerge+(rapid-show)/chunk_m,cool=burst+(tail-rapid)/spacing;
  const views=cool+1+(far-tail)/recovery;
  if(!(nx===5 && ny===3 && nz===read("gi").quay.reflectionSize-2 && face>0 &&
       start[0]+steps[0]*(nx-1)===kit.road/2 && start[2]===from && from===kit.ground &&
       start[2]+(nz-1)*steps[2]>=far && sun[1]>0 && from+span*along/across>=far &&
       disc%(sub*sub)===0 && columns>0 && lines*views<=8192 &&
       [hidden,burst,cool,views].every(Number.isInteger) && hide>=entry && show<=mouth &&
       show>hide && rapid<split && tail>impact && tail<finish && cloud.width===read("neva").cloud.width))
    throw Error("Invalid Blue Passage lighting bounds");
  // Unwrap the vault at the same station pitch as the ground solve.
  const [ceilingStart,ceilingEnd]=vault.span;
  const lining=Math.ceil((ceilingEnd-ceilingStart)*across/span);
  if(lining<=0 || along+lining>8192 || ceilingEnd>turn.begin)
    throw Error("Blue Passage ceiling atlas must fit on a straight section");
  const ints={nx,ny,nz,face,across,along,disc,sky,columns,lines,views,sub,lining};
  const floats={bias,span,from,height,spread,reach,base,arc,elevation,gain,range,hide,show,rapid,tail,
    hidden,emerge,burst,cool,spacing,recovery,chunk:chunk_m,ceilingStart,ceilingEnd,
    barrel:vault.width,loft:vault.crown};
  const vectors={start,steps,sun,direct,capture,inside};
  header=["#pragma once",'#include "flood-config.hpp"',"namespace hmh::gi::frost {"];
  constants("unsigned",ints);
  constants("float",floats);
  constants("glm::vec3",vectors);
  header.push("inline constexpr flood::Return paint[]{");
  for(const [key,v] of Object.entries(mean)) if(key!=="_source") {
    if(!/^[A-Za-z]+$/.test(key) || v.length!==3 || !v.every(n=>n>=0 && n<=1))
      throw Error("Invalid ice return");
    header.push('    {"'+key+'-colour", {'+v.map(n=>n.toFixed(7)+'f').join(', ')+'}},');
  }
  header.push("};","struct Finish { const char* name; float rough,metal; };",
              "inline constexpr Finish tiles[]{");
  for(const [key,v] of Object.entries(squares)) if(key!=="_source") {
    if(!Object.hasOwn(mean,key) || !v.slice(5).every(n=>n>=0 && n<=1)) throw Error("Bad ice tile");
    header.push('    {"'+key+'-arm", '+v[5].toFixed(5)+'f, '+v[6].toFixed(5)+'f},');
  }
  header.push("};","}");
  writeFileSync(out+"/frost-config.hpp",header.join("\n")+"\n");
  const defs={...ints,...floats,...vectors,enter,leave,entry,deep,climb,mouth,split,impact,
    curve,tangent,bend,water,joint,edge,road,drop,wet:cloud.wet,balance:cloud.gain,inv:4/cloud.width,
    begin:vault.span[0],end:vault.span[1],depth:vault.crown,edgeX:calve.contact[0],edgeZ:calve.contact[1],
    crest:read("hazards").polar.crossings.at(-1)[1],drain:calve.drain,rise:calve.rise,
    snow:read("polar").ink.white,mint:read("polar").ink.mint,dry:squares.Firn[5],slick:squares.Glaze[5],
    speed:performance.course.takeSpeed,fan:fall.fan,hang:calve.hang,ring:calve.ring,...colour};
  const shader=Object.entries(defs).map(([key,v])=>{
    const type=Object.hasOwn(ints,key)?"uint":Array.isArray(v)?"float3":"float";
    return "static const "+type+" ice_"+key+" = "+type+"("+[v].flat().join(", ")+");";
  });
  writeFileSync(out+"/frost.slang",shader.join("\n")+"\n");
}

for(const [stage,sky] of [["miami","squall"],["australia","smoke"],["neva","pearl"],["polar","cirrus"]]) {
  const {cloud,weather}=read(stage);
  const {width,depth,levels,grain,origin,top,clear,rim,wet,anvil,foam,span,formations,lobes,...curve}=cloud;
  if (!(width%4===0 && depth%2===0 && top<levels && origin>0 && origin<top && curve.radius>=2 && origin<depth/2 && curve.wavelength>0 && curve.soft>0 && Number.isInteger(Math.log2(grain))
        && Math.abs(lobes.reduce((a,b)=>a+b,0)-1)<Number.EPSILON*lobes.length &&
        formations.every(v=>v.length===6 && v.every(Number.isInteger) && v.slice(3).every(n=>n>0))))
    throw Error("Invalid cloud profile for "+stage);
  header=["#pragma once","#include <glm/vec3.hpp>","namespace hmh::gi::"+sky+" {"];
  constants("unsigned",{width,depth,levels,grain,origin,top});
  constants("float",curve);
  constants("glm::vec3",{clear,rim,wet,anvil,foam,span});
  header.push("inline constexpr float weights[]{"+lobes.map(n=>Number(n).toFixed(6)+"f").join(",")+"};",
              "struct Mass { glm::vec3 centre,radii; };","inline constexpr Mass banks[]{");
  for(const v of formations) header.push("    {{"+v.slice(0,3)+"},{"+v.slice(3)+"}},");
  header.push("};","}");
  writeFileSync(out+"/"+sky+"-config.hpp",header.join("\n")+"\n");
  if(stage!=="miami") continue;
  writeFileSync(out+"/squall.slang",[
    "static const float squall_gain="+curve.gain+";",
    "static const float squall_drift="+weather.crosswind/(performance.course.takeSpeed*chunk_m*depth/2)+";",
    "static const float squall_inv="+4/width+";"
  ].join("\n")+"\n");
}


// The third projected shadow tile also has a constant-depth region
// wide enough for a filtered environment capture.
{
  const {field,join} = read("world");
  const {counts:[nx,ny,nz],steps,start,bias,reference,columns,gloss,side,levels,capture} = field;
  const size = {nx,ny,nz,reference,gloss,side,first:columns[0],second:columns[1],last:columns[2]};
  const inner = read("gi").quay.atlasSize-2;
  if (!(size.first===0 && reference>=nz*4 && reference<inner && size.second>=inner &&
      size.second+4*nz<=2*inner && size.last===2*inner && size.last+nz<=gloss &&
      gloss+(side-2)*levels.length<=3*inner && side-2<=nx*ny && nx*ny<=inner &&
      levels.length===4 && levels.every((v,i)=>v===i*3))) throw Error("Flood field overlaps a shadow margin");
  const vectors={start,steps,capture};
  header=["#pragma once","#include <glm/vec3.hpp>","#include <string_view>","namespace hmh::gi::flood {"];
  constants("unsigned",size);
  constants("float",{bias,dayGain:read("temple").look.dayGain});
  constants("glm::vec3",vectors);
  header.push("inline constexpr unsigned levels[]{"+levels.join(",")+"};",
    "struct Return { std::string_view name; glm::vec3 colour; };","inline constexpr Return paint[]{");
  for(const [key,value] of Object.entries(read("temple").mean)) if(key!=="_source"){
    if(!/^[A-Za-z]+$/.test(key) || value.length!==3 || !value.every(n=>n>=0 && n<=1))
      throw Error("Invalid diffuse mean");
    header.push('    {"'+key+'-colour", {'+value.map(v=>v.toFixed(7)+'f').join(', ')+'}},');
  }
  header.push("};","}");
  writeFileSync(out+"/flood-config.hpp",header.join("\n")+"\n");
  const {look,kit,mechanism,palette,garden} = read("temple");
  const bay=chunk_m/read("world").bays;
  const impact=Math.sqrt((garden.drop+kit.step)/(garden.drop-read("paris").set.water));
  const {_source:notes,...grade}=look;
  const [,tint,gain]=palette.Pilot;
  const defs={...size,...vectors,bias,enter:join[0]*chunk_m,leave:join[1]*chunk_m,
    joint:kit.joint,post:kit.pierX,lip:kit.pierX-read("gi").quay.settsWidth/2,lamp:mechanism.lamp,
    glass:mechanism.lampRadius,lampRise:mechanism.lampRise,lampTint:tint.map(c=>c*gain),
    bank:kit.canalBank,fallHeight:garden.drop,gravity:read("gait").gravity_mps2,
    bay,firstWeir:join[0]*chunk_m-chunk_m+bay/2,repeatWeir:bay*garden.banks,spout:garden.diameter/2,
    splashAt:garden.well-garden.diameter-impact*garden.lip,...grade};
  const shader=Object.entries(defs).map(([key,value])=>{
    const type=Array.isArray(value)?"float3":key in size?"uint":"float";
    return "static const "+type+" flood_"+key+" = "+type+"("+[value].flat().join(", ")+");";
  });
  writeFileSync(out+"/flood.slang",shader.join("\n")+"\n");
}



// The six strips in tile two and three short strips next to the
// quay mips leave the engine's atlas and binding layout unchanged.
{
  const {field,mean,relief}=read("sahara");
  const {counts:[nx,ny,nz],columns:[first,second],spare:[left,top],bias,
    start,steps,capture,skyTop,skyBase,dust,sun,direct}=field;
  const {row0,folds,plate,startZ,innerPitch,outerPitch,loY,hiY,origin,digits}=relief;
  const size={nx,ny,nz,first,second,left,top,row0,folds,plate,origin,digits};
  const scales={bias,startZ,innerPitch,outerPitch,loY,hiY};
  const vectors={start,steps,capture,skyTop,skyBase,dust,sun,direct};
  header=["#pragma once",'#include "flood-config.hpp"',"namespace hmh::gi::erg {"];
  constants("unsigned",size);
  constants("float",scales);
  constants("glm::vec3",vectors);
  header.push("inline constexpr flood::Return paint[]{");
  for(const [key,value] of Object.entries(mean)) if(key!=="_source"){
    if(!/^[A-Za-z]+$/.test(key) || value.length!==3 || !value.every(n=>n>=0 && n<=1))
      throw Error("Invalid diffuse mean");
    header.push('    {"'+key+'-colour", {'+value.map(v=>v.toFixed(7)+'f').join(', ')+'}},');
  }
  header.push("};","}");
  writeFileSync(out+"/erg-config.hpp",header.join("\n")+"\n");
  const {look,join:[enter,leave]}=read("sahara");
  const {kit,mechanism}=read("temple");
  const {chambers,bays}=read("world");
  const dial=chambers.at(-1)*chunk_m-chunk_m/bays/2;
  const {_source,...air}=look;
  const release=enter+(leave-enter)/4;
  const aperture=Math.atan2(kit.step*3,Math.hypot(dial-release,mechanism.gearY-field.capture[1]));
  const {crossings,wetDepth}=read("hazards").sahara;
  const places=kind=>crossings.filter(([k])=>k===kind).map(([,s])=>s);
  const squalls=places("squall"), bands=places("silt");
  if (squalls.length!==2 || bands.length!==3 || squalls[1]-squalls[0]<=air.front+kit.canalBank)
    throw Error("Check the sail and salt layouts");
  const [west,east]=read("sahara").kit.pools.map(p=>p.slice(1));
  const defs={...size,...vectors,...scales,...air,squalls,bands,wetDepth,west,east,kerb:blockout.kerb,enter,leave,dial,height:mechanism.gearY,release,aperture};
  const shader=Object.entries(defs).map(([key,value])=>{
    const type=Array.isArray(value)?"float"+value.length:key in size?"uint":"float";
    return "static const "+type+" erg_"+key+" = "+type+"("+[value].flat().join(", ")+");";
  });
  writeFileSync(out+"/erg.slang",shader.join("\n")+"\n");
}

const light = read("daylight");
header = ["#pragma once", "#include <glm/vec3.hpp>", "#include <string_view>", "namespace hmh::gi::day {"];
const { direct, diffuse, horizontal, ...angles } = light.sun;
constants("float", { ...angles, skyRange: read("paris").textures.skyRange });
constants("glm::vec3", { direct, diffuse, horizontal });
header.push("struct Paint { std::string_view name; glm::vec3 colour; };", "inline constexpr Paint mean[]{");
for (const [id, rgb] of Object.entries(light.mean)) {
  if (id === "_source") continue;
  if (!/^[A-Za-z0-9_-]+$/.test(id) || rgb.length !== 3 || !rgb.every(c => c >= 0 && c <= 1))
    throw Error("Invalid reflectance " + id);
  header.push(`    {"${id}", {${rgb.map(c => c.toFixed(6) + "f").join(", ")}}},`);
}
header.push("};", "}");
writeFileSync(`${out}/daylight.hpp`, header.join("\n") + "\n");

const field = read("gi").quay;
const [nx, ny, nz] = field.counts;
const step = chunk_m / field.divisions;
const [u0, v0] = field.coverOrigin, [du, dv] = field.coverSize;
const sizes = { nx, ny, nz, atlasSize: field.atlasSize, reflectionSize: field.reflectionSize };
const { frontage, bank, riverWidth, bridgeCentre, bridgeDeck, bargeBeam } = read("paris").set;
const metric = { stepMetres: step, settsWidth: field.settsWidth, pavementX: frontage, pavementWidth: bank - frontage,
  coefficientBias: field.coefficientBias, minimumX: field.minimumX, riverClearance: field.riverClearance,
  bank, riverWidth, waterY: set.water, crossing: bridgeCentre - bridgeDeck / 2,
  bridgeDeck, lampHeight: set.lampHeight,
  u0, v0, du, dv };
header = ["#pragma once", "#include <glm/vec3.hpp>", "namespace hmh::gi::grid {"];
constants("unsigned", sizes);
constants("float", metric);
constants("glm::vec3", { start: field.start, centre: field.centre, water: field.water });
header.push("}");
writeFileSync(`${out}/field.hpp`, header.join("\n") + "\n");
const sky = Object.entries({ ...sizes, ...metric, start: field.start, water: field.water, skyRange: read("paris").textures.skyRange,
  phase: (light.sun.meridian - light.sun.azimuth) / 360 }).map(([key, value]) => {
  const type = Array.isArray(value) ? "float3" : key in sizes ? "uint" : "float";
  return `static const ${type} field_${key} = ${type}(${[value].flat().join(", ")});`;
});
const wakeBands = Math.floor(Math.log2(bargeBeam * light.surface.rippleScale));
sky.push(`static const int wakeBands = ${wakeBands};`,
  `static const int rippleBands = ${Math.ceil(light.surface.rippleDetail)};`);
for (const [key, val] of Object.entries({ ...light.surface,
    gravity: read("gait").gravity_mps2,
    goldenAngle: Math.PI * (3 - Math.sqrt(5)) })) {
  if (key === "_source") continue;
  const values = [val].flat();
  if (!/^[A-Za-z]+$/.test(key) || !values.every(Number.isFinite)) throw Error("Invalid lighting " + key);
  const type = values.length === 1 ? "float" : "float" + values.length;
  sky.push(`static const ${type} ${key} = ${type}(${values.join(", ")});`);
}
writeFileSync(`${out}/field.slang`, sky.join("\n") + "\n");

audioSettings(writeFileSync, out);
