# Stage dossier · Tokyo

## Electric Rain

Run out of the canyon into a fictional Tokyo neighbourhood at blue hour just after a downpour. Follow the last gold disc into the eye of a giant catfish. Its long fins pass behind distant buildings first. The second pass brings the animal almost close enough to touch. It banks across the street above the pair and leaves a spreading wave of light along the pavement. Keep the camera on the run and the hands visible. Give the player the first clear view of each danger well before the timing window.

## Place and light

- [GO TOKYO on Shibuya](https://www.gotokyo.org/en/destinations/western-tokyo/shibuya/index.html) and the [Tokyo night guide, Shibuya and Harajuku](https://www.gotokyo.org/book/wp-content/uploads/2019/10/2010_tokyonightstory_2020_EN.pdf#page=22) inform the diagonal zebra crossings, simultaneous foot traffic and the way large luminous faces colour the crowd. Open the street into an intersection and clear the sky for the animal.
- [Akihabara Electric Town](https://www.gotokyo.org/en/spot/55/index.html) informs the tightly layered shop fronts. Stack lamps, narrow text panels, vending bays and a game arcade in the close approach. Set all signs in original geometric lettering or pictograms. No real shop names, games, characters or posters.
- [JR Central’s 2025 guide, dedicated tracks](https://global.jr-central.co.jp/en/company/data-book/_pdf/2025.pdf#page=7) explains the separation of the train from street traffic. Put the original express beside the run on a raised viaduct. Its passing gust lifts a loose awning. The awning is the playable hazard, and the train stays on the rails.
- Build original shapes and surface maps in Blender and Python. The glossy ground breaks the coloured strips into small irregular pieces. Reflect cool signs on wet paving and let amber shop windows warm the shadows on the hands. Keep the horizon deep blue, hold shadow detail on the hair and use steady light throughout.

## Blocking sheet

All distances are metres from the Paris start. Follow the [stage grid](../../data/stages.json), the same four-link running corridor and half-chunk bays as the [Flood Clock](temple.md). The extra chunk beyond 400 gives the last wave and the musical answer room to land. Rotate each lane challenge by a seeded left or right choice.

| Distance | Action |
| --- | --- |
| 295–315 | The last roller has cleared. The low desert sun splits into the long reflected streaks of a wet street. Sweep a luminous front across the road and then the grip. Hold input through the entire change. |
| 315–345 | A narrow shopping street. Dodge a toppling arcade cabinet, jump the cans spilled by the vending machine, dodge a second cabinet. |
| 345–370 | Look up the right side for the express. Duck under the dislodged awning, then dodge a moving vending machine and jump another row of cans. |
| 370–390 | Two opposing flows of umbrellas on the diagonal crossings. Take the opening in each crowd. The people make room on a miss. |
| 390–410 | The Rain Bell sounds. Duck the trailing whisker and jump the luminous wave. Run under its climbing tail into clear air. |

## After closing time

Follow the left bank of lamps from the first blue drinks cases into the flower stall, a coffee counter and the games room. Follow the right bank past the capsule machines and the first hanging curtain. Let the colours swap sides at the rail. Alternate the deep counters with narrow bright objects turned toward a runner coming up the street. The road remains clear between the two guide rails.

- In the [Akihabara shop walk](https://ameblo.jp/zgauge100606/entry-12872616960.html), the repeated round machines are visible under striped shades before you can see into the shop. Place the crank handles and the capsules just under the valance. Pull the floor sign out to the end of the shade.
- The [evening lane in Akihabara](https://weekly.ascii.jp/elem/000/001/660/1660969/) has concentrated pools of cold white light above the vending shelves. Keep the retrieval wells dark and let the buttons, bottle labels and coin returns take the light.
- The [Higashi Koji street study](https://4travel.jp/dm_shisetsu/11851052) shows a partly open shop, a short curtain and a row of unoccupied stools. A [food counter in a narrow alley](https://unsplash.com/photos/people-eating-at-a-small-restaurant-in-a-narrow-alley--BJuc0QmH9g) shows the depth between the pendant lights, the ordering board and the kitchen. Place the warmest lamps along this line.
- The [night street photographs](https://www.missuswanderlust.com/asia/tokyo-japan-2) show how the long upright signs sit in front of an office grid. Give the roof signs their own support rails, spotlights and visible power lines. Leave the gap between them open for the express.

Use only these observations. Draw new glyphs, price marks, shop fittings, products and machines. All photographs stay out of the project.

## The scramble

Give the two opposing lines six adults apiece. Use the original cast in [the stage sheet](../../data/tokyo.json). The first group follows a red dome, the second a striped gold umbrella. Keep the people closest to the gap legible in profile, with separate collars, lids, brows, cheek planes, hairlines and shoe welts. Alternate folding handles with hands carrying bags, a camera and backpack straps. Let the fabric wrinkle around the moving elbow. On the approach the legs should separate clearly on the wet paint.

Start at the outer kerb and advance five half links, then gather the trailing foot. Key the shoulders against the hips, check the street and brake before the open lane. Use the [nominal walking trial](https://www.nature.com/articles/s41597-022-01817-1) to set pace and the [step width interval](https://pmc.ncbi.nlm.nih.gov/articles/PMC10730124/) to space the feet. Author the poses in Blender. Keep the sole on the road through stance, including frames between keys. The rig is a visual layer on the crossing. The existing gate determines the cue, score, clearance and the step back on a miss.

## The Rain Bell

An original, airborne river catfish. Its broad blunt head carries twin inset amber eyes, an enormous downturned lower jaw, two sweeping whiskers and a fan of translucent-looking enamel fins. The belly carries three bright bell shapes with a swinging tongue in each. Dark blue overlapping scales and turquoise edges give the silhouette a clear top and bottom. Bend the spine in sequence from skull to split tail. Fold the near fin into the bank and let the two whiskers trail the head by different amounts. The danger travels with the bright pendant at the end of the long whisker.

The first appearance is a question over the skyline. Answer it with a close dive, a pitched low bell and a long, rising fin stroke. Avoid violent contact with anything in the city. There are no attacks on landmarks, pedestrians or the train. Keep the animal and all sound sources original.

## Audio and rehearsal

Carry the desert guitar bend into a portamento lead. Change the backing on a bar to a synthwave bass, electric keys, drum machine and a wide pad. Pan the express on its elevated path, then let a low bell and water announce the two final cues. Use the existing motion controls. Give practice its own score and start immediately after the last rolling stone with the full approach speed.

## Inspect the moving district

Use Blender 5.3, Python with NumPy and SciPy and a configured CPU build. Run from the project root. The camera rig and print lights are separate from the glTF sent to the player.

```sh
python3 tools/stages/tokyo/surfaces.py
blender -b --factory-startup --python-exit-code 1 -P tools/stages/tokyo/people.py
blender -b --factory-startup --python-exit-code 1 -P tools/stages/tokyo/build.py
cmake --build out/cpu --target tokyo-timeline
out/cpu/tokyo-timeline out/stages/tokyo/cues.txt
blender -b --factory-startup --python-exit-code 1 -P tools/stages/tokyo/studio.py -- --save
blender -b --factory-startup --python-exit-code 1 -P tools/stages/tokyo/studio.py -- --proof crossing street supper
```

Open `out/stages/tokyo/Electric-Rain.blend` and scrub the crossing. Both takes remain editable as NLA strips. Each camera has a marker at its intended frame. The markers leave the active camera alone so you can inspect a whole action from one angle. Select **Study street** in the Outliner and make it the active camera for a moving view that clears the ten obstacles. It is a location study. Check the grip and cues in the player. Remove `--proof` for the 1080p Cycles print and omit the names to render every angle.
