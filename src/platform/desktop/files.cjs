// Only literal files from the verified player inventory are reachable.
const scheme = "holdmyhand";
const home = scheme + "://player/index.html";
function resource(url,files) {
  const parsed = new URL(url);
  if(parsed.protocol!==scheme+":" || parsed.host!=="player" ||
     parsed.username || parsed.password || parsed.port) return;
  const name=parsed.pathname.slice(1);
  if(files.has(name)) return name;
}
module.exports={scheme,home,resource};
