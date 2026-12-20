import {test} from "node:test";
import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {inventory} from "../../tools/assets.mjs";

test("native HUD letters fit their cells with a clear bilinear border",()=>{
  const {columns,cell,first,last} = JSON.parse(readFileSync("data/lettering.json"));
  const name = "ui/lettering.pack";
  const bytes = readFileSync("assets/"+name);
  assert.equal(createHash("sha256").update(bytes).digest("hex"), inventory().get(name));
  const header = columns**2*4;
  assert.equal(bytes.length,header+(cell*columns)**2);
  for(let i=0; i<columns**2; ++i) {
    const advance=bytes.readFloatLE(i*4);
    const included=i>=first && i<=last;
    assert(included ? advance>0 && advance<cell : advance===0);
    let filled=false;
    for(let y=0; y<cell; ++y) {
      const line=header+((Math.floor(i/columns)*cell+y)*columns+i%columns)*cell;
      for(let x=0;x<cell;++x) {
        if(!bytes[line+x]) continue;
        assert(x && y && x<cell-1 && y<cell-1);
        filled=true;
      }
    }
    assert.equal(filled,included && i!==first);
  }
});
