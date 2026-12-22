import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import assert from "node:assert/strict";

// Extend or crop the sides around the optical centre. Never stretch a portrait.
export function project([x, y], [w, h], aspect, mirrored = false) {
  const offset = (x - w / 2) / (h * aspect);
  return [0.5 + (mirrored ? -offset : offset), y / h];
}

if (import.meta.main) {
  const { framing } = JSON.parse(readFileSync("data/character.json", "utf8"));
  const image = readFileSync(process.argv[2] ?? "out/smoke/main-finish.png");
  assert.equal(image.toString("ascii", 1, 4), "PNG", "Pass a PNG from the player");
  mkdirSync("out/review", { recursive: true });
  const html = `<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Hold My Hand · Framing review</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#f8f7f1;color:#172e38;font:16px/1.45 system-ui}
main{margin:auto;max-width:1210px;padding:clamp(18px,4vw,56px)}
small{letter-spacing:.18em;text-transform:uppercase;color:#91512a;font-weight:700}
h1{font-size:clamp(2rem,5vw,3.4rem);line-height:1;letter-spacing:-.045em;margin:.38em 0}
nav,footer,aside{display:flex;align-items:center;flex-wrap:wrap;gap:.7rem;margin:18px 0}
button,.upload{border-radius:6px;border:0;background:#dee6e5;font:600 14px system-ui;padding:10px 14px;cursor:pointer;color:inherit}
button[aria-pressed=true]{background:#173546;color:white}label{cursor:pointer}a{color:#006953}
figure{margin:0;position:relative;border-radius:10px;overflow:hidden;background:#192e39;cursor:crosshair}
img{width:100%;display:block}svg{position:absolute;inset:0;width:100%;height:100%;pointer-events:none}
@media(max-width:550px){circle{r:5px}circle[stroke-width="6"]{stroke-width:3}circle[stroke-width="3"]{stroke-width:1.8}}
aside{gap:1rem;font-weight:600}output{font:500 14px ui-monospace,monospace}
footer{justify-content:space-between;border-top:1px solid #bacacb;padding-top:14px}
.upload{position:relative}.upload input{position:absolute;inset:0;opacity:0;width:100%;cursor:pointer}
.upload:focus-within{outline:2px solid #185bc3}
</style><main>
<small>Hold My Hand · Camera study</small>
<h1>Follow the hands</h1>
<p>Choose a composition. The gold ring marks the observed grip and the white ring marks the crown.
Click the clasp to mark it in teal and measure its offset from the reference.</p>
<nav aria-label="Composition"><label><input type="checkbox" id="mirror"> Mirror reference</label></nav>
<figure><img id="capture" alt="Player capture for grip and headroom review" src="data:image/png;base64,${image.toString("base64")}">
<svg aria-hidden="true"></svg></figure>
<aside><output id="grip"></output><output id="crown"></output><output id="delta" aria-live="polite"></output></aside>
<footer><a id="credit" target="_blank" rel="noreferrer"></a><label class="upload">Open player capture<input type="file" accept="image/png,image/jpeg"></label></footer>
<p>Coordinates start at the top left. Positive offsets point right and down. The guide preserves the photo’s height and centres it horizontally.
Treat the markers as observations. Set reach from the two rigs. Files stay local.</p>
</main><script>
const frames = ${JSON.stringify(framing).replaceAll("<", "\\u003c")};
const project = ${project.toString()};
const $ = s => document.querySelector(s);
const img = $("#capture"), svg = $("svg"), mirror = $("#mirror");
let current = frames[0], measured;
function draw() {
  const w = img.clientWidth, h = img.clientHeight;
  if (!w || !h) return;
  const point = key => project(current[key], current.size_px, w / h, mirror.checked);
  const grip = point("grip_px"), crown = point("crown_px");
  const xy = ([u,v]) => [u * w, v * h];
  const pct = n => (100 * n).toFixed(1) + "%";
  const pair = p => p.map(pct).join(" / ");
  const mark = (p, color) => {
    const [x,y] = xy(p);
    return '<circle cx="'+x+'" cy="'+y+'" r="10" fill="none" stroke="#112939" stroke-width="6"/>' +
           '<circle cx="'+x+'" cy="'+y+'" r="10" fill="none" stroke="'+color+'" stroke-width="3"/>';
  };
  svg.innerHTML = mark(crown,"white") + mark(grip,"#ffbf37") + (measured ? mark(measured,"#51ffd8") : "");
  $("#grip").textContent = "Grip " + pair(grip);
  $("#crown").textContent = "Crown " + pair(crown);
  $("#delta").textContent = measured ? "Capture " + pair(measured) + " · Offset (px) " +
    measured.map((n,i) => Math.round((n - grip[i]) * [img.naturalWidth,img.naturalHeight][i])).join(" / ") : "";
  $("#credit").textContent = "Photo by " + current._source.split(",")[0] + " ↗";
  $("#credit").href = current._source.split(" ").at(-1);
  for (const b of document.querySelectorAll("nav button")) b.setAttribute("aria-pressed",b.textContent === current.name);
}
for (const frame of frames) {
  const button = document.createElement("button");
  button.textContent = frame.name;
  button.onclick = () => { current = frame; draw(); };
  $("nav").insertBefore(button,$("nav label"));
}
img.onclick = e => { measured = [e.offsetX / img.clientWidth, e.offsetY / img.clientHeight]; draw(); };
$("input[type=file]").onchange = e => {
  const file = e.target.files[0];
  if (file) { measured = undefined; img.src = URL.createObjectURL(file); }
};
img.onload = () => { if (img.src.startsWith("blob:")) URL.revokeObjectURL(img.src); draw(); };
mirror.onchange = draw;
new ResizeObserver(draw).observe(img);
draw();
</script></html>`;
  writeFileSync("out/review/framing.html", html);
  console.log("Open out/review/framing.html for the local review.");
}
