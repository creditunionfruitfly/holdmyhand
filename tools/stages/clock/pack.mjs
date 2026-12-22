import assert from "node:assert/strict";
import {execFileSync} from "node:child_process";
import {createHash} from "node:crypto";
import {existsSync,readFileSync,mkdirSync} from "node:fs";
import {join,resolve} from "node:path";
import {NodeIO} from "@gltf-transform/core";
import {ALL_EXTENSIONS} from "@gltf-transform/extensions";
import {compileScene} from "../../../extern/raysynapse/engine/assets/gltf.mjs";
import {transcoder,texture} from "../../../extern/raysynapse/engine/assets/textures.mjs";

const stage = process.argv.includes("--flight") ? "flight" :
  process.argv.includes("--polar") ? "polar" :
  process.argv.includes("--neva") ? "neva" :
  process.argv.includes("--australia") ? "australia" :
  process.argv.includes("--miami") ? "miami" :
  process.argv.includes("--tokyo") ? "tokyo" : process.argv.includes("--sahara") ? "sahara" : "temple";
const {squares,mean} = JSON.parse(readFileSync("data/"+stage+".json"));
const work = resolve("out/stages", stage==="temple" ? "clock" : stage);
const cache = join(work,"cache");
const means = JSON.parse(readFileSync(join(work,"means.json")));
const {_source,...expected} = mean;
assert.deepEqual(means,expected,"Recheck diffuse returns after editing the tiles");
assert(process.env.BASIS_UNIVERSAL,"Set BASIS_UNIVERSAL as for Paris");
const basis = resolve(process.env.BASIS_UNIVERSAL);
const tool = join(basis,"bin",process.platform==="win32"?"basisu.exe":"basisu");
const basisDirectory = join(basis,"webgl/transcoder/build");
const layers = ["colour","normal","arm"];
mkdirSync(cache,{recursive:true});

function encode(name) {
  const [key,kind] = name.split("-");
  assert(Object.hasOwn(expected,key) && layers.includes(kind));
  const source = join(work,name+".png");
  const pixels = readFileSync(source);
  const side = squares[key][0];
  assert.deepEqual([pixels.readUInt32BE(16),pixels.readUInt32BE(20)],[side,side]);
  const filter = kind==="normal" ? ["-normal_map","-mip_renorm"] :
    kind==="colour" ? ["-mip_srgb"] : ["-linear"];
  const args = ["-ktx2","-uastc","-mipmap","-no_alpha","-max_threads","1",...filter];
  const id = createHash("sha256").update(pixels).update(JSON.stringify(args)).digest("hex");
  const path = join(cache,id+".ktx2");
  if (!existsSync(path)) execFileSync(tool,[...args,"-file",source,"-output_file",path]);
  return new Uint8Array(readFileSync(path));
}

if (process.argv.includes("--cache")) {
  const codec = await transcoder(basisDirectory);
  for (const key of Object.keys(expected)) {
    const side = squares[key][0];
    for (const kind of layers) {
      const image = texture(codec,{getImage:()=>encode(key+"-"+kind),
        getMimeType:()=>"image/ktx2"},kind==="colour");
      assert.equal(image.mips.length,Math.log2(side)+1);
      assert.equal(image.width,side);
      assert.equal(image.height,side);
    }
    console.log(key,side,"px",layers.join(" / "));
  }
  process.exit(0);
}

const io = new NodeIO().registerExtensions(ALL_EXTENSIONS);
const doc = await io.read(join(work,stage+".glb"));
const cacheByName = new Map();
for (const mat of doc.getRoot().listMaterials()) {
  const {square} = mat.getExtras();
  if (!square) continue;
  assert(Object.hasOwn(expected,square),"Unknown finish on "+mat.getName());
  const [colour,normal,arm] = layers.map(kind=>{
    const name = square+"-"+kind;
    if (!cacheByName.has(name)) cacheByName.set(name,doc.createTexture(name)
      .setImage(readFileSync(join(work,name+".png"))).setMimeType("image/png"));
    return cacheByName.get(name);
  });
  mat.setBaseColorTexture(colour).setNormalTexture(normal)
    .setMetallicRoughnessTexture(arm).setOcclusionTexture(arm)
    .setMetallicFactor(1).setRoughnessFactor(1);
}
assert.equal(cacheByName.size,Object.keys(expected).length*layers.length);
const source = join(work,"finished.glb");
await io.write(source,doc);
const dest = join(work,stage+".pack");
const stats = await compileScene(source,dest,{
  basisDirectory,
  prepareTextures(images) {
    for (const image of images) image.setImage(encode(image.getName())).setMimeType("image/ktx2");
  }
});
console.log(dest,stats);
