import {readFileSync} from "node:fs";
import test from "node:test";
import assert from "node:assert/strict";
import {inspect,path,streams} from "../../tools/stages/tokyo/actors.mjs";

const {motion,commuters}=JSON.parse(readFileSync("data/tokyo.json"));
for(const [line,name] of streams.entries()) {
  test(name+" cast remains weighted, walks toward the camera lane and holds",()=>{
    const source=readFileSync(path(name));
    const stats=inspect(source,line);
    assert.equal(stats.walkers,motion.walkers);
    assert.throws(()=>inspect(source,1-line),/misdirected/);
    assert.throws(()=>inspect(source.subarray(0,-1),line),/truncated/);
    const joint=source.indexOf(commuters.cast[line][0][0]+".ShinL");
    assert(joint>0);
    source[joint]^=1;
    assert.throws(()=>inspect(source,line),/missing bend/);
  });
}
