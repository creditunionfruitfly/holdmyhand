import create from "./groom.mjs";

// Install the listener before awaiting compilation. A cold start can
// deliver the asset while the worker is still fetching WebAssembly.
const started = create();
const parts = [];
function send(child, data, buffers) {
  return new Promise((resolve,reject)=>{
    child.onmessage = ({data}) => data.error ? reject(Error(data.error)) : resolve(data);
    child.onerror = e => { e.preventDefault(); reject(Error(e.message)); };
    child.onmessageerror = () => reject(Error("Invalid solver response"));
    child.postMessage(data,buffers);
  });
}
async function setup(m, data) {
  // Leave a core for the game and one for the browser. Bound both the
  // memory footprint and the smallest range by the exported guide stride.
  let count = m._maxParts();
  while (count && count > data.cores - 2) count >>= 1;
  if (count < 2) return;
  await Promise.all(Array.from({length:count},async (_,index)=>{
    const child = new Worker(import.meta.url,{type:"module"});
    const entry = parts[index] = {child};
    const file = data.file.slice();
    const {length} = await send(child,{file,count,index,stride:data.stride},[file.buffer]);
    entry.points = new Uint8Array(length);
  }));
}
async function solve(m,motion,pose) {
  if (!motion || motion.length !== m._motionBytes()) throw Error("Invalid motion buffer");
  const offset = m._packetPoints() - m._packet();
  if (offset + parts.length * parts[0].points.length !== pose.length)
    throw Error("Invalid guide partition");
  await Promise.all(parts.map(async (entry,index)=>{
    const {child,points} = entry;
    const block = await send(child,{motion,points},[points.buffer]);
    entry.points = block.points;
    pose.set(block.points,offset + index*block.points.length);
  }));
}
self.onmessage = async ({ data }) => {
  try {
    const m = await started;
    if (data.file) {
      if (data.cores) await setup(m,data);
      m.FS.writeFile("her.hair.bin", data.file, { canOwn:true });
      if (data.count) m._startSolver(data.index,data.count,data.stride);
      else m._startGroom(data.stride);
      m.FS.unlink("her.hair.bin");
      self.postMessage({ ready:true, parts:parts.length, length:m._pointBytes() });
      return;
    }
    if (data.points) {
      const {motion,points} = data;
      if (points.length !== m._pointBytes() || motion.length !== m._motionBytes())
        throw Error("Invalid solver input");
      m.HEAPU8.set(motion,m._motionPlan());
      const out = m._runPlan();
      points.set(m.HEAPU8.subarray(out,out+points.length));
      self.postMessage({points},[points.buffer]);
      return;
    }
    const { pose, vertices, bounds, shadow, timing, motion } = data;
    if (pose.length !== m._packetBytes() || vertices.length !== m._vertexBytes() ||
        bounds.length !== m._boxBytes()) throw Error("Unexpected groom geometry");
    const start = timing && performance.now();
    if (parts.length) await solve(m,motion,pose);
    m.HEAPU8.set(pose, m._packet());
    const first = m._build();
    const ms = timing ? performance.now() - start : 0;
    if (shadow.length !== m._gridBytes()) throw Error("Unexpected shadow size");
    const copy = (to, at) => to.set(m.HEAPU8.subarray(at, at + to.length));
    copy(vertices, first);
    copy(bounds, m._limits());
    copy(shadow, m._grid());
    const transfer = [pose.buffer, vertices.buffer, bounds.buffer, shadow.buffer];
    if (motion) transfer.push(motion.buffer);
    self.postMessage({ pose, vertices, bounds, shadow, ms, motion },transfer);
  } catch (error) {
    self.postMessage({ error:String(error) });
  }
};
