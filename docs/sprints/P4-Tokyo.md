# P4 · Electric Rain

[Tokyo dossier](../references/tokyo.md) · [Mac timings](../perf/2026-12-20-electric-rain.md) · [Salt Road](P4-Sahara.md) · [Review commands](../../README.md#getting-started)

The local four-stage ticket carries the same run from Paris to the last crossing at 410 m. The public flags stay off. No stage change may reset the grip, input, clock, score or sound. Keep a shortcut to each shorter run and a separate Practice score for each late start.

1. **Master** keeps route flags, stage dimensions, obstacle windows and the four tickets in data. Record payload and hardware measurements separately from the public baseline.
2. **Gameplay** checks ten new actions and the two endings, including each individual miss, failure, pause, restart and the late start at the canyon.
3. **Environment** builds an original shopping street, an elevated express, two groups of pedestrians, a signed intersection and the Rain Bell with its tessellated spine, fins, pendants, whiskers and wake.
4. **Rendering** carries the desert light through the same moving shot. Check the traced field, the reflected signs, the coloured return on both leads and the lights that move across the wet street.
5. **Character** reviews the grip during the awning slide, both look-backs and the last jump with each hand. Check hair and face against the bright signs and the dark street.
6. **Audio** changes from La piste du sel to Pluie de néon on a downbeat. Match the train and bell sounds to their movement, then switch both sets of shoes from sand to water.
7. **Engine** prepares the complete playback set before the start. Check late entry, native HUD, nested web paths and the return to Paris if a required asset is missing.
8. **Master** checks the packaged Mac player, web timings, CI and the Windows GPU tasks that remain open.

## Exit check

Clear all 40 crossings with both grips, then clear ten from the last canyon. Compare [full](../../tests/sim/tokyo.hash) and [Practice](../../tests/sim/canyon.hash) replays across the three presets. Require uninterrupted input from 295 through 315 m and no fetches while running. Inspect the timing record for every transition. Run the Direct3D 12 player on a physical GPU before any Windows sign-off.
