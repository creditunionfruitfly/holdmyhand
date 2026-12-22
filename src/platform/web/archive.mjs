// Desktop review and local builds read the original bytes. Pages assembly
// appends an index of decoded sizes for files that benefit from deflate.
// The distinct suffix keeps caches and static hosting content encodings
// independent of this transport.
const sizes = Object.create(null);
// Populated only in the standalone production archive.
export const edition = {};

// Safari could inflate every local pack but failed mid-stream over the itch CDN.
// Keep the network stream out of the decoder. Stage one complete pack at a time
// on this host so buffering never retains a second copy of the whole route.
function hosted() {
  return edition.channel === "itch" && /^https?:/.test(import.meta.url);
}

export async function unpack(response, path, size, advance) {
  if (!response.ok || !response.body) throw Error("Missing player asset " + path);
  if (size === undefined) return response.arrayBuffer();
  if (!Number.isSafeInteger(size) || size <= 0) throw Error("Invalid asset size " + path);
  const bytes = new Uint8Array(size);
  const reader = response.body.pipeThrough(new DecompressionStream("deflate")).getReader();
  let cursor = 0;
  for (;;) {
    const { value, done } = await reader.read();
    if (done) break;
    if (value.length > bytes.length - cursor) {
      await reader.cancel();
      throw Error("Oversized asset " + path);
    }
    bytes.set(value, cursor);
    cursor += value.length;
    advance?.(value.length);
  }
  if (cursor !== bytes.length) throw Error("Short asset " + path);
  return bytes.buffer;
}

export async function hostedPack(target, path, size, advance) {
  async function read(url, options) {
    const response = await fetch(url, options);
    if (!response.ok) throw Error("HTTP " + response.status);
    const packed = await response.arrayBuffer();
    const length = response.headers.get("Content-Length");
    if (!packed.byteLength || (length && !response.headers.has("Content-Encoding")
        && Number(length) !== packed.byteLength)) {
      throw Error("Received " + packed.byteLength + " bytes, expected " + (length || "a complete pack"));
    }
    return unpack(new Response(packed), path, size);
  }

  let bytes;
  try {
    bytes = await read(target);
  } catch {
    // A cached partial response can survive a normal reload. Use a fresh URL
    // for this file only, with no persistent cache entry for the retry.
    const retry = new URL(target);
    retry.searchParams.set("retry", "1");
    try {
      bytes = await read(retry, {cache:"no-store"});
    } catch (error) {
      throw Error("Could not load " + path + ". " + error.message, {cause:error});
    }
  }
  // Count only successful decodes, including a recovered transfer exactly once.
  advance?.(bytes.byteLength);
  return bytes;
}

export async function asset(path, advance) {
  const size = sizes[path];
  const target = new URL(path + (size === undefined ? "" : ".dfl"), import.meta.url);
  if (size !== undefined && hosted()) return hostedPack(target, path, size, advance);
  return unpack(await fetch(target), path, size, advance);
}

// Pages records the exact decoded length of deflated packs. A development
// tree can contain plain files too, in which case count completed files.
export async function stageFiles(runtime,paths,progress,serial) {
  const measured=paths.every(path=>sizes[path]);
  const total=measured ? paths.reduce((n,path)=>n+sizes[path],0) : paths.length;
  const sources=new Map();
  let done=0;
  function advance(n) { progress(done+=n,total); }
  async function stage(path) {
    const bytes=await asset(path,measured ? advance : undefined);
    runtime.FS.writeFile("/"+path,new Uint8Array(bytes),{canOwn:true});
    sources.set(path,bytes);
    if (!measured) advance(1);
  }
  progress(0,total);
  // Bound temporary response buffers on touch devices. The permanent
  // asset files are immutable. Only the in-memory browser copy is removed.
  if (serial || hosted()) { for(const path of paths) await stage(path); }
  else await Promise.all(paths.map(stage));
  runtime.consumePack=path=>{
    const bytes=sources.get(path);
    if (!bytes) throw Error("Unstaged file "+path);
    runtime.FS.unlink("/"+path);
    sources.delete(path);
    bytes.transfer?.(0);
  };
  runtime.releasePacks=()=>{
    for (const path of sources.keys())
      if (path!=="assets/character/her.hair.bin") runtime.consumePack(path);
  };
}
