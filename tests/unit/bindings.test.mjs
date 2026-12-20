import assert from "node:assert/strict";
import test from "node:test";
import { readFileSync } from "node:fs";
import { Bindings, horizontal, profile } from "../../src/platform/web/bindings.mjs";

const input = JSON.parse(readFileSync("data/input.json"));
delete input.keys._source;
delete input.pad._source;
const pad = (pressed, x=0) => ({axes:[x,0],buttons:input.buttons.map((_,i)=>({pressed:pressed.includes(i)}))});

test("pressed actions fire once, including the shared start and jump button",()=>{
  const b = new Bindings(input);
  assert.deepEqual(b.poll(pad([0]),false),["start"]);
  assert.deepEqual(b.poll(pad([0]),true),[]);
  b.poll(pad([]),true);
  assert.deepEqual(b.poll(pad([0]),true),["jump"]);
  b.poll(pad([14],1),true);
  assert.equal(b.read(),-1);
  b.down("ArrowRight");
  assert.equal(b.read(),0);
  b.poll(undefined,true);
  assert.equal(b.read(),1);
  b.clear();
  assert.equal(b.read(),0);
  assert.equal(horizontal(b.zone,b.zone),0);
  assert.equal(horizontal(-1,b.zone),-1);
  assert.equal(horizontal(NaN,b.zone),0);
});

test("every action rebinds without displacing another action permanently",()=>{
  const b = new Bindings(input);
  for (const a of b.actions) {
    assert(b.change(a,0,"KeyJ"));
    assert.equal(b.down("KeyJ"),a);
    for (const i of input.buttons.keys()) {
      assert(b.change(a,"pad",i));
      assert.equal(b.pad[a],i);
      const loaded = new Bindings(input,b);
      assert.deepEqual(loaded.pad,b.pad);
      assert.deepEqual(loaded.keys,b.keys);
    }
  }
  assert(!b.change("jump",0,"<script>"));
  assert(!b.change("jump","pad",input.buttons.length));
  b.load({keys:{jump:null}});
  assert.deepEqual(b.keys,input.keys);
  assert.deepEqual(b.pad,input.pad);
});

test("personal results stay in the current channel and preserve future saves",()=>{
  const records = new Map();
  const host = {localStorage:{getItem:k=>records.get(k),setItem:(k,v)=>records.set(k,v)}};
  const local = profile("local",host);
  local.values.best = 2300;
  local.save();
  assert.equal(profile("local",host).values.best,2300);
  assert(!profile("main",host).values.best);
  records.set("holdmyhand-m1",'{"version":2}');
  profile("m1",host).save();
  assert.equal(records.get("holdmyhand-m1"),'{"version":2}');
  profile("local",{get localStorage(){throw Error("Denied");}}).save();
});
