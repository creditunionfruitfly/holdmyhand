import assert from "node:assert/strict";

export function graspData(model, grip, hold) {
  assert.equal(hold.samples.length, grip.stations, "missing grip sample");
  assert.equal(hold.digits.length, 5);
  const f = x => {
    assert(Number.isFinite(x), "non-finite finger angle");
    return Math.fround(x).toExponential(8) + "f";
  };
  const vec = values => "{" + values.map(f).join(",") + "}";
  const full = values => "{" + values.join(",") + "}";
  const names = ["hand", ...hold.digits.flatMap(n => [1,2,3].map(i => n + "_0" + i))];
  const joints = [];
  for (const name of grip.rig_order) {
    const sides = [];
    for (const side of ["r","l"]) {
      const bones = names.map(n => {
        const id = n + "_" + side;
        const [,,a,b] = model[name].find(([key]) => key === id);
        return full([JSON.stringify(id), vec(a), vec(b.map((x,j) => x - a[j]))]);
      });
      sides.push(full(bones));
    }
    joints.push(full(sides));
  }
  const width = 3 + 3 + 6 + (hold.digits.length - 1)*4;
  const params = hold.samples.map((hands, k) => {
    assert.equal(hands.length, 2);
    for (const row of hands) assert.equal(row.length, width, "incomplete grip controls");
    const distance = Math.hypot(...hands[0].slice(0,3).map((a,i) => a-hands[1][i]));
    assert.equal(Number((distance / 1000).toFixed(8)), grip.wrists_m[k], "unfitted wrists");
    return full(hands.map(row => vec(row.map((n,j) => j < 3 ? n / 1000 : n * Math.PI / 180))));
  });
  return `#pragma once
#include <glm/vec3.hpp>
namespace hmh::character::fit {
struct Joint { const char* name; glm::vec3 rest, axis; };
inline const Joint joints[2][2][${names.length}] = ${full(joints)};
inline constexpr float values[][2][${width}] = ${full(params)};
inline constexpr float width[] = ${vec(grip.wrists_m)};
inline constexpr float spread[] = ${vec(hold.abduction)};
inline constexpr float poles[] = ${vec(hold.poles)};
inline constexpr float sleeve = ${f(hold.sleeve)};
inline constexpr float gaze = ${f(hold.gaze * Math.PI / 180)};
inline constexpr float fixation = ${f(hold.fixation)};
inline constexpr float yaw[] = ${vec(hold.swing)};
inline constexpr float fraction[] = ${vec(hold.extension)};
inline constexpr float handle = ${f(hold.handle * Math.PI / 180)};
inline constexpr double axisTolerance = ${hold.axisTolerance};
inline constexpr double takeoff = ${hold.takeoff};
inline constexpr double stance = ${hold.stance};
inline constexpr double flight = ${hold.flight};
inline constexpr float pitch = ${f(hold.pitch)};
} // namespace hmh::character::fit
`;
}
