import {test} from "node:test";
import assert from "node:assert/strict";
import files from "../../src/platform/desktop/files.cjs";
test("the desktop origin reads only packaged files even with game parameters",()=>{
  const paths=new Set(["index.html","assets/audio/berth.mp3"]);
  assert.equal(files.resource(files.home+"?start=paris",paths),"index.html");
  const url=name=>"holdmyhand://player/"+name;
  assert.equal(files.resource(url("assets/audio/berth.mp3"),paths),"assets/audio/berth.mp3");
  for(const input of ["file:///index.html","https://player/index.html","holdmyhand://user@player/index.html",
    "holdmyhand://player:81/index.html","holdmyhand://other/index.html",
    url("private/index.html"),url("..%2Findex.html"),url("../.env"),url("assets%5caudio/berth.mp3"),
    url("index.html%00"),url("INDEX.HTML"),url("package.json"),url("main.cjs")])
    assert.equal(files.resource(input,paths),undefined,input);
});
