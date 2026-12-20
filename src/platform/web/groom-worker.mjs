import create from "./groom.mjs";

// Install the listener before awaiting compilation. A cold start can
// deliver the asset while the worker is still fetching WebAssembly.
const started = create();
self.onmessage = async ({ data }) => {
  try {
    const m = await started;
    if (data.file) {
      m.FS.writeFile("her.hair.bin", data.file, { canOwn:true });
      m._startGroom();
      m.FS.unlink("her.hair.bin");
      self.postMessage({ ready:true });
      return;
    }
    const { pose, vertices, bounds, shadow, timing } = data;
    if (pose.length !== m._packetBytes() || vertices.length !== m._vertexBytes() ||
        bounds.length !== m._boxBytes()) throw Error("Unexpected groom geometry");
    const start = timing && performance.now();
    m.HEAPU8.set(pose, m._packet());
    const first = m._build();
    const ms = timing ? performance.now() - start : 0;
    if (shadow.length !== m._gridBytes()) throw Error("Unexpected shadow size");
    const copy = (to, at) => to.set(m.HEAPU8.subarray(at, at + to.length));
    copy(vertices, first);
    copy(bounds, m._limits());
    copy(shadow, m._grid());
    self.postMessage({ pose, vertices, bounds, shadow, ms },
      [pose.buffer, vertices.buffer, bounds.buffer, shadow.buffer]);
  } catch (error) {
    self.postMessage({ error:String(error) });
  }
};
