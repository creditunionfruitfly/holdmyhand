import assert from "node:assert/strict";
import { spawnSync } from "node:child_process";
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { join, resolve } from "node:path";
import { setTimeout as delay } from "node:timers/promises";
import { parseArgs } from "node:util";
import { chromium } from "playwright";
import { PNG } from "pngjs";
import { serve } from "../../tools/serve.mjs";

const { values } = parseArgs({ options: { live: { type: "boolean" }, build: { type: "string", default: "web" },
  stage: { type: "string" }, scene: { type: "string", default: "run" } } });
const courses = ["play", "journey", "sahara", "tokyo", "miami", "australia", "neva", "polar"];
const course = courses.indexOf(values.scene);
const play = course >= 0;
assert(["run", "lookdev"].includes(values.scene) || play, "unknown scene");
assert(course <= 0 || values.build === "windows", "Use pnpm smoke:" + values.scene + " on WebGPU");
assert(!play || !values.live, "The live site must first enable Paris.");
const review = values.scene === "lookdev";
const paris = values.stage === "paris";
assert(values.stage === undefined || (review && paris), "Use --stage paris with --scene lookdev");
const data = name => JSON.parse(readFileSync(`data/${name}.json`, "utf8"));
const run = data("run"), { view, palette } = data("stages");
const ticks = run.autoplay_seconds * run.hz;
const timeout = run.autoplay_seconds * 10_000; // Allow ten run lengths for software rendering.
const dir = resolve("out/smoke");
mkdirSync(dir, { recursive: true });
const save = (name, record) => writeFileSync(join(dir, name + ".json"), JSON.stringify(record, null, 2) + "\n");

function windows(hand) {
  assert.equal(process.platform, "win32", "Windows smoke requires a Windows machine with a Direct3D 12 GPU.");
  const options = hand ? ["--scene", values.scene, "--hand", hand] : [];
  if (paris) options.push("--stage", "paris");
  const result = spawnSync(resolve("out/windows/holdmyhand.exe"), ["--smoke", "--seed", String(run.seed), ...options],
    { encoding: "utf8", timeout });
  if (result.error) throw result.error;
  console.log(result.stdout);
  save(hand ? "windows-" + (play ? values.scene + "-" : paris ? "paris-" : "") + hand : "windows", { seed: run.seed, status: result.status, log: result.stdout, errors: result.stderr });
  assert.equal(result.status, 0, result.stderr || "Windows autoplay stopped early");
  assert.equal(result.stderr, "");
  assert.match(result.stdout, /D3D12 adapter=.+ tracing=false/);
  if (play) {
    const {ticks,score}=course === 0 ? run.paris.smoke : data(course === 1 ? "world" : values.scene).smoke;
    const {placements,temple,sahara,tokyo,miami,australia,neva,polar}=data("hazards");
    const n=[temple,sahara,tokyo,miami,australia,neva,polar].slice(0,course).reduce((sum,stage)=>sum+stage.crossings.length,placements.length);
    const name=["Paris","Journey","Sahara","Tokyo","Miami Beach","Australia","St. Petersburg"][course];
    assert(result.stdout.includes(`${name} complete ticks=${ticks} passed=${n} hearts=${run.paris.hearts} score=${score} hand=${hand}`));
  } else if (hand) assert(result.stdout.includes(`Performance complete hand=${hand} frames=${data("performance").frames}`));
  else assert(result.stdout.includes(`Autoplay complete ticks=${ticks} metres=${run.speed_mps * run.autoplay_seconds}`));
}

const liveURL = "https://creditunionfruitfly.github.io/holdmyhand/";
async function deployedBuild(request) {
  const expected = process.env.EXPECT_COMMIT;
  const deadline = Date.now() + timeout;
  do {
    const response = await request.get(liveURL + "version.json", { params: { check: Date.now() } });
    if (response.ok()) {
      const version = await response.json();
      if (!expected || version.commit === expected) {
        assert.match(version.commit, /^[a-f0-9]{40}$/);
        const index = await (await request.get(liveURL + "builds.json", { params: { check: Date.now() } })).json();
        assert(index.some(build => build.channel === "main" && build.commit === version.commit));
        for (const build of index.filter(build => build.channel !== "main")) {
          assert.match(build.path, /^\.\/m\d+\/$/);
          const base = new URL(build.path, liveURL);
          const frozen = await (await request.get(new URL("version.json", base).href)).json();
          assert.equal(build.commit, frozen.commit);
          assert.equal(build.ref, frozen.ref);
        }
        return version.commit;
      }
    }
    await delay(5000);
  } while (Date.now() < deadline);
  throw new Error(`Live version did not converge to ${expected ?? "a published build"}`);
}

// Ignore the HUD. Both frames must contain shaded geometry, and the road must move.
function pixels(bytes) {
  const { width, height, data } = PNG.sync.read(bytes);
  const body = data.subarray(Math.floor(height / 2) * width * 4);
  const colors = new Set();
  for (let i = 0; i < body.length; i += 4) {
    colors.add(body.readUInt32BE(i));
    if (colors.size > Object.keys(palette).length) return body;
  }
}

async function verifyUnsupported(page, url) {
  await page.addInitScript(() => {
    const code = new URLSearchParams(location.search).get("missing");
    if (!code) return;
    const value = code === "webgpu" ? undefined : {
      requestAdapter: async () => ({ info: {}, features: new Set() })
    };
    Object.defineProperty(navigator, "gpu", { value });
  });
  for (const reason of ["software", "bc", "webgpu"]) {
    await page.goto(reason === "software" ? url : url + "?missing=" + reason);
    await page.waitForFunction(() => window.holdMyHand?.state === "unsupported");
    assert.equal(await page.locator("main p").textContent(), data("strings")[reason]);
    assert.equal(await page.evaluate(() => Boolean(window.Module)), false);
  }
}

async function autoplay(browser, name, prefix, commit) {
  const local = commit ? null : await serve({ prefix });
  const url = local?.url ?? liveURL;
  const scale = process.platform === "linux" || review ? data("presets").linux_smoke_scale : 1;
  const viewport = { width: Math.round(view.width * scale), height: Math.round(view.height * scale) };
  const context = await browser.newContext({ viewport });
  const errors = [];
  const testPage = async () => {
    const page = await context.newPage();
    page.on("console", message => { if (message.type() === "error") errors.push(message.text()); });
    page.on("pageerror", error => errors.push(error.message));
    page.on("response", response => { if (response.status() >= 400) errors.push(response.url()); });
    page.on("requestfailed", request => errors.push(`${request.url()} ${request.failure()?.errorText}`));
    page.on("request", request => {
      if (!paris && request.url().includes("/assets/stages/")) errors.push("Unexpected stage download");
      if (!review && request.url().includes("/assets/character/")) errors.push("Unexpected character download");
      if (/^https?:/.test(request.url()) && !request.url().startsWith(url)) errors.push("Escaped base: " + request.url());
    });
    return page;
  };
  const page = await testPage();
  const shot = phase => page.screenshot({ path: join(dir, `${name}-${phase}.png`) });
  // A simulation tick can reach the HUD before SwiftShader presents the canvas.
  // Require actual geometry in the compositor, including on a cold pipeline.
  async function rendered(phase) {
    const deadline = Date.now() + run.autoplay_seconds * 1000;
    do {
      const body = pixels(await shot(phase));
      assert.deepEqual(errors, []);
      if (body) return body;
      await delay(run.max_frame_seconds * 1000);
    } while (Date.now() < deadline);
    throw new Error(`Missing or flat render below the HUD at ${phase}`);
  }
  try {
    if (review) {
      const hand = name === "base-check" ? "right" : "left";
      const take = data("performance");
      name += paris ? "-paris" : "-lookdev";
      await page.goto(url + `?scene=lookdev&smoke=1&clean=1&hand=${hand}&frame=0${paris ? "&stage=paris" : ""}`);
      const wait = async (view, tick) => {
        await page.waitForFunction(([view, tick]) => {
          const s = window.holdMyHand;
          return s && (["unsupported", "failed"].includes(s.state) ||
            (s.view === view && s.tick === tick && s.settled));
        }, [view, tick], { timeout });
        const result = await page.evaluate(() => window.holdMyHand);
        assert.equal(result.capabilities?.isFallbackAdapter, true, result.message);
        assert.match(result.capabilities.adapter, /swiftshader/i);
        assert.equal(result.scene, "lookdev", result.message);
        assert.equal(result.hand, hand);
        assert.equal(result.stage, paris ? "paris" : "studio");
        assert.equal(result.frames, take.frames);
        assert(result.capabilities.features.includes("texture-compression-bc"));
        assert.equal(result.capabilities.tracing, false);
        assert(result.grip.every(x => x > 0 && x < 1));
        return result;
      };
      const start = await wait("eyes", 0);
      const before = await rendered("start");
      await page.keyboard.press("6");
      await wait("grip", 0);
      assert(!before.equals(await rendered("grip")), "close-up did not change the view");
      await page.keyboard.press("1");
      await page.keyboard.press("F3");
      const turn = await wait("eyes", take.markers.shock);
      assert(!before.equals(await rendered("turn")), "look-back did not move");
      assert.deepEqual(errors, []);
      save(name, { url, seed: run.seed, viewport, start, turn, errors });
      console.log(name, hand, turn.capabilities.adapter, "passed, no console errors.");
      return;
    }
    if (name === "main") {
      const unsupported = await testPage();
      await verifyUnsupported(unsupported, url);
      await unsupported.close();
    }
    await page.goto(`${url}?smoke=1&seed=${run.seed}`);
    await page.waitForFunction(() => window.holdMyHand?.tick > 0 ||
      ["failed", "unsupported"].includes(window.holdMyHand?.state), undefined, { timeout });
    const start = await page.evaluate(() => window.holdMyHand);
    console.log(name, JSON.stringify(start.capabilities));
    assert.equal(start.state, "running", start.message);
    assert.equal(start.capabilities.isFallbackAdapter, true);
    assert.match(start.capabilities.adapter, /swiftshader/i);
    assert.equal(start.capabilities.tracing, false);
    assert(start.capabilities.features.includes("texture-compression-bc"));
    if (commit) assert.equal(start.commit, commit);
    const first = await rendered("start");
    if (name === "main") {
      await page.getByRole("button", { name: "Pause" }).click();
      const paused = await page.evaluate(() => window.holdMyHand.tick);
      await page.evaluate(() => new Promise(done => requestAnimationFrame(() => requestAnimationFrame(done))));
      assert.equal(await page.evaluate(() => window.holdMyHand.tick), paused);
      await page.getByRole("button", { name: "Resume run" }).click();
    }
    await page.waitForFunction(() => ["failed", "complete"].includes(window.holdMyHand.state),
      undefined, { timeout, polling: run.max_frame_seconds * 1000 });
    const finish = await page.evaluate(() => window.holdMyHand);
    assert.equal(finish.state, "complete", finish.message);
    assert.equal(finish.tick, ticks);
    assert.equal(finish.metres, run.speed_mps * run.autoplay_seconds);
    assert(!first.equals(await rendered("finish")), "Rendered frame never changed");
    assert.deepEqual(errors, []);
    save(name, { url, viewport, seed: run.seed, ...finish, errors });
    console.log(`${name} passed ${finish.tick} ticks, ${finish.metres} m, no console errors.`);
  } catch (error) {
    await shot("failed").catch(() => {});
    const status = await page.evaluate(() => window.holdMyHand).catch(() => null);
    save(name + "-failed", { url, viewport, status, errors, error: error.message });
    console.error({ viewport, status, errors });
    throw error;
  } finally {
    await context.close();
    local?.server.close();
  }
}

async function web() {
  // Headless Linux needs an X display to share a WebGPU surface with Chromium's
  // compositor. Without one, the HUD advances but the device drops on present.
  // https://issues.chromium.org/issues/575926500
  const linux = process.platform === "linux";
  if (linux && !process.env.DISPLAY) {
    const result = spawnSync("xvfb-run", ["-a", process.execPath, ...process.argv.slice(1)], { stdio: "inherit" });
    if (result.error) throw new Error("Install xvfb and xauth for headless Linux smoke tests", { cause: result.error });
    process.exitCode = result.status ?? 1;
    return;
  }
  const launch = () => chromium.launch({ headless: true, args: [
    "--enable-unsafe-webgpu", "--use-webgpu-adapter=swiftshader", "--enable-features=Vulkan",
    "--use-angle=swiftshader",
    ...(linux ? ["--enable-gpu", "--enable-unsafe-swiftshader", "--use-vulkan=swiftshader"] : [])
  ] });
  const browser = await launch().catch(async error => {
    if (!error.message.includes("Executable doesn't exist")) throw error;
    const install = spawnSync(process.execPath, ["node_modules/playwright/cli.js", "install", "--only-shell", "chromium"],
      { stdio: "inherit" });
    if (install.status !== 0) throw error;
    return launch();
  });
  try {
    if (values.live) {
      const context = await browser.newContext();
      const commit = await deployedBuild(context.request);
      await context.close();
      await autoplay(browser, "live", null, commit);
    } else {
      await autoplay(browser, "main", "/holdmyhand/");
      await autoplay(browser, "base-check", "/holdmyhand/base-check/");
    }
  } finally { await browser.close(); }
}
if (values.build === "windows" && !values.live) {
  if (review || play) for (const hand of ["left", "right"]) windows(hand);
  else windows();
}
else if (values.build === "web" && play) await import("./response.mjs");
else if (values.build === "web") await web();
else throw new Error("Expected --build web, --build windows, or --live");
