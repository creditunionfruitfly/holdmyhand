// Compile proportional ASCII coverage from the review machine's OFL font.
// Usage: node tools/engine/lettering.mjs path/to/Inter.woff2
import { chromium } from "playwright";
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";

const settings = JSON.parse(readFileSync("data/lettering.json","utf8"));
const font = readFileSync(process.argv[2]);
const digest = bytes => createHash("sha256").update(bytes).digest("hex");
assert.equal(digest(font),settings.sha256);
const browser = await chromium.launch();
try {
  const page = await browser.newPage();
  const {widths,strips} = await page.evaluate(async ({src,settings})=>{
    const {cell,em,weight,columns,first,last} = settings;
    const face = new FontFace("Paris", "url(data:font/woff2;base64,"+src+")",{weight:String(weight)});
    document.fonts.add(await face.load());
    const side = columns*cell;
    const ctx = new OffscreenCanvas(side,side).getContext("2d");
    ctx.font=weight+" "+em+"px Paris";
    ctx.fillStyle="#fff";
    ctx.textAlign="center";
    const widths = Array(columns**2).fill(0);
    const chars = Array.from({length:last-first+1},(_,i)=>String.fromCharCode(first+i)).join("");
    const bounds = ctx.measureText(chars);
    const baseline = Math.round((cell+bounds.actualBoundingBoxAscent-bounds.actualBoundingBoxDescent)/2);
    for (let i=first; i<=last; ++i) {
      const letter = String.fromCharCode(i);
      widths[i]=ctx.measureText(letter).width;
      ctx.fillText(letter,(i%columns+.5)*cell, Math.floor(i/columns)*cell+baseline);
    }
    const rgba=ctx.getImageData(0,0,side,side).data;
    const strips = [];
    for (let y=0;y<side;++y) {
      const line = new Uint8Array(side);
      for (let x=0;x<side;++x) {
        line[x]=rgba[4*(y*side+x)+3];
        if (line[x] && [x%cell,y%cell].some(edge=>!edge||edge===cell-1))
          throw Error("Insufficient border between adjacent cells");
      }
      strips.push(btoa(String.fromCharCode(...line)));
    }
    return {widths,strips};
  },{src:font.toString("base64"),settings});
  const header = Buffer.alloc(widths.length*4);
  widths.forEach((v,i)=>header.writeFloatLE(v,4*i));
  const packed = Buffer.concat([header,...strips.map(s=>Buffer.from(s,"base64"))]);
  mkdirSync("assets/ui",{recursive:true});
  writeFileSync("assets/ui/lettering.pack",packed);
  console.log(packed.length,digest(packed));
} finally {
  await browser.close();
}
