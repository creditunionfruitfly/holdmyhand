# Hold My Hand: Chaos Run

**A first-person endless runner for Windows and the browser. You are the boyfriend, pulled by the hand through ten places that morph into one another while everything goes wrong.**

A parody of the hand-holding travel-photo trend. Her hand never lets go, and the world changes around the two of you without a single cut, from golden-hour Paris to a space station and the dive home.

> **Phase 4** — The full Journey opens in Paris. Reach a place in Journey to earn its **Start At**, then bring Her home through both dives.
>
> [Play the latest WebGPU build](https://creditunionfruitfly.github.io/holdmyhand/) or [build the Windows player](#getting-started).
>
> [Repository](https://github.com/creditunionfruitfly/holdmyhand) · [Getting started](#getting-started)
>
> **Engine:** [RaySynapse](https://github.com/georgevibing/raysynapse), an MIT-licensed C++23 renderer, pinned through the fork `creditunionfruitfly/raysynapse` (branch `holdmyhand`, cut at `059f0b5`). The game supplies the loop, input, physics and sound
>
> **Builds:** Direct3D 12 on Windows x64 (feature level 12.0, Shader Model 6.5, optional DXR 1.1) and WebGPU in the browser through Emscripten. Desktop Chromium is the reference browser. Play with a keyboard, gamepad or landscape touch controls.
>
> **Research:** [Hold My Hand: Chaos Run — Technical Research and Refinement](https://claude.ai/artifact/Rop2Jjia32wXLfpcBXXcRK), mirrored in `docs/research.md`, including the RaySynapse audit
>
> **Phase order** — P1 Foundation → P3 Her → P2 The hand-hold → P4 The world → P5 Refinement. Advance as soon as the evidence passes.

The research document checks every technical claim in the pitch against sources: 5 stand as written, 5 are refined, 8 change and 2 cannot be verified publicly. It also audits RaySynapse at commit `059f0b5`: a capable renderer, three days old, qualified on one GPU and without the character systems this game leads with. This README turns both into the build. Where the two disagree, the research document's sources win and this README gets a fix.

## Contents

- [The game](#the-game)
- [Her: the protagonist](#her-the-protagonist)
- [Character pipeline](#character-pipeline)
- [Strand hair](#strand-hair)
- [The hand-hold rig and camera](#the-hand-hold-rig-and-camera)
- [The ten stages](#the-ten-stages)
- [Morphing and streaming](#morphing-and-streaming)
- [Rendering on RaySynapse](#rendering-on-raysynapse)
- [Sound and haptics](#sound-and-haptics)
- [Performance and testing](#performance-and-testing)
- [Technical decisions](#technical-decisions)
- [Architecture](#architecture)
- [Repository layout](#repository-layout)
- [Getting started](#getting-started)
- [Playtest builds and CI/CD](#playtest-builds-and-cicd)
- [Phases and review gates](#phases-and-review-gates)
- [Working with agents](#working-with-agents)
- [References](#references)
- [Legal](#legal)

## The game

**The run.** You see through his eyes. She runs about 1.3 m ahead with your hand in hers and pulls you through ten stages in a fixed order. Hazards arrive in chains; you strafe, jump and slide, and every move stretches the arms between you. When the tether pulls hard, she looks back, and her face tells you how it's going.

**Modes.**

| Mode | What it is | Lands |
| --- | --- | --- |
| Journey | Paris to orbit and the dive home: ten stages in order, then the finale | P4 playable, P5 tuned |
| Start At | Enter a place through the previous transition and continue. Journey earns each start. | P4 |
| Practice | Retry just the last failed stage. A clear removes the retry. | P4 |
| Endless | Keep running after the Paris landing. Score, hearts and Chaos carry over to the next lap. | P4 |
| Photo mode | Pause, frame the shot, let the image settle, capture a clean still | P5 (version 1) |

[The Long Way Home](docs/sprints/P4-The-Long-Way-Home.md) takes the pair from the first [Skydive](docs/references/sky.md) through the [Space Station](docs/references/station.md) to a harder second dive over Paris. The final descent is part of the finale. Choose **Don't show this again** at the landing to keep running through future celebrations.

**Controls.** Every action rebinds; bindings live in `data/input.json`. There is no free look: the camera belongs to the run.

| Action | Keyboard | Gamepad (XInput on Windows, standard mapping in the browser) |
| --- | --- | --- |
| Strafe | A and D, or the arrow keys | Left stick or d-pad |
| Jump | Space or W | Bottom face button (A, Cross), button 0 |
| Slide | S or C | Right face button (B, Circle), button 1 |
| Pause | Esc | Start (Menu, Options), button 9 |
| Photo mode | P | Back (View, Share), button 8 |

**Chaos Meter.** Near misses and chained dodges fill it; a hit costs one of three hearts and drains it. It raises run speed, hazard-chain length and the score multiplier. Its screen effects (field-of-view kick, shake, chromatic aberration) obey the comfort settings, so a player with every effect at zero plays the same game. Speeds, chain rules and scoring live in `data/run.json` and `data/chaos.json`.

**Pillars.**

- **One continuous shot.** The camera never cuts. Stages change through a world-space dissolve over streamed chunks.
- **A believable partner.** Her face, skin, eyes and hair follow measured references and physically based models, not guesswork.
- **Hair that moves like hair.** Guide strands are simulated on the GPU every step and drive the rendered strands.
- **The tether is the controller.** A simulated constraint between the two wrists turns every dodge into a pull she feels and you feel.
- **Honest light.** RaySynapse's Direct3D 12 build can trace one bounce and rough reflections with DXR, and its WebGPU build is raster only; neither path-traces this game every frame. Bounce light comes from probe grids path-traced on the CPU, and path tracing waits for photo mode version 2.
- **Comfort and safety.** Every camera effect has a control that reaches zero, and nothing flashes more than three times a second.

## Her: the protagonist

She is a fictional young adult woman of Slavic appearance. Her in-game name is **Her**. The owner's synthetic sheet fixes her face, silhouette, wardrobe and expressions. Keep that sheet outside Git and the player. Her height is 168 cm in [character.json](data/character.json). Use the [full-body and hand review](docs/reference/her-and-the-handhold.md) before fitting the camera.

| Trait | Spec | Checked by |
| --- | --- | --- |
| Hair | Waist length and sandy brown-blonde: about 63 cm from the crown and 76 cm from the front hairline at her height ([Robbins 2003](https://library.scconline.org/v054n04/49)); see [Strand hair](#strand-hair) | Groom lengths measured in Blender; a Cycles reference render |
| Eyes | Deep blue irises with a darker limbal ring; the blue is structural, from Tyndall scattering in a low-melanin stroma ([Wikipedia](https://en.wikipedia.org/wiki/Blue_eyes)) | A look-dev frame under neutral light against the reference sheet |
| Lips | Full | The reference-sheet turnaround |
| Nose | Small, with a slightly bulbed tip | The reference-sheet turnaround |
| Build | Slim | Body proportions against the reference sheet |
| Skin | De-lit synthetic albedo, tone as on the reference sheet, with subsurface scattering | Look-dev frames in three lighting set-ups |

**Face rig: 67 morph targets.** The 52 ARKit blend shapes plus Meta's 15 visemes, named exactly as below so ARKit capture data drives her without a remap ([Apple](https://developer.apple.com/documentation/arkit/arfaceanchor/blendshapelocation), [Meta](https://developers.meta.com/horizon/documentation/unity/audio-ovrlipsync-viseme-reference/)). Visemes carry a `viseme_` prefix so `E`, `I`, `O` and `U` never collide with other names. In ARKit, left and right are the face's own sides: `eyeBlinkLeft` closes her left eye, which sits on the viewer's right.

```text
Left eye (7):   eyeBlinkLeft eyeLookDownLeft eyeLookInLeft eyeLookOutLeft eyeLookUpLeft eyeSquintLeft eyeWideLeft
Right eye (7):  eyeBlinkRight eyeLookDownRight eyeLookInRight eyeLookOutRight eyeLookUpRight eyeSquintRight eyeWideRight
Mouth, jaw (27): jawForward jawLeft jawRight jawOpen mouthClose mouthFunnel mouthPucker mouthLeft mouthRight
                mouthSmileLeft mouthSmileRight mouthFrownLeft mouthFrownRight mouthDimpleLeft mouthDimpleRight
                mouthStretchLeft mouthStretchRight mouthRollLower mouthRollUpper mouthShrugLower mouthShrugUpper
                mouthPressLeft mouthPressRight mouthLowerDownLeft mouthLowerDownRight mouthUpperUpLeft mouthUpperUpRight
Brows, cheeks, nose (10): browDownLeft browDownRight browInnerUp browOuterUpLeft browOuterUpRight
                cheekPuff cheekSquintLeft cheekSquintRight noseSneerLeft noseSneerRight
Tongue (1):     tongueOut
Visemes (15):   viseme_sil viseme_PP viseme_FF viseme_TH viseme_DD viseme_kk viseme_CH viseme_SS viseme_nn
                viseme_RR viseme_aa viseme_E viseme_I viseme_O viseme_U
```

**Look-back reactions.** Each reaction is built from the Facial Action Coding System's action units ([Wikipedia](https://en.wikipedia.org/wiki/Facial_Action_Coding_System)), paired with the nearest ARKit shapes and tuned by eye. Her eyes start every look-back a few frames before her head turns.

| Reaction | Built from (FACS) | ARKit shapes driven | When |
| --- | --- | --- | --- |
| Shock | Surprise: AU1 + AU2 + AU5 + AU26 | browInnerUp, browOuterUpLeft/Right, eyeWideLeft/Right, jawOpen | A hazard is close |
| Panic | Fear: AU1 + AU2 + AU4 + AU5 + AU7 + AU20 + AU26 | The shock set plus browDownLeft/Right, eyeSquintLeft/Right, mouthStretchLeft/Right | Tension at the limit |
| Exhilaration | Happiness (AU6 + AU12) with AU1 + AU2 and AU26 | cheekSquintLeft/Right, mouthSmileLeft/Right, browInnerUp, browOuterUpLeft/Right, jawOpen | After a near miss |
| Amusement | Happiness (AU6 + AU12), one side stronger, with AU25 | cheekSquintLeft/Right, uneven mouthSmileLeft/Right, a slight jawOpen | After a clean chain |

Her shouts are short voice lines. Lip-sync comes from offline phoneme alignment mapped to the 15 visemes and stored as curves per line in `audio/voice/visemes.json`.

**Skin.** RaySynapse has no subsurface scattering; its roadmap's character row names skin scattering, eyes and hair as goals still to be met ([roadmap](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/roadmap.md)). Face and body skin get separable subsurface scattering, two 1D convolutions reported at under 0.5 ms per frame ([Jimenez et al. 2015](https://www.cg.tuwien.ac.at/research/publications/2015/Jimenez_SSS_2015)), as the game's own pass between RaySynapse's scene pass and its temporal resolve, masked by the material-ID target the fork adds. Ears, nostrils and fingers add a thickness-based transmission term after Barré-Brisebois and Bouchard (GDC 2011). Textures arrive de-lit, so baked light never doubles the game's light.

**Eyes.** Each eye is an eyeball with sclera and iris under a refracting cornea, a tear-line strip along the lower lid and a soft occlusion shell where the lids meet it. The shader targets cornea refraction, caustics, pupil dilation, limbal darkening and subsurface scattering ([Unity HDRP eye shader](https://docs.unity3d.com/Packages/com.unity.render-pipelines.high-definition@15.0/manual/eye-shader.html)). Pupil size follows scene exposure. Because her iris color is structural, it is authored from close-up reference under neutral light and never painted as one flat saturated blue. RaySynapse's surfaces stop at base color, normal, occlusion, roughness, metal, emission and coat, so the eye is a host shading program that RaySynapse's surface shader calls through a fork patch.

**Clothing.** A white collared shirt, belted dark pinstripe trousers and flat dark shoes, matching the synthetic sheet. Hems and straps ride spring-bone chains with sphere and capsule colliders on her body, written in the game and applied to her rig's bone transforms before skinning; there is no cloth solver in the slice.

**Framing.** The pitch centered her lower half. The trend frames her back, shoulders, hair and outstretched arm against the landmark, so the camera does too: her hair and reaching arm hold the center of frame and the landmark fills the space beyond her shoulder. The camera never lingers on her body, and her face appears when she looks back.

**Likeness and consent.** A real person's face is used only with a signed release covering the game, its marketing and changes to the likeness; without one, the face is synthetic. Releases and reference photos stay outside the repository. Every asset derived from a real person's photos carries `likeness_release: <id>` in its provenance sidecar, and `pnpm character:check` fails without it.

## Character pipeline

The owner chose an original synthetic pipeline in Blender. Use the supplied design as the identity reference, build the complete clothed character and both grip poses, and keep the source sheet outside Git. The P3 authoring workstation runs Blender 5.3.1. Export in metres through the existing glTF and RaySynapse hand-off.

| Step | Input | Output | Tool | Owner |
| --- | --- | --- | --- | --- |
| 1. Head | Owner-approved synthetic design | Quad head mesh; de-lit 4K albedo, normal, roughness and cavity maps | Blender | Character TD |
| 2. Body | Slim adult female base in A-pose | Full-body mesh with a neck seam matching the head | Blender | Character TD |
| 3. Assemble | Steps 1 and 2 | One skeleton, 67 head shapes, eyes, teeth, tongue, outfit, the waist-length groom | Blender | Character TD |
| 4. Ship | Step 3 | `her.rig` with BC7 maps, compiled from the exported glTF; the groom as `her.hair.bin` | Blender glTF exporter, then RaySynapse's rig compiler (`node extern/raysynapse/engine/animation/compile.mjs`) | Character TD |

**Export rules.**

- Meters, +Y up, A-pose rest. One skeleton for body, head, eyes and outfit; bone names in `art/character/rig/skeleton.json`, with `jaw`, `eye_L` and `eye_R` bones and full arm chains (shoulder, upper arm, forearm, hand, fingers) for the grip IK.
- Head and body are separate skinned meshes on that skeleton, with identical vertex positions and normals along the neck seam. Morph targets live on the head mesh only, so the body never carries 67 sets of deltas.
- glTF stores morph-target names in `mesh.extras.targetNames`, which Blender's exporter writes. RaySynapse's rig compiler takes target names through glTF-Transform and falls back to `Shape0`, `Shape1` and so on, so `character:check` fails on any generated name.
- The compiler decodes meshopt, generates missing tangents with MikkTSpace, keeps up to eight joint influences per vertex and stores morphs as sparse deltas; a rig holds up to 8,192 morphs ([animation](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/animation/README.md)). Maps may arrive as PNG, JPEG or KTX2 and ship as BC7, which the browser build needs `texture-compression-bc` to sample.
- Her actors skin on the CPU and upload only changed ranges: RaySynapse's GPU skinning refuses active morph targets ([skinning](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/skinning.md)), and her face always has some. The fork's GPU morph pass replaces that path once it measures faster on the reference machines.
- The groom exports through `tools/hair/export_groom.py`: guide curves (32 points each), render-strand roots as barycentric coordinates on the scalp mesh, guide indices and weights, and per-strand random seeds.
- `pnpm character:check` verifies the 67 names, the skeleton, units, the seam, texture formats, the groom file and provenance, including likeness release IDs.

## Strand hair

Guide strands are simulated on the GPU every step and drive many more interpolated render strands, the split production engines use: Frostbite reported about a 5x gain from simulating roughly a tenth of its strands and interpolating the rest ([Tafuri, SIGGRAPH 2019](https://www.advances.realtimerendering.com/s2019/hair_presentation_final.pdf)). The pitch's 2,048 guides and 125,000 render strands (about 61 per guide) stay as the target for the High and Cinematic presets. That count sits between the roughly 100,000 hairs of an average head and the 150,000 listed for blondes ([Healthline, after Harvard BioNumbers](https://healthline.com/health/how-many-hairs-on-a-human-head)). For scale, Frostbite's long-hair test simulated and drew 10,000 strands of 24 points in 4.7 ms of physics and 4.5 ms of rendering on a PS4, so P3 measures the count on target GPUs.

**Groom.**

- **Length.** Waist length measured from the crown is 61 to 63.5 cm on the three women, 158 to 170 cm tall, in Robbins's panel, plus 12.7 cm measured from the front hairline ([Robbins 2003](https://library.scconline.org/v054n04/49)). At 168 cm she gets about 63 cm from the crown and 76 cm from the front hairline. Strands from the front hairline are longer than strands from the nape, so every end lands on one waist line.
- **Cross-section.** Elliptical; Blender's Huang model recommends an aspect ratio of 0.65 to 0.9 for Caucasian hair ([Blender manual](https://www.blender.org/manual/en/render/shader_nodes/shader/hair_principled.html)).
- **Guides.** 2,048 guides of 32 points each, about 2.4 cm per segment on the longest strands, placed by area across the scalp with more density at the hairline and parting.

**Simulation.** Compute on both builds, written in Slang and compiled to DXIL and WGSL, on fixed sub-steps from the simulation clock. One invocation walks each guide from root to tip. RaySynapse has no hair and keeps hair work on hold, so the solver and the strand pass are the game's own; the strands draw into the Pipeline's HDR and motion targets before the temporal resolve through the fork's pass hook.

| Part | Method | Source or reason |
| --- | --- | --- |
| Inextensibility | Dynamic Follow-The-Leader: zero stretch in one iteration per step; velocity correction scaled by `s_damping`, starting at 0.9 as the paper suggests | [Müller, Kim and Chentanez 2012](https://matthias-research.github.io/pages/publications/FTLHairFur.pdf) |
| Fast root motion | Root acceleration propagated toward the tip with a 0-to-1 weight, so jumps, slides and tether yanks never stretch strands | TressFX sudden shock handling ([GPUOpen](https://gpuopen.com/tressfx-4-simulation-changes/)) |
| Body collision | Signed distance fields of her body and hands, rebuilt every frame from the skinned mesh; capsules for his arm and hand | TressFX 4 ([GPUOpen](https://gpuopen.com/tressfx-4-simulation-changes/)) |
| Style | Shape constraints pulling each guide toward its rest groom | Keeps the parting and the fall at a run |
| Air | Drag against the air velocity relative to each segment (run speed plus wind), with divergence-free curl-noise gusts | Strands live in world space, so a turn in the path yields the centripetal sweep the pitch asks for |
| Volume | Density-grid repulsion between neighboring guides | Stops long hair collapsing into a sheet |

Tuning lives in `data/hair.json`. GPU float results differ between devices, so gameplay and replays never read hair state.

**Shading.** The reference is Frostbite's model: a far-field Marschner BSDF with R, TT and TRT lobes and melanin-driven absorption, dual scattering for light that passes through many fibers, and four-layer deep opacity maps for self-shadowing, with a constant-density Beer–Lambert fallback. Light hair absorbs little, so its transmitted lobes and multiple scattering carry much of its color. Kajiya-Kay, which has neither, is kept only for the lowest preset.

**Color calibration.** Look-dev renders the same groom in Blender Cycles with the Principled Hair BSDF (Chiang model, default IOR 1.55), whose melanin presets put blonde at 0.25 and brown at 0.75. Sandy brown-blonde sits between them with low melanin redness. The pair of values that matches the approved reference becomes the absorption input of the real-time shader, and P3 compares the two renders side by side.

**Rasterization.** Each render strand is a camera-facing ribbon built in the vertex stage from the interpolated guide curve. A strand thinner than a pixel is widened to pixel size and its opacity reduced to keep coverage; Frostbite warns that widening alone makes hair look like "thicker spaghetti or straw". Coverage is resolved with dithered transparency under RaySynapse's temporal resolve and checked against a supersampled reference frame.

**Presets, not distance LOD.** She stays about 1.3 m from the camera, so hair detail is a preset rather than a distance switch. Lower presets draw fewer interpolated strands, each widened to hold coverage, with the counts chosen from P5 measurements. The lowest preset uses hair cards on a CPU spring chain for adapters that miss the frame-time target with strands.

## The hand-hold rig and camera

The camera is his eyes, and everything the player feels arrives through the linked arms, so the tether is a simulated constraint rather than an animation.

**Camera.**

- Mounted on his eye bone, so his eye height comes from his rig, not a constant.
- Vertical field of view 60° by default, about 91.5° horizontal at 16:9, with a slider from 50° to 80°.
- Near plane 5 cm, so her hair and his hand never clip, with reversed depth in the scene pass (`Quality::reversedDepth`) for precision out to the far stages.
- His arm is a first-person mesh driven by the same rig as his body, entering the lower frame toward her hand. Handedness is a setting that mirrors both arms.

**Tether, in solve order.**

1. His arm and hers are two-bone IK chains (shoulder, elbow, wrist) that meet in an interlocked grip pose. RaySynapse's `reach` solves each two-link chain with an explicit pole, and `aim` turns her head and eyes.
2. Between the wrists sits an XPBD distance constraint: slack below rest length, compliant up to full reach, rigid at the limit. XPBD's total Lagrange multiplier gives a constraint-force estimate that can drive force-dependent effects and devices ([Macklin, Müller and Chentanez 2016](https://matthias-research.github.io/pages/publications/XPBD.pdf)). From the paper's equation of motion (eq. 8), the constraint force over a step is ∇Cᵀλ / Δt²; divided by the force at the rigid limit, it becomes the tension signal from 0 to 1.
3. Strafe, jump and slide move his body. The constraint pulls her off her run line and drags the camera toward her, so a wide dodge yanks both of you.
4. Tension above the look-back threshold triggers a reaction, and context picks which one (see [Look-back reactions](#her-the-protagonist)).

She runs about 1.3 m ahead. With both arms near full reach that leaves little slack, so the stretch comes from shoulders and torso lean, and the rigid limit is set from the two rigs' measured reach. Compliances, sub-steps (starting at four per 60 Hz step) and thresholds live in `data/tether.json`.

**What tension drives, and the control that turns each one down.**

| Output | Driven by | Player control |
| --- | --- | --- |
| Camera pull and roll | Tension | Camera-motion slider down to 0 |
| Field of view | Speed | FOV slider, plus an FOV-kick slider down to 0 |
| Head-bob | Run cadence from the animation, never a separate sine | Slider down to 0 |
| Camera shake | Impacts | Slider down to 0 |
| Chromatic aberration and motion blur | Chaos Meter | On/off toggles |
| Rumble | Tension on the strong (low-frequency) motors, impacts on the weak (high-frequency) motors | Haptics slider down to 0 |

**Comfort.** Xbox Accessibility Guideline 117 says to avoid camera shake, camera bobbing and motion blur or provide a way to turn them off, and to provide an adjustable field of view ([Microsoft](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/117)). Every effect above ships with its control, and a reduced-motion preset on the first launch screen sets them all to zero in one step. Lightning, plasma, signage and impact flashes follow WCAG 2.3.1: no more than three flashes in any one second unless the flashing area stays under 25% of a 10° visual field ([W3C](https://www.w3.org/WAI/WCAG22/Understanding/three-flashes-or-below-threshold.html)). A flash limiter in the pass before display encoding enforces it.

## The ten stages

Each stage keeps the pitch's hazards, anchored to how the place and the physics behave. Cartoon props (anvils, rockets, giant springs) carry an original brand, Calamity Supply Co. as a placeholder, never ACME, the company from the Road Runner shorts ([Wikipedia](https://en.wikipedia.org/wiki/Acme_Corporation)). The research document's stage table holds the sources.

| # | Stage | Accuracy anchor | Hazards | Slice quality |
| --- | --- | --- | --- | --- |
| 1 | Paris, golden hour | Daytime views of the Eiffel Tower are public domain; its illuminations are protected, so the tower stays unlit ([SETE](https://www.toureiffel.paris/en/business/use-image-of-eiffel-tower)) | Falling pianos, rolling wine barrels, swinging girders from a renovation scaffold | Final, P4 |
| 2 | Cursed Temple | An invented ruin, not a real temple or sacred site | Rolling boulder, pendulum blades, dart walls, a collapsing floor | Final, P4 |
| 3 | Sahara | Quicksand is about twice as dense as a person: a body sinks to the waist, no further ([National Geographic](https://www.nationalgeographic.com/science/article/quicksand-science-why-it-traps-how-to-escape/)) | Sandstorm wall, tumbling boulders, quicksand that slows and holds | Lit blockout, P4 |
| 4 | Tokyo | Shinkansen routes are fully grade-separated and run on viaducts ([Wikipedia](https://en.wikipedia.org/wiki/Shinkansen)), so the bullet train passes on a viaduct beside the course | Toppling arcade cabinets, Shibuya scramble crowds, vending machines, the viaduct train, an original kaiju | [Detailed review, P4](docs/references/tokyo.md) |
| 5 | Miami Beach | Art Deco frontage and lifeguard towers; debris travels with the hurricane wind | Speedboats, flying umbrellas, wind-borne debris | [Detailed review, P4](docs/references/miami.md) |
| 6 | Australia | Red kangaroos gather in mobs and pass 56 km/h ([NSW National Parks](https://nationalparks.nsw.gov.au/plants-and-animals/red-kangaroo)); Australians say bushfire | A crossing mob, boulders, a bushfire wall | Lit blockout, P4 |
| 7 | St. Petersburg, White Night | During June’s White Nights, Palace Bridge can rise over open water at its [scheduled 01:10 opening](https://mostotrest-spb.ru/news/utverzhden-grafik-razvodki-mostov-na-2026-god-1670). The copper lions at Palace Pier guard the descent from Admiralty Embankment. | Unfolding tripods, a concert case and banner, a lion’s rolling ball, mooring gear, a dropping canopy and one Asteroid that sends a swell through a floating landing | [White Night, P4](docs/references/neva.md) |
| 8 | Antarctica, Blue Passage | Low summer light in a fictional inlet inspired by Skontorp Cove. Thick glacier ice preferentially absorbs red light ([USGS](https://www.usgs.gov/faqs/why-glacier-ice-blue)). | Crevasses, low arches, two avalanches and a calving front | [Detailed review, P4](docs/references/polar.md) |
| 9 | Skydive | Belly-to-earth terminal velocity is about 200 km/h ([Wikipedia](https://en.wikipedia.org/wiki/Speed_skydiving)) | Bank around cargo and formation flyers, flare over tow lines and dive below silk. Clear ten gates here, then fourteen closer together after re-entry. | [Open the Air, P4](docs/references/sky.md) |
| 10 | Space Station | The ISS averages about 420 km up at 17,500 mph ([NASA](https://www.nasa.gov/wp-content/uploads/2023/06/lg-2023-05-010-jsc-iss-litho-updates.pdf)); vacuum carries no sound | Drift through the docking ring, pass the booms and shutters, then take the shield through the atmosphere into Skydive again. | [A Choir of Windows, P4](docs/references/station.md) |

"Lit blockout" means final layout, collision, hazards, baked probe grids and occlusion, and sound, with stand-in materials and props. Final art for Stages 3 to 10 comes after the slice (see [After P5](#after-p5)).

**Reference dossiers.** Before blockout, each stage gets `docs/references/<stage>.md`: the real place's layout, scale, materials and light, with links to the pages used. References are for looking: nothing from them ships, and no stage reproduces a real photograph.

**Out of bounds.**

- The temple stage's film hero: no name, hat or whip.
- Existing studio monsters in Tokyo; the kaiju is an original design.
- The Eiffel Tower's night lighting in anything published.
- The real people behind the travel-photo trend: no names, hashtags or recreations of their photos.
- Churches, cathedrals and sacred sites as destruction targets, including St. Petersburg's cathedrals and Uluru.
- Real brands and logos on props, vehicles and storefronts.

## Morphing and streaming

The run is one continuous track of chunks, and a stage change is a world-space dissolve between two sets that are both fully resident before it starts. Nothing compiles during a run; decoding runs off the frame, and uploads are capped per frame.

- **Track.** Fixed-length chunks carry a stage tag. The spawner keeps the current chunk, the chunks ahead and a morph span where two stages overlap, and places hazards from a per-chunk seed so a run replays exactly. Chunk origins are RaySynapse grid positions (`engine::world`: signed 64-bit cells plus double offsets), and the render origin moves with the camera, so float precision holds however far the run goes.
- **Curvature.** A vertex-stage bend lowers each projected position by the square of its distance ahead, so new chunks rise over a horizon instead of popping in. The bend is visual only: physics, hazards and the tether run on the flat track, and shading uses the flat world position too, so shadow maps, probe-grid lookups and DXR rays agree with the geometry they were built from. It is a fork patch in the scene pass, matched in the strand pass, and it bends the previous frame's projected position as well, or motion vectors smear the horizon under the temporal resolve.
- **Dissolve.** Inside the morph span each fragment compares world-space noise plus its distance from a seam ahead against a threshold that sweeps toward the player. The outgoing set discards fragments past the threshold and the incoming set discards those short of it, so both stay opaque, nothing needs sorting, and the temporal resolve smooths the dithered edge. A thin emissive rim marks the seam. The discard is a second fork patch, in the scene, shadow and light passes alike, so a dissolved surface casts no shadow.

| Hitch source | Fix |
| --- | --- |
| Pipeline creation | Every pipeline state, the game's extension passes included, is built when the Pipeline is created; on Direct3D 12 the disk cache (`RAYSYNAPSE_PSO_CACHE`) shortens later launches |
| Pack decoding | RaySynapse's asset stream: a worker thread in the Windows player, bounded cooperative steps in the browser; neither touches the live scene |
| Geometry and texture upload | Mesh pages and texture replacement with a per-frame byte limit, published on the render thread ahead of the morph span |
| Scene topology | Streamed meshes reuse reserved pages, so the Pipeline is never rebuilt during a run |
| Allocation | Pooled hazards, particles and audio voices; no allocation in the update loop |
| Disposal | The outgoing stage's pages are released only after its dissolve has finished |
| Probe-grid solve | Traced off the frame; only a small 3D-texture upload reaches it, and a chunk whose live solve is late goes resident on its baked grid |

`src/world/streaming.cpp` owns the order: fetch, decode, upload, then mark the chunk resident. The Windows player reads packs from disk. The browser player fetches each pack over HTTP and submits the bytes to the asset stream, as RaySynapse's loading guide describes for network content ([loading](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/loading.md)). A chunk's baked probe grid arrives with its other assets; where live solves are on, the spawner also asks the solver for a fresh solve as it places the chunk, and the result replaces the baked grid whenever it lands. The morph span starts only on a resident stage; if streaming falls behind, the run lengthens the current stage by whole chunks rather than morphing early.

**Texture streaming limits.** Each texture replacement request may charge up to 96 MiB of padded image data, and the device holds at most 512 MiB of replacements outstanding ([streaming](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/streaming.md)), so stage textures stream by chunk rather than by stage.

**The deformation patch.** A RaySynapse `MeshStream` reserves the scene's whole deformation suffix, which skinned actors also occupy. The fork's first patch lets the stream and each actor declare their own ranges, so streamed chunks and her skinned body share one scene. Until it lands in P3, gray-box stages load whole.

## Rendering on RaySynapse

RaySynapse supplies the renderer for both builds. The game supplies the loop, input, physics and sound. Desktop Chromium with hardware WebGPU is the reference browser. A browser without WebGPU gets an explanation on the start page.

The [touch player](docs/decisions/0008-mobile-journey.md) requests native BC7 when available. On touch adapters without BC compression it expands the next authored mip to RGBA8, retaining the original transfer function. This keeps the same texture memory budget. The Windows player and BC-capable devices use the original maps.

**Set-up.** One Pipeline per build, created after the start-up benchmark picks a preset:

```cpp
// src/render/pipeline.cpp
namespace gpu = engine::gpu;

gpu::Quality quality{
    .shadowResolution = preset.shadowResolution,
    .tracing = preset.dxr ? gpu::Tracing::automatic : gpu::Tracing::raster, // DXR 1.1 where Windows hardware has it
    .sceneSamples = preset.sceneSamples,                                     // 1, or 4 for Cinematic
    .photometric = true,                                                     // lux, candela, camera exposure
    .reversedDepth = true,                                                   // precision out to the far stages
};
auto pipeline = std::make_unique<gpu::Pipeline>(scene, config, quality);
report.tracing = pipeline->tracing(); // what was actually selected, for the overlay and perf logs
```

`Quality` is fixed at construction, so a preset change rebuilds the Pipeline from the menu, never mid-run. Per-frame settings live in `gpu::Effects`: the game sets `indirect` to zero once the probe grids carry bounce light (P4), so no bounce is counted twice; `reflections` only in enclosed stages on Direct3D 12, because a DXR miss returns black; the sun's raster volume (`center`, `extent`) follows the camera; and `finish` carries each stage's curve, grade, bloom, depth of field and motion blur.

**Presets.**

| Preset | Scene samples | Hair | Probe grids | Shadows | DXR (Direct3D 12) |
| --- | --- | --- | --- | --- | --- |
| Performance | 1 | Cards on a CPU spring chain | Baked | One sun map around the camera | Off |
| Balanced | 1 | Strands, reduced count | Baked, plus live solves | Sun cascades, hero-lamp pages | Off |
| High | 1 | Full strand count | Baked, plus live solves | Sun cascades, hero-lamp pages | Rough reflections in enclosed stages |
| Cinematic | 4 | Full strand count | Baked, plus live solves | Sun cascades, hero-lamp pages | Rough reflections in enclosed stages |

Render scale is part of each preset and changes only from the menu: RaySynapse's `scaledTarget` sizes the scene below or above the window while the HUD stays at native pixels, but changing the target set clears every target to black ([frame stats](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/frame-stats.md)). During a run, measured frame time trims only strand count, live solves and DXR reflections, with hysteresis.

**Fork patches.** Every engine change lives on the fork's `holdmyhand` branch, takes caller data rather than game content, has tests on both backends and is offered upstream. `docs/engine/patches.md` logs each one with its upstream status.

| Patch | What it adds to RaySynapse | Game use | Checkpoint |
| --- | --- | --- | --- |
| Deformation ranges | A mesh stream and each skinned actor declare their own ranges of the deformation suffix | Streamed chunks beside her and both hands | D2 |
| Pass hooks | Host passes at three points: before the scene pass; after it, with the HDR, motion and depth targets; and before display encoding, with the exposed color | Hair simulation, deep opacity maps, strands, skin scattering, chromatic aberration, the flash limiter | D2 |
| Host shading programs | Host Slang functions the surface shader calls for extra shading models, chosen per material, plus a material-ID target | Skin profile, eyes | D3 |
| GPU morph deltas | Sparse morph deltas applied in the GPU skinning pass | Her face on the GPU path, if it measures faster than CPU skinning | D3 |
| Projected bend | A host curve of distance ahead, applied to current and previous projected positions in the scene pass | The horizon | D5 |
| Clip field | A world-space discard threshold in the scene, shadow and light passes | The stage dissolve | D5 |
| Irradiance grids | L2 irradiance from host 3D textures, replacing the environment's diffuse term inside their bounds | Traced probe grids | D5 |

**Light.** The research document's light section has the reasoning and sources; this is what the build uses.

| Need | Source | Notes |
| --- | --- | --- |
| Direct light | RaySynapse's photometric Pipeline: lux for the sun, candela for point and spot lights, exposure from aperture, shutter and ISO | Values from each stage's references |
| Shadows | The sun's map over a volume that follows the camera; RaySynapse's experimental shadow pages add sun cascades and a few hero lamps | Her fingers and lips rely on the nearest cascade; hair shadows come from deep opacity maps |
| Many small lights | Clustered or tiled selection, up to 4,096 point and spot lights | Tokyo arcades, Miami neon, the station's panels |
| Indirect diffuse | Traced probe grids only (below) | RaySynapse's own diffuse return stays at zero |
| Specular | Each stage's baked environment atlas; DXR rough reflections in enclosed stages on Direct3D 12 | The atlas has no parallax: right for the sky in water, wrong for nearby walls, so polished interiors favor rough finishes |
| Media and weather | RaySynapse's volume helpers and rain, snow, dust, fog and fire fields | The sandstorm, smoke, cloud banks and blizzard |
| Anti-aliasing | RaySynapse's temporal resolve: jitter, depth rejection, YCoCg clamp; one or four scene samples | Strands and the dissolve edge resolve here |
| Display | Neutral or filmic curve, temperature, contrast, saturation, bloom | No 3D LUT stage; grades per stage |

**Traced probe grids.** Bounce light on the set and on everything that moves comes from grids of spherical-harmonic irradiance probes, path-traced on the CPU. It is the technique Tuxedo Cafe ships as its Ultra lighting; the research document compares the two, and [Tuxedo Cafe's `transport.ts`](https://github.com/creditunionfruitfly/tuxedocafe/blob/f83dd5d5e20b8cfe44e27e7f2d0dda4113fe4979/src/render/gi/transport.ts) is the reference for the tracer. The game ports the design to C++, so one tracer serves the Windows player, the browser's solver worker and the bake tool.

| Module | Does |
| --- | --- |
| `src/render/gi/bvh.cpp` | Bounding-volume hierarchy over a chunk neighborhood's static surfaces: binned surface-area splits, flattened arrays, allocation-free traversal, early-out shadow rays |
| `src/render/gi/trace.cpp` | Paths from each probe: 96 Fibonacci directions shared by every probe, up to 3 cosine-weighted bounces, R2 sequences. Each bounce adds the sun or moon through a shadow ray and one power-weighted sample of the area lights and emissive surfaces; escaped rays read the stage's sky |
| `src/render/gi/project.cpp` | Nine-coefficient (L2) projection per color channel; deringing by the smallest per-band window that keeps irradiance non-negative, the strictest channel's applied to all three ([Sloan 2017](https://www.activision.com/cdn/research/Deringing_Spherical_Harmonics_PPS_V2.pdf)); packing into the half-float 3D texture atlas the grid patch reads |
| `src/render/gi/solver.cpp` | A request queue in which a newer request for a chunk replaces an older one. The Windows player runs it on a worker thread; the browser player compiles it into a separate WebAssembly module that runs in a Web Worker and exchanges transferable buffers |
| `src/render/gi/grids.cpp` | Residency: each chunk's grid on one lattice shared by the track, overlapping its neighbors by one probe spacing; uploads, the blend across overlaps and across the morph seam, and the inputs to the grid patch |
| `tools/bake/` | `pnpm bake --stage <n>`: the same tracer, built natively by the `cpu` preset, writes each chunk's default grid into its stage pack |

- **Units.** Lights keep RaySynapse's photometric units, so a grid holds irradiance in lux, in linear RGB with sRGB primaries.
- **Who uses it.** Her skin, eyes, hair and clothes, both hands, props, hazards and the set itself. Ambient occlusion is baked into each material's occlusion map, because RaySynapse's single UV set leaves no room for light maps.
- **When it solves.** Where live solves are on, the solver re-solves a chunk when the spawner places it, with its real neighbors, and when a chaos event changes its light for more than a moment: a sign that shorts out, toppled torches, emergency light after a breach. Brief light (impact flashes, lightning, plasma flicker) never triggers a solve; direct light carries it.
- **Morphs.** Inside a morph span the lookup evaluates both stages' grids and mixes them by the dissolve threshold, so the light changes exactly where the world does.
- **No shared memory.** Pages can't send the headers for cross-origin isolation, so the browser build has no `SharedArrayBuffer` and no WebAssembly threads. Buffers transfer; a second solver worker, added only if measured solves fall behind the spawner, needs its own copy of the hierarchy.
- **Starting values** live in `data/gi.json` with their sources: Tuxedo Cafe's 96 rays and 3 bounces, and a probe spacing tuned per stage from look-dev and measured solve times.

**Color.** Lighting is linear and photometric. The sun and sky are calibrated together against the camera's exposure. RaySynapse's display mapping is neutral (`x / (1 + x)`) or filmic; ACES is not built in. The Rendering Engineer picks the curve from side-by-side frames of skin, hair and the Paris sunset and records it in an ADR, then grades each stage with temperature, contrast, saturation and bloom.

**Extension passes.** The game's Slang lives in `shaders/` and compiles to DXIL (Shader Model 6.5) and WGSL through RaySynapse's `engine_shader` CMake helper, which host pipelines share with the stock passes.

| Pass | Hook | Does |
| --- | --- | --- |
| Hair simulation | Before the scene pass | Compute: Follow-The-Leader guides, collision and interpolation (see [Strand hair](#strand-hair)) |
| Deep opacity maps | Before the scene pass | Four layers from the sun's view; strands read them for self-shadowing, and the skin program for hair shadows on her neck and shoulders |
| Strands | After the scene pass | Ribbons into the HDR, motion and depth targets, with the projected bend |
| Skin scattering | After the scene pass | Separable subsurface scattering, masked by the material-ID target |
| Chromatic aberration | Before display encoding | Bound to its comfort toggle |
| Flash limiter | Before display encoding | Caps large luminance swings to the WCAG 2.3.1 limit |

**UI.** Menus, the HUD, comfort settings and photo mode are drawn with RaySynapse's HUD layer (rectangles, sprites and text from a 16 × 16 ASCII glyph atlas), composited after the display resolve at native resolution. RaySynapse ships no font, so the game adds its own atlas, built from an OFL-1.1 typeface.

**Photo mode.** The Pipeline rejects progressive accumulation, and RaySynapse keeps its offline reference setting unavailable. Version 1 (P5) pauses the run, raises the preset to Cinematic with four scene samples and depth of field, lets temporal history settle on the still camera, then captures. Version 2, after the slice, is a Direct3D 12 path tracer over RaySynapse's DXR hierarchy.

## Sound and haptics

RaySynapse has no audio dependency, so sound is game code. The mix, Doppler, ducking and the score scheduler are shared C++ in `src/audio/`, and each build adds a thin playback backend, the split RaySynapse's own fire example uses ([Mix the fire](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/examples/last-coal/audio/README.md)).

|  | Windows player | Browser player |
| --- | --- | --- |
| Playback | XAudio2 source voices | Web Audio `AudioBufferSourceNode`s |
| Decoding | Media Foundation, once at load | `decodeAudioData`, once at load |
| Positioned sources | Microsoft Spatial Sound dynamic objects when a spatial format is on; otherwise stereo panning in XAudio2 | `PannerNode` with `panningModel: 'HRTF'` |
| Doppler | `SetFrequencyRatio` on XAudio2 voices; shared code resamples the audio it feeds to spatial objects | `playbackRate`, ramped with `setTargetAtTime` |
| Score clock | Each voice's `SamplesPlayed`, with the next bar's buffer queued ahead | `AudioContext.currentTime` with a look-ahead timer |
| Rumble | XInput (`XInputSetState`) | `vibrationActuator.playEffect('dual-rumble', …)` |

**Spatial audio.** Hazards, her voice and his footsteps are positioned; beds and crowds stay stereo. In the browser, `PannerNode` with `panningModel: 'HRTF'` convolves each source with impulse responses measured on human subjects; the default, `equalpower`, is cheaper ([MDN](https://developer.mozilla.org/docs/Web/API/PannerNode/panningModel)). On Windows, when the player has turned on a spatial format such as Windows Sonic for Headphones, positioned sources become dynamic objects of a Spatial Sound stream: the game feeds each object's buffer every audio frame and sets its position, and Windows renders it. With no spatial format on, `ISpatialAudioClient::GetMaxDynamicObjectCount` returns 0, and the same sources pan in stereo through XAudio2 ([Microsoft](https://learn.microsoft.com/windows/win32/coreaudio/spatial-sound)).

**Doppler.** Web Audio no longer has a Doppler effect: the W3C Audio group removed it because it never handled smooth changes of position and velocity ([blink-dev](https://groups.google.com/a/chromium.org/g/blink-dev/c/-1SI1GoHYO8)). Shared code computes the classical shift once for both builds and each backend applies it as a frequency ratio that glides rather than steps:

```text
f' = f × (c + v_l) / (c − v_s)
v_l: listener speed toward the source   v_s: source speed toward the listener   c ≈ 343 m/s in air at 20 °C
```

In orbit there is no air, so there is no Doppler, and sound reaches him only through suit and hull: muffled, low-passed and close.

**Adaptive score.** The pitch's arc stays: accordion in Paris, percussion through the temple and desert, synthwave in Tokyo and Miami, a zero-G choir in orbit. "Tribal percussion" becomes named instruments, such as frame drums and low brass in the temple and desert-blues guitar with hand drums in the Sahara.

- **Tempo follows the Chaos Meter** by switching, on the next bar line, between stems recorded at fixed tempo tiers, never by time-stretching a mix.
- **Scheduling** runs on each build's audio clock, so a frame hitch never moves a downbeat. In the browser a 25 ms timer schedules everything due in the next 100 ms, the starting values in [A tale of two clocks](https://web.dev/articles/audio-scheduling). On Windows each stem plays through a source voice whose queue already holds the next bar, so a switch is simply the next buffer submitted.
- **Loops** play from sample-exact points in `audio/score/manifest.json` (`LoopBegin` and `LoopLength` on XAudio2 buffers, `loopStart` and `loopEnd` on Web Audio sources), because lossy encoders pad the start and end of a file.
- **Morphs** crossfade instrumentation across the seam on a bar line.

**Mix.** Her voice ducks the score and impacts duck ambience. Effects, voice and music each have a volume control.

**Haptics.** `src/audio/haptics.cpp` blends tension and impacts into one effect per update: tension on the low-frequency motors, impacts on the high-frequency ones. On Windows, `XInputSetState` takes `wLeftMotorSpeed` for the low-frequency motor and `wRightMotorSpeed` for the high-frequency one, each from 0 to 65,535 ([Microsoft](https://learn.microsoft.com/en-us/windows/win32/api/xinput/ns-xinput-xinput_vibration)). In the browser, `playEffect('dual-rumble', …)` takes `strongMagnitude` for the low-frequency motors and `weakMagnitude` for the high-frequency ones, and a new call overrides the one playing ([MDN](https://developer.mozilla.org/en-US/docs/Web/API/GamepadHapticActuator/playEffect)). Chrome, Edge and desktop Safari from 16.4 support it; Firefox and Safari on iOS do not ([caniuse](https://caniuse.com/mdn-api_gamepadhapticactuator_playeffect)).

## Performance and testing

Performance is measured on real GPUs, and correctness is checked in CI without one. Targets are frame times on reference machines the owner names in `docs/perf/machines.md`, never content limits. RaySynapse's own gate is the template: each trial holds GPU p95 at or under 16.67 ms and p99 under 20 ms, with CPU submission p95 at or under 4 ms ([qualification](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/qualification.md)).

**Measure.**

- Timing builds (`-DHMH_GPU_TIMING=ON`) add per-pass GPU timestamps: RaySynapse's benchmark queries on Direct3D 12, and WebGPU's optional `timestamp-query` feature in the browser, as Night Shift's measurement tools use them ([measure](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/examples/game/measure/README.md)). The overlay splits hair simulation, hair drawing, skin scattering, the light and scene passes, the resolve and the finish.
- Each stage has a fixed-seed autoplay run (`pnpm perf --stage <n> --build windows` or `--build web`) that logs frame-time percentiles (p50, p95, p99) and long frames per minute to `docs/perf/<date>.md`. A long frame is one over twice the run's median.
- The probe solver logs each solve's time, and every solve that missed its chunk, into the same perf log.
- Perf runs refuse a software adapter: RaySynapse's Direct3D 12 device already skips them, and the browser checks `adapter.info.isFallbackAdapter`, as Chromium's own WebGPU perf tests do ([Chromium](https://chromium.googlesource.com/chromium/src/+/b8e3efc5a6567a236256fc1eeaa5529e108d417e)).

**Determinism.** A seeded run must replay identically on both builds, so simulation code avoids anything the two compilers may evaluate differently. Floating-point contraction stays off: MSVC generates none under its default `/fp:precise` since Visual Studio 2022 unless `/fp:contract` is added ([Microsoft](https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior)), and the Emscripten build passes `-ffp-contract=off`. Replay paths call no `std` transcendental functions, because the C standard leaves their accuracy to the implementation ([GCC manual](https://gcc.gnu.org/onlinedocs/gcc/c-implementation-defined-behavior/floating-point.html)); the few they need come from `src/core/math.hpp`, written in basic arithmetic.

| Test | Runs on | Checks |
| --- | --- | --- |
| Unit and simulation | CTest in CI: natively on Linux and Windows, and under Node for the WebAssembly build | Fixed-step determinism, tether solver, spawner seeds, Chaos Meter, Doppler math; one seeded route hashed on every build and compared |
| Light transport | CTest in CI | A closed box of albedo ρ whose walls emit radiance L\_e reaches E = π L\_e (1 − ρ^(b+1)) / (1 − ρ) in every direction after b bounces; an empty scene under a uniform sky of radiance L gives E = π L; deringing leaves no negative irradiance; two solves in one build are bit-identical; the baked grid and a browser solve agree within a tolerance |
| Fork patches | The fork's CI and the game's CI | Each patch's own tests; RaySynapse's existing CPU tests still pass |
| Smoke, web build | Headless Chromium on SwiftShader in CI, driven by Playwright, with the flags Emscripten's CI uses (`--enable-unsafe-webgpu --use-webgpu-adapter=swiftshader --enable-features=Vulkan`) ([Emscripten](https://chromium.googlesource.com/external/github.com/emscripten-core/emscripten/+/refs/heads/webgpu_testing%5E%21/)) | Boot, a 30-second autoplay, no console errors, screenshots; the fallback adapter is allowed only in this test mode |
| Smoke, Windows build | The owner's GPU machine, or a self-hosted runner with a GPU | The same autoplay; hosted runners have no GPU, and RaySynapse refuses software adapters |
| Visual regression | The owner's GPU machine | Fixed seed and camera path, each build against its own baseline within a tolerance; RaySynapse claims no visual parity between its two APIs |
| Hair | The owner's GPU machine | Strand length holds through a jump, slide and yank sequence; no strand inside the body |
| Comfort | Frame capture | Flashes per second within WCAG 2.3.1 in lightning and plasma; the reduced-motion preset zeroes every camera effect |

## Technical decisions

Changing one needs an ADR in `docs/decisions/`.

| # | Area | Decision | Why |
| --- | --- | --- | --- |
| D1 | Engine | RaySynapse through the fork `creditunionfruitfly/raysynapse`, branch `holdmyhand`, cut at `059f0b5` and pinned as the submodule `extern/raysynapse`; rebased only on purpose | The owner's choice; a pinned fork keeps a fast-moving alpha from changing under the game |
| D2 | Builds | Direct3D 12 on Windows x64 and WebGPU through Emscripten; no WebGL and no other native API | RaySynapse's two device backends |
| D3 | Toolchain | C++23; MSVC from Visual Studio 2022 and Emscripten 7.0.5; CMake 3.28 or later with presets, Ninja, Slang 2026.24; Node 24 and pnpm 12.29.0 for tools; Blender for character exports | RaySynapse's toolchain, unchanged, so fork patches build the same way upstream |
| D4 | Engine changes | Only as generic fork patches with tests on both backends, logged in `docs/engine/patches.md` and offered upstream | RaySynapse's own boundary rule, and a clean path to rebase |
| D5 | Loop | Fixed 60 Hz simulation with interpolation; four XPBD sub-steps for the tether; contraction off and no `std` transcendental functions in replay paths | Runs replay exactly on both builds |
| D6 | Tether | XPBD distance constraint between the wrists; its force estimate is the tension signal | Compliance independent of iteration count, plus a force to drive effects |
| D7 | Face and rig | 52 ARKit shapes plus 15 visemes on the head mesh only, names exact; RaySynapse rigs; CPU skinning until the GPU morph patch measures faster | Capture data drives her without a remap; RaySynapse's GPU skinning refuses morphs |
| D8 | Skin and eyes | Separable subsurface scattering as an extension pass; skin-profile and eye programs through the host shading patch | RaySynapse ships neither |
| D9 | Hair | Dynamic Follow-The-Leader guides in Slang compute on both builds, interpolated strands, Marschner shading with dual scattering and deep opacity maps; cards on CPU springs for the Performance preset | The research document's hair section; RaySynapse keeps hair on hold |
| D10 | Light | Traced probe grids (L2, path-traced on the CPU, baked per chunk and re-solved live) as the only indirect diffuse; RaySynapse's photometric direct light; the environment atlas and DXR rough reflections for specular | Neither build can path-trace this game every frame, and Tuxedo Cafe ships the technique |
| D11 | Stage changes | Chunked track on RaySynapse grid positions, a projected bend, an opaque world-space dissolve, everything resident before the morph | One continuous shot without hitches |
| D12 | Assets | RaySynapse packs (`.pack`), rigs (`.rig`), BC7 textures and a groom (`.hair.bin`) | Both players read the same source files. Touch adapters without native BC7 use the web host’s RGBA8 decode. |
| D13 | Audio | Shared C++ mix; XAudio2 with Spatial Sound objects on Windows, Web Audio with HRTF in the browser; Doppler by hand; tempo-tier stems on each audio clock | RaySynapse has no audio; each platform's own APIs |
| D14 | Comfort | Every camera effect has a control to zero, a reduced-motion preset and a flash limiter | XAG 117 and WCAG 2.3.1 |
| D15 | Hosting | The web build on GitHub Pages at `/holdmyhand/` with a playtest texture tier; the Windows player and full-resolution packs as release assets | Pages caps a site at 1 GB; release assets have no bandwidth limit |
| D16 | Likeness | Consent and a release ID for any real face; otherwise synthetic | Rights and respect |
| D17 | Planning | Five phases with seven checkpoints, reviewed on both builds | Owner direction to complete Her before tuning the hand-hold and advance on evidence |

## Architecture

```mermaid
flowchart LR
  IN["Input<br/>keyboard, mouse, touch, XInput, Gamepad API"] --> SIM["Simulation, fixed 60 Hz<br/>run, hazards, Chaos Meter, score"]
  SIM --> RIG["Rig<br/>XPBD tether, reach IK, camera"]
  RIG --> CHAR["Her<br/>reactions, morphs, spring bones, skinning"]
  RIG --> HAIR["Hair compute<br/>FTL guides, SDF collision"]
  CHAR --> RS["RaySynapse Pipeline, Direct3D 12 or WebGPU<br/>shadows, scene pass, extension passes, resolve, finish"]
  HAIR --> RS
  WORLD["World<br/>grid positions, chunks, bend, dissolve, streaming"] --> RS
  WORLD -->|"surfaces, light rigs"| GI["Probe solver<br/>worker thread or Web Worker"]
  GI -->|"L2 grids"| RS
  SIM -->|"events"| UI["UI<br/>HUD, menus, comfort, photo mode"]
  UI -->|"HUD layer"| RS
  SIM -->|"events"| AU["Audio<br/>shared mix, XAudio2 or Web Audio, haptics"]
  RIG -->|"tension"| AU
  DATA[("Data and packs<br/>JSON, .pack, .rig, .hair.bin, stems")] --> SIM
  DATA --> WORLD
  DATA --> AU
```

- Simulation, the tether and the spawner are plain C++ with no device dependency, tested by scripted input in CTest on every build.
- Hair and screen effects never feed back into simulation, so runs replay exactly on any GPU.
- The probe solver takes surfaces and light rigs and returns coefficient buffers; it never reads simulation state.
- Platform code lives only in `src/platform/win32/` and `src/platform/web/`; everything else compiles unchanged for both builds.
- UI and audio react to events (`hazard:spawn`, `hazard:near-miss`, `hazard:hit`, `chaos:level`, `tether:tension`, `stage:morph-start`, `stage:resident`, `run:end`).

## Repository layout

```text
holdmyhand/
├── README.md               # this spec
├── AGENTS.md               # agent roles and rules
├── CREDITS.md              # credits for any CC BY material
├── NOTICES.md              # third-party notices, RaySynapse's MIT notice included
├── CMakeLists.txt
├── CMakePresets.json       # windows, web and cpu presets
├── package.json            # pnpm tools: checks, asset steps, smoke tests
├── pnpm-lock.yaml
├── .gitmodules             # extern/raysynapse, the fork's holdmyhand branch
├── .gitattributes          # Git LFS routes for binaries
├── extern/
│   └── raysynapse/         # the fork, pinned by the submodule commit
├── docs/
│   ├── research.md         # the research document, mirrored
│   ├── images/             # figures for research.md
│   ├── kickstart-day1.md   # the P1 kickstart prompt
│   ├── engine/patches.md   # every fork patch: purpose, tests, upstream status
│   ├── reference/pitch.md  # the owner's pitch, added by the owner in P1
│   ├── references/         # one dossier per stage, plus _template.md
│   ├── sprints/            # D1.md to D7.md, written by the Master
│   ├── decisions/          # ADRs
│   ├── perf/               # reference machines and perf logs
│   └── tasks/              # task files
├── src/
│   ├── core/               # loop, clock, seeded RNG, events, presets, capability report, replay-safe math
│   ├── platform/
│   │   ├── win32/          # window, raw input, XInput, XAudio2 and Spatial Sound, file access, main
│   │   └── web/            # canvas, Gamepad API, Web Audio bridge, fetch, the page and its glue, the solver worker
│   ├── input/              # actions and rebinding
│   ├── run/                # run controller, hazards, spawner, Chaos Meter, score
│   ├── rig/                # XPBD tether, IK, camera rig, comfort filters
│   ├── character/          # her runtime: reactions, morph driver, eyes, spring bones, actor uploads
│   ├── hair/               # strand solver host, strand pass, cards fallback
│   ├── world/              # stages, chunks, bend and dissolve inputs, streaming
│   ├── render/             # Pipeline set-up, presets, extension passes, probe grids (gi/), finish, photo mode
│   ├── audio/              # mixer, spatial, Doppler, score scheduler, haptics
│   ├── ui/                 # HUD, menus, comfort settings
│   └── save/
├── shaders/                # the game's Slang: strands, deep opacity maps, skin scattering, skin and eye programs
├── data/                   # run, chaos, tether, hair, comfort, gi, presets, stages, hazards, input, strings, flags
├── art/
│   ├── concepts/           # her reference sheet, stage key frames
│   ├── character/          # head, body, outfit, rig, groom, textures, .blend
│   └── stages/             # one folder per stage: .blend, textures, references
├── audio/
│   ├── score/              # tempo-tier stems and manifest.json
│   ├── sfx/
│   └── voice/              # her lines and visemes.json
├── assets/                 # built packs, rigs, grooms and stems (Git LFS)
├── tools/                  # pnpm checks, the rig and pack steps, the bake tool, provenance
├── tests/                  # unit/, sim/, gi/, smoke/, visual/
└── .github/
    ├── workflows/          # ci.yml, pages.yml, release.yml
    ├── scripts/            # assemble-site.mjs, gen-pr-template.mjs
    ├── ISSUE_TEMPLATE/     # playtest.yml
    └── pull_request_template.md   # generated from AGENTS.md
```

## Getting started

P1 introduced these commands. The P3 tools now operate on the compiled character, Paris and audio files. Install Git LFS first and fetch only the paths you work on. Blender is needed for authoring and exports. Code builds consume the compiled assets.

```bash
GIT_LFS_SKIP_SMUDGE=1 git clone --recurse-submodules https://github.com/creditunionfruitfly/holdmyhand.git
cd holdmyhand
git config lfs.fetchinclude "assets/**"                 # artists add the art/ paths they edit
git lfs pull
pnpm install --frozen-lockfile                          # the game's tools
pnpm --dir extern/raysynapse install --frozen-lockfile  # RaySynapse's pack and rig compilers

# Windows: a Visual Studio 2022 x64 developer shell, with Ninja and slangc 2026.24 on PATH
cmake --preset windows
cmake --build --preset windows
ctest --preset windows
out/windows/holdmyhand.exe                              # the Direct3D 12 player
out/windows/holdmyhand.exe --scene journey              # Paris into the Cursed Temple
out/windows/holdmyhand.exe --scene sahara               # three stages
out/windows/holdmyhand.exe --scene tokyo                # four stages
out/windows/holdmyhand.exe --scene miami                # five stages
out/windows/holdmyhand.exe --scene australia            # six stages
out/windows/holdmyhand.exe --scene neva                 # seven stages
out/windows/holdmyhand.exe --scene polar                # eight stages
out/windows/holdmyhand.exe --scene finale               # all ten starts and the dive home
out/windows/holdmyhand.exe --scene finale --practice    # resume the last failed stage, if any

# Browser: Emscripten 7.0.5 active (emsdk_env), with slangc on PATH
cmake --preset web
cmake --build --preset web
ctest --preset web                                      # unit and simulation tests under Node
pnpm serve                                              # http://localhost:8080/holdmyhand/, as Pages serves it

# Local review on macOS, after building the web preset
pnpm exec playwright install chromium --no-shell
pnpm review:mac
open out/paris-review/HoldMyHand.app

# Any desktop OS: the CPU libraries, their tests and the bake tool
cmake --preset cpu && cmake --build --preset cpu && ctest --preset cpu

pnpm check                  # data, provenance, patch log, links, PR template
pnpm character:check        # 67 shape names, skeleton, seam, textures, groom, likeness release IDs
pnpm hair:check             # groom file: guides, lengths, roots, weights
pnpm stages:check           # stage exports: collision, hazards, grids, dossiers, licenses
pnpm bake --stage 1         # each chunk's probe grid, traced by the native bake tool, into the stage pack
pnpm audio:check            # stems, loop points, loudness, sidecars
pnpm assets --tier playtest # verify player files and write out/assets/playtest.json
pnpm assets --tier full     # also assemble out/assets/stage-1-full.pack
pnpm smoke                  # headless Chromium on SwiftShader against the web build
pnpm smoke:live             # the same smoke test against the live site
pnpm smoke:mobile           # touch on hardware Chromium through the first earned start
pnpm smoke:mobile --full --audio  # all 114 obstacles, the landing and the next lap
pnpm smoke:mobile --live    # check the public, earned-start URL on a hardware GPU
pnpm smoke --build windows  # on the owner's GPU machine: the Windows player's autoplay
pnpm perf --stage 1 --build web   # on a reference GPU machine only: frame-time percentiles
pnpm smoke:journey                 # physical WebGPU, both grips and return to Paris
pnpm smoke:sahara                  # all three stages
pnpm smoke:dial                    # Practice Sahara, including a quicksand miss
pnpm smoke:tokyo                   # all four stages under both base paths
pnpm smoke:canyon                  # Practice Tokyo, including a whisker miss
pnpm smoke:miami                   # all five stages, both grips and both base paths
pnpm smoke:breaker                 # Practice Miami, including a missed jump
pnpm smoke:australia               # six stages through Ember Creek
pnpm smoke:creek                   # Practice Australia, including a mob hit
pnpm smoke:neva                    # seven stages through White Night, both grips
pnpm smoke:pier                    # Practice White Night, including a missed ball jump
pnpm smoke:polar                   # eight stages with either hand
pnpm smoke:shelf                   # Practice Antarctica, including a missed jump
pnpm smoke:starts                  # review map, earned starts, losses and Practice
pnpm smoke:flight                  # ice to orbit, the second dive, home and another lap
pnpm smoke:return                  # lose the encore and retry only that descent
pnpm smoke:finale                  # two full Journeys through the start of lap three
pnpm smoke --build windows --scene tokyo        # Direct3D 12, both grips
pnpm smoke --build windows --scene miami        # five stages on a Windows GPU
pnpm smoke --build windows --scene australia    # six stages on a Windows GPU
pnpm smoke --build windows --scene neva         # seven stages on a Windows GPU
pnpm smoke --build windows --scene polar        # eight stages on a Windows GPU
pnpm smoke --build windows --scene finale       # both grips and all 114 obstacles
pnpm perf --stage 2 --scene journey --build web # time the first transition
pnpm perf --stage 4 --scene tokyo --build web   # time the three transitions and Tokyo
pnpm perf --stage 5 --scene miami --build web   # all four transitions and the beach
pnpm perf --stage 6 --scene australia --build web # through Ember Creek
pnpm perf --stage 7 --scene neva --build web    # include the Neva and the Asteroid
pnpm perf --stage 8 --scene polar --build web   # include the frost, cave and calving
pnpm perf --stage 10 --scene finale --build web # both dives, orbit and touchdown
pnpm bake --stage 4                # rebuild street lighting and crossing reflections
pnpm bake --stage 5                # rebuild promenade and water lighting
pnpm bake --stage 6                # rebuild inland lighting
pnpm bake --stage 7                # rebuild quay lighting and river reflections
pnpm bake --stage 8                # rebuild ice lighting, cave and inlet reflections
pnpm bake --stage 9                # rebuild the sky, Earth and Paris approach
pnpm bake --stage 10               # rebuild the airborne and orbital light field
```

**On a phone or tablet**, open the [WebGPU player](https://creditunionfruitfly.github.io/holdmyhand/) in landscape. Touch controls have been tested with Chromium emulation on a Mac. A phone still needs a working hardware WebGPU adapter. Use Wi-Fi for the first visit. The scenery and characters take about 410 MB to download before the opening frame. Audio starts loading when you choose to play with sound.

- Hold a left or right arrow to steer. Slide your thumb between the arrows to reverse direction.
- Tap **Jump** or **Slide** with your other thumb at the amber cue. In flight the same buttons become **Flare** and **Dive**.
- Tap **Ⅱ** to pause. Turn the screen upright to pause automatically. Rotate back and tap **Resume** to continue.
- Choose **Clean view** while paused to hide the menu. Tap the scene to bring the controls back.

On macOS, keep **HoldMyHand.app** beside **Runtime**. Open it or run `pnpm serve` and [play The Long Way Home](http://localhost:8080/holdmyhand/?scene=finale&preload=audio). **Journey** starts on the Seine. The last gate brings you back to the same quay.

- **Start At** opens a map of ten places. Choose **Antarctica** to enter from St. Petersburg or **Skydive** to see the entire finale from the ice. The explicit loopback review opens every start. The normal address and Pages use earned starts. [Try earned starts](http://localhost:8080/holdmyhand/?scene=finale&progress=earned) to play with the release rules. Only Journey unlocks places. Later starts keep their own records.
- **Practice** appears after a loss. It plays only the last failed stage, with its lead-in. A clear removes the retry. A loss after re-entry offers **Skydive again**, even though the map ends at Space Station. Practice leaves your Personal Best alone.
- **Keep running** carries points, hearts and Chaos through the landing. Select **Don't show this again** to continue automatically after future landings. You can restore **Show the victory screen** in Settings.

Steer with A/D or the left and right arrows. Use Space to jump and S to slide. In flight the same buttons flare and dive. Use M on the menu to switch hands, Escape to pause and R to restart. Try **Use lighter renderer** for quicker input on busy machines. **Cinematic** uses the full 512 moving guides with four scene samples.

The reference studies cover [Tokyo](docs/references/tokyo.md), [Miami Beach](docs/references/miami.md), [Ember Creek](docs/references/australia.md), [White Night](docs/references/neva.md), [Blue Passage](docs/references/polar.md), [Skydive](docs/references/sky.md) and the [Space Station](docs/references/station.md). See the [Phase 4 plan](docs/sprints/P4-The-Long-Way-Home.md) for the choreography, music and acceptance checks.

The `web` preset points `CMAKE_TOOLCHAIN_FILE` at Emscripten's from `EMSDK`. The `cpu` preset builds what RaySynapse supports on Linux and macOS (its CPU libraries and tests) plus the game's simulation, the probe tracer and the bake tool.

**Owner set-up (once).**

- Create `creditunionfruitfly/holdmyhand` (public, empty). If you choose another name, say so before P1: the scaffold writes it into the presets, the workflows and the save keys.
- Fork `georgevibing/raysynapse` to `creditunionfruitfly/raysynapse` (public). The Master creates the `holdmyhand` branch at `059f0b5` in P1.
- In `holdmyhand`, Settings → Pages → Source: GitHub Actions; limit the `github-pages` environment to `main`; give Codex access to both repositories; after CI's first run, require the `ci` checks on `main`.
- Add your original pitch as `docs/reference/pitch.md`.
- Before P1, name the reference machines in `docs/perf/machines.md`: at least one Windows PC with a Direct3D 12 GPU for the Windows smoke test, and the machines whose frame times count.
- The owner supplied the synthetic sheet before P3. If a real model's photos ever inform a replacement, keep photos and releases outside the repository and give the Character TD only the release ID.

## Playtest builds and CI/CD

The pipeline ships in P1 with the rest of the repository. Every merge to `main` deploys the web build to <https://creditunionfruitfly.github.io/holdmyhand/>, and each phase gate freezes a snapshot beside it and attaches the Windows player to its release.

| Path or asset | Serves | Updated by |
| --- | --- | --- |
| `/holdmyhand/` | The latest `main` | Every merge |
| `/holdmyhand/m<n>/` | Phase gate *n*, frozen | Its newest `v0.<n>.x` tag |
| `/holdmyhand/builds.json` | Every live build, with commit and build time | Every deploy |
| `version.json` beside each build | That build's commit, ref and build time | Every deploy |
| `holdmyhand-windows-v0.<n>.<p>.zip` on the release | The Windows player with its shaders and the playtest packs | Each `v0.<n>.<p>` tag |
| `stage-<n>-full.pack` on the release | Full-resolution stage packs for the Windows player | Each `v0.<n>.<p>` tag |

**Workflows.** Each action is pinned to the full commit SHA of its latest release, with the version in a comment, and each job declares the narrowest permissions it needs. Downloaded tools (`slangc` 2026.24 for Linux and Windows, Blender where a job needs it) are pinned by SHA-256, and emsdk is installed at 7.0.5, as RaySynapse's own Pages workflow does.

| Workflow | Runs on | Does |
| --- | --- | --- |
| `ci.yml` | Every pull request | Three jobs. `cpu` (Ubuntu): the `cpu` preset, CTest and `pnpm check`. `windows` (Windows): MSVC and Ninja, the `windows` preset and CTest; the player is built, not run. `web` (Ubuntu): the `web` preset, CTest under Node, then the SwiftShader smoke test with the build served under a decoy path, `/holdmyhand/base-check/`, so any absolute URL fails |
| `pages.yml` | Every push to `main`; a manual run with an optional `ref` input; the completion of `release.yml` (a `workflow_run` trigger) | The `web` preset build and its smoke test; the live snapshots' `site-m<n>.zip` from their releases; `.github/scripts/assemble-site.mjs` writes `_site/` with every `version.json` and `builds.json`; `upload-pages-artifact`, then `deploy-pages`; the smoke test again against the live URL |
| `release.yml` | A `v0.<n>.<p>` tag | The web build for `/holdmyhand/m<n>/`, zipped as `site-m<n>.zip`; the Windows player zipped; full-resolution packs; all attached to the tag's release |

The deploy job runs in the `github-pages` environment with at least `pages: write` and `id-token: write`, as GitHub's guide to custom Pages workflows requires ([GitHub Docs](https://docs.github.com/en/pages/getting-started-with-github-pages/using-custom-workflows-with-github-pages)), and a `pages` concurrency group keeps deployments from overlapping. On a failed deploy or live smoke test, the Master redeploys the last good commit (`gh workflow run pages.yml --ref main -f ref=<sha>`), then fixes forward.

**The Windows smoke test.** Hosted runners have no GPU, and RaySynapse's Direct3D 12 device skips software adapters, so CI builds the Windows player without running it. GitHub recommends self-hosted runners only for private repositories, because a pull request from a fork can run code on them ([GitHub Docs](https://docs.github.com/en/actions/how-tos/manage-runners/self-hosted-runners/add-runners)). While the repository is public, the Master runs `pnpm smoke --build windows` on the owner's GPU machine at each phase review and before every tag.

**Release assets.** Each file attached to a release must be under 2 GiB, and GitHub limits neither a release's total size nor its download bandwidth ([GitHub Docs](https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases)). The Windows player and full-resolution packs ship there, one asset per stage pack.

**Git LFS.** `.gitattributes` routes binaries (`.pack`, `.rig`, `.hair.bin`, `.png`, `.jpg`, `.exr`, `.blend`, `.wav`, `.m4a`) to Git LFS. GitHub Free includes 10 GiB of LFS bandwidth a month, downloads by Actions count against the repository owner's bandwidth, and without a payment method, going over disables Git LFS until the next month ([GitHub Docs](https://docs.github.com/en/billing/concepts/product-billing/git-lfs)). Workflows therefore fetch only `assets/**` (`git lfs pull --include`), never the `art/` and `audio/` sources, and restore `.git/lfs` from `actions/cache` first, so each object downloads once.

**Player files.** Author the [character](tools/character/README.md), [Paris](tools/stages/README.md), [light field](tools/bake/README.md) and [sound](tools/audio/README.md) offline. Check in compiled LFS files and their provenance. Both players use only paths in `data/distribution.json`. After reviewing a new export, run `pnpm assets --tier full --record` and inspect the digest changes before running `pnpm check`. Packaging rejects a missing, stale or unresolved file. To inspect native textures on Windows, save a copy of the extracted player’s `assets/stages/paris.pack` and replace that file with the release’s `stage-1-full.pack`.

**Pages limits.** Published sites may be no larger than 1 GB, deployments time out after 10 minutes, and bandwidth has a soft limit of 100 GB a month ([GitHub Docs](https://docs.github.com/en/pages/getting-started-with-github-pages/github-pages-limits)). Pages builds use `pnpm assets --tier playtest`; full-resolution packs come from `--tier full` and go to release assets. The slice keeps two snapshots: `/m0/` at the end of P1 and `/m1/` (`v0.1.0`) at the end of P5.

**Pages-safe code.**

- The page and the WebAssembly side resolve every URL relative to the page, so one build runs at `/holdmyhand/`, `/holdmyhand/m<n>/` and the decoy path.
- State lives in query parameters (`?preset=`, `?flags=`, `?gpu-timing`, `?scene=`, `?seed=`); the Windows player takes the same names as command-line options. There are no client-side routes, because Pages serves files and has no rewrite rules.
- Every project site on `creditunionfruitfly.github.io` shares one origin, so browser saves use keys under `holdmyhand-<channel>` (`main`, `m0`, `m1` or `local`), with versioned migrations.
- Pages doesn't support custom response headers, so the game can't rely on cross-origin isolation, `SharedArrayBuffer` or WebAssembly threads; the probe solver's Web Worker and the cooperative asset stream exist for that reason.
- Unfinished work sits behind flags in `data/flags.json`, off by default and on with `?flags=`.

**Repository checks.** `pnpm check` also runs three guards:

- `tools/provenance/check.mjs`: every file under `art/`, `audio/` and `assets/` has a `.prov.yaml` sidecar with `source`, `tool`, `date`, `license` and `author_role`, plus `likeness_release` when `derived_from_photos` is true. Licenses come from an allowlist: `original`, `CC0-1.0`, `CC-BY-4.0`, `MIT`, `Apache-2.0`, `OFL-1.1` and `owner-licensed`.
- `tools/engine/check-patches.mjs`: every commit on the fork's branch after `059f0b5` that the submodule pins has an entry in `docs/engine/patches.md`.
- `.github/scripts/gen-pr-template.mjs --check`: the pull request template is generated from AGENTS.md's roles and definition of done, so its sign-off lines always match path ownership.

**Feedback.** The pause menu's Report link opens a new issue from the `playtest` issue form in the browser, with the build's commit from `version.json` in the title.

<a id="phases-and-the-seven-day-sprint"></a>

## Phases and review gates

The five phases keep their original IDs. The seven D labels identify review checkpoints and existing task files. They carry no time limit. Start the next phase as soon as both builds pass. Keep working on a failed check until the evidence is convincing.

| Phase | Checkpoint | Goal | Gate |
| --- | --- | --- | --- |
| P1 Foundation | D1 | A new repository on the RaySynapse fork: both players, toolchain, CI and Pages, loop, first-person camera | `/holdmyhand/` live and the Windows player booting; `v0.0.0` freezes `/m0/` |
| P3 Her | D2–D3 | Full-body movement, reactions, both hands, skin, eyes, outfit and hair | Approve the complete animated character and both sides of the grip in close-up on both builds |
| P2 The hand-hold | D4 | Photo-referenced eye camera, XPBD tether, IK, tension, hazards, Chaos Meter and comfort | A continuous Paris run with a convincing pull, a readable landmark and stable finger contact on both builds |
| P4 The world | D5–D6 | Morphing, streaming and probe grids; Paris and the temple final; Stages 3–10 as lit blockouts; the finale; sound | A Journey run from Paris to the jump home with no long frame at a morph |
| P5 Refinement | D7 | Measure, tune presets, hunt hitches, audit comfort and flashes, photo mode version 1 | `v0.1.0` freezes `/m1/` and ships the Windows player |

P3 precedes P2 so the camera and tether fit the approved moving bodies. Block out motion with scripted cues in P3 and replace them with live input and measured reach in P2.

The Master writes each checkpoint in `docs/sprints/D<n>.md`, assigns tasks with acceptance commands and records both player reviews there. Keep partial implementations behind flags and carry open items forward by name.

<a id="day-1-foundation"></a>

### P1 Foundation

**Goal:** a new repository on the RaySynapse fork is live: the web build on Pages and the Windows player from CI, each running a first-person camera down a gray-box track.

- **Master (lands first; every other role branches from it):** the `holdmyhand` branch on the fork at `059f0b5` and the `extern/raysynapse` submodule; `CMakeLists.txt` and `CMakePresets.json` with the three presets; `package.json` with the scripts in [Getting started](#getting-started); `.gitattributes`; `NOTICES.md` with RaySynapse's MIT notice; the folder layout with data seeds; the three workflows, `assemble-site.mjs`, the PR template generator, the provenance and patch-log checks and the playtest issue form. Then ADR 0001 (RaySynapse through a pinned fork), `docs/sprints/D1.md` and, at the phase review, the `v0.0.0` tag.
- **Engine Engineer:** the two hosts. `src/platform/win32/`: window and message loop, keyboard and mouse input, XInput polling, the swap chain through `Config::window`, the high-performance adapter. `src/platform/web/`: the page that requests the adapter and device and installs `Module.preinitializedWebGPUDevice` before the runtime starts, the canvas, the Gamepad API, fetch, and the explanation page when WebGPU or `texture-compression-bc` is missing. The capability report (adapter, `tracing()`, features, `isFallbackAdapter`); `docs/engine/patches.md`; ADR 0002 (builds and hosts).
- **Rendering Engineer:** the Pipeline set-up above on both builds; `data/presets.json` with the four presets; the start-up benchmark that picks one; the debug overlay on the HUD, with pass times in timing builds; ADR 0003 (presets).
- **Gameplay Engineer:** the fixed 60 Hz loop: an accumulator, frame time clamped to 0.25 s and render interpolation, as in [Fix Your Timestep!](https://gafferongames.com/post/fix_your_timestep/); an sfc32 seeded RNG and a typed event bus; `src/core/math.hpp`; input actions with rebinding over the platform devices; a camera on a stand-in eye moving down a flat track; a stand-in arm and a capsule 1.3 m ahead on a rigid link; a CTest proving two runs with one seed match step for step, with the route hash compared across the three presets.
- **Character TD:** `art/character/rig/skeleton.json` v0; the 67-name list in `tools/character/names.mjs`; `character:check` for names and skeleton; a test rig through RaySynapse's rig compiler, loaded by both players.
- **Environment Artist:** stage export conventions (glTF from Blender, then RaySynapse's pack compiler); the Paris dossier from `docs/references/_template.md`; the Paris gray-box chunk kit as packs.
- **Audio Designer:** the stem manifest schema with loop points; `audio:check`; the first sound through both backends, a positioned footstep (HRTF in the browser, stereo panning on Windows).

**Exit check:** a clean clone builds all three presets and passes CTest and `pnpm check`; the web smoke test passes on the live site; `pnpm smoke --build windows` passes on the owner's GPU machine; the camera runs gray-box Paris with the stand-in link on both builds; `v0.0.0` freezes `/m0/`.

### P3 Her in motion

Prove the anatomy with the complete, clothed character, both articulated hands and his first-person forearm. Play the motion on the P1 track using scripted cues before connecting player input.

- **Character TD** builds the approved head and full body on the shared skeleton, the outfit and spring bones, eyes, mouth, 67 shapes, and both sides of the grip. Author the full movement and recovery sequence in the [performance review](docs/reference/her-and-the-handhold.md). Run the rig compiler and replace the character check stub.
- **Engine Engineer** lands deformation ranges and pass hooks first. Test both backends, record each generic patch and update the pin.
- **Gameplay Engineer** drives the rig from a fixed-step sequence of run, dodge, jump, slide and pull cues. Use the actual foot plants, explicit elbow poles, head turn, eye lead, blinks and facial curves. Record the two rigs’ reach. Scripted cues stay in the review scene.
- **Rendering Engineer** sets up three lighting conditions for character review, full-body playback and a close camera on both hands. Start the probe tracer core and light-transport tests independently.
- **Audio Designer** aligns placeholder voice lines to the 15 viseme curves and supplies cadence markers for contact playback.
- **Environment Artist** prepares the Cursed Temple dossier and blockout and keeps the Paris kit available for the running pass.
- **Master** reviews the turnarounds and full-speed playback against the private synthetic sheet. Record mismatches by pose and view.

**Exit check** — Play the whole sequence on both builds. Inspect foot plants, shoulders, neck, wrists and finger contact from outside the rig and from his eye. Run `pnpm character:check` and inspect its rig report. Missing geometry or substitute animations keep P3 open.

### P3 Her in final light

Finish the face, skin, eyes, outfit, hands and moving groom on the same animated rig. Approve the character before tuning the first-person camera.

- **Character TD** tunes the four expressions, finger and wrist correctives, nails, seams and cuffs. Export the groom at the measured lengths in [Strand hair](#strand-hair). Render the chosen melanin pair in Cycles and replace the hair check stub.
- **Engine Engineer** lands the host shading programs and material-ID target. Measure CPU and flagged GPU morph skinning, document the decision in an ADR, log the patches and test both backends.
- **Rendering Engineer** implements skin scattering, finger transmission, eye shading, contact shadows, strand simulation and rendering through the hooks, deep opacity maps and the cards fallback. Time the passes on both builds. Verify the probe tracer with the light-transport tests.
- **Gameplay Engineer** feeds motion and stage wind into the hair inputs and drives all four look-backs from recorded context and tension cues. Replay both handedness settings.
- **Environment Artist** finishes the Paris golden-hour pass with the tower unlit, adds temple hazard blockouts and proves `pnpm bake` on gray-box Paris.
- **Audio Designer** adds wind layers, the first tempo-tier stems and synchronized voice playback.
- **Master** compares the production render with the sheet, the Cycles groom and the [grip and motion evidence](docs/reference/her-and-the-handhold.md).

**P3 exit check** — Require complete, continuous playback on both builds, all four reactions in the run, close-ups of both hands under all three lighting conditions and the measured rig report. Check hair length, collisions and GPU times at the full strand count on each reference machine. Both character checks must validate real assets. Record the skinning ADR and review decision before starting P2.

### P2 The hand-hold

Make the player feel the pull through the approved arms. Use the [photographic framing study](docs/reference/her-and-the-handhold.md#photographic-framing) to match a follower’s view in motion.

- **Gameplay Engineer** implements free lateral movement, buffered jump and slide, the four-substep XPBD tether, both two-bone IK chains, live tension and reactions, hazards, near misses, hearts, Chaos Meter and score. Drive the camera from his eye bone. Offer reduced motion on first launch.
- **Character TD** transfers the tested grip and full-body transitions to live motion. Fix wrist twist, thumb opposition, finger contact and sleeve clearance in both handedness settings.
- **Rendering Engineer** tunes the camera alongside Gameplay using the measured poses and field-of-view controls. Wire shake, FOV kick, chromatic aberration, shutter and the flash limiter to the comfort settings. Recheck light transport.
- **Engine Engineer** prepares the projected-bend and clip-field patches for P4 and confirms that the grip and skin passes work on both backends.
- **Environment Artist** stages the gray-box piano, barrel and girder with telegraph timings in `data/hazards.json`. Check landmark and hazard visibility past her shoulder.
- **Audio Designer** ties footsteps to planted feet and the creak to tension, adds Doppler to hazard passes and mixes haptics on XInput and the Gamepad API.
- **Master** verifies the comfort defaults and copy. Compare the same seed and poses against the framing study on both builds.

**P2 exit check** — Survive a ten-hazard chain in Paris on both builds. Review both hands at slack, pull and full reach alongside the tension trace. The landmark and hazard cues remain legible, the four expressions read on the turn, and no shot breaks the grip. Verify every camera effect reaches zero, the flash limiter works, and rumble works in Windows and Chrome. Keep the light-transport tests green.

### P4 The world in transition

**Goal:** Paris and the Cursed Temple at final quality, joined by a seamless morph.

- **Environment Artist:** Paris and the temple to final quality; grids from `pnpm bake`; occlusion baked into the material maps; environment atlases; hazards dressed.
- **Engine Engineer:** the irradiance-grid patch; the bend and clip-field patches merged; the submodule bumped with all seven patches logged.
- **Rendering Engineer:** grid residency in `grids.cpp` (uploads, the blend across overlaps and the morph seam) and live solves on both builds; RaySynapse's diffuse return set to zero once the grids light the scene; the tone-curve decision from side-by-side frames, recorded in an ADR; stage grades; sun cascades and hero-lamp pages tuned.
- **Gameplay Engineer:** the chunk track on grid positions, the spawner, morph spans and the Journey order; streaming in the order fetch, decode, upload, resident; live solve requests as the spawner places chunks.
- **Audio Designer:** the Paris and temple stems; instrumentation crossfades on bar lines across the morph.
- **Character TD:** her skin and hair under both stages' light; wind presets per stage.
- **Master:** the Pages texture tier, full packs on release assets, and the asset-host switch.

**Exit check:** Paris to the temple in one shot with no long frame in the trace, on both builds; her face and hands take the temple's bounce light as the seam passes; the tone-curve ADR merged.

### P4 The full journey and sound

**Goal:** the whole Journey plays, from Paris to the jump home.

- **Environment Artist:** Stages 3 to 10 as lit blockouts (final layout, collision, hazards, baked grids and occlusion, stand-in materials), each with its dossier.
- **Gameplay Engineer:** stage hazards (quicksand that slows and holds, the viaduct train, the kangaroo mob, the drawbridge, crevasses, cargo crates, debris); the finale (capsule re-entry, then the jump home); Endless mode.
- **Rendering Engineer:** live re-solves for chaos events that change a chunk's light; re-entry plasma; the depth range for orbit; clouds for the skydive and weather for the sandstorm and blizzard from RaySynapse's media helpers; the flash limiter on lightning and plasma; DXR reflections checked in the enclosed stages.
- **Engine Engineer:** the Spatial Sound object path on Windows with its stereo fallback; the release packaging for the Windows player and full packs.
- **Audio Designer:** a stem set per stage; positioned key sources; Doppler for trains, boats, the Asteroid and the mob; muffled, hull-borne sound in orbit.
- **Character TD:** reactions tied to stage events; hair presets per stage, with extra sub-steps and a drag clamp for freefall at about 200 km/h.
- **Master:** the Journey playthrough review on both builds.

**Exit check:** a full Journey run with every morph clean on both builds; Endless loops; the score stays on the bar through every morph.

### P5 Refinement

**Goal:** measured, tuned and safe to share.

- **Everyone:** perf runs on the reference machines (p50, p95 and p99 per stage, per build) and preset settings chosen from them; a hitch hunt (pipeline coverage at creation, upload pacing, allocations, solves that miss their chunk); the comfort audit (every control to zero, the reduced-motion preset); the WCAG 2.3.1 flash audit; photo mode version 1; README, ADR, patch-log and perf-log updates; the legal and IP checklist, RaySynapse's notice included.
- **Engine Engineer:** each fork patch prepared as an upstream pull request for the owner to open, or a note in the patch log on why it stays on the fork.
- **Master:** the release checklist and `v0.1.0`: `/m1/` on Pages and the Windows player on the release.

**Exit check:** the checklist is complete, `/m1/` is frozen and the Windows player is attached to `v0.1.0`.

### After P5

The slice proves every system. What remains is content and depth, planned as later sprints: Stages 3 to 10 to final art, one stage per sprint; photo mode version 2, a Direct3D 12 path tracer on RaySynapse's DXR hierarchy, with a hair fiber BSDF; facial capture for her lines with ARKit data; Firefox and Safari qualified for the web build; the fork rebased onto a newer RaySynapse release; and phones and tablets, which are out of scope for the slice.

## Working with agents

[AGENTS.md](AGENTS.md) defines seven roles (**Master**, **Engine Engineer**, **Rendering Engineer**, **Gameplay Engineer**, **Character TD**, **Environment Artist** and **Audio Designer**), the boundary between the game and the fork, the daily sprint flow and the P1 bootstrap. The P1 kickstart prompt is in `docs/kickstart-day1.md`.

## References

- Research: [Hold My Hand: Chaos Run — Technical Research and Refinement](https://claude.ai/artifact/Rop2Jjia32wXLfpcBXXcRK) (mirrored in `docs/research.md`), with the RaySynapse audit and every source it used
- Engine: [RaySynapse at `059f0b5`](https://github.com/georgevibing/raysynapse/tree/059f0b58718fab3a8ef3ac75c763f11164610bba): [build and limits](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/build.md); [device guide](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/engine/device/README.md); [streaming](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/streaming.md); [loading](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/loading.md); [skinning](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/skinning.md); [roadmap](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/roadmap.md); [qualification](https://github.com/georgevibing/raysynapse/blob/059f0b58718fab3a8ef3ac75c763f11164610bba/docs/qualification.md)
- Platform: [WebGPU in major browsers (web.dev)](https://web.dev/blog/webgpu-supported-major-browsers); [/fp (Specify floating-point behavior)](https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior)
- Character and hair: [ARKit blend shapes](https://developer.apple.com/documentation/arkit/arfaceanchor/blendshapelocation); [Meta visemes](https://developers.meta.com/horizon/documentation/unity/audio-ovrlipsync-viseme-reference/); [Separable Subsurface Scattering](https://www.cg.tuwien.ac.at/research/publications/2015/Jimenez_SSS_2015); [Strand-based Hair Rendering in Frostbite](https://www.advances.realtimerendering.com/s2019/hair_presentation_final.pdf); [Fast Simulation of Inextensible Hair and Fur](https://matthias-research.github.io/pages/publications/FTLHairFur.pdf); [Principled Hair BSDF](https://www.blender.org/manual/en/render/shader_nodes/shader/hair_principled.html); [Robbins 2003](https://library.scconline.org/v054n04/49)
- Light transport: [Tuxedo Cafe ADR 0006, Ultra lighting](https://github.com/creditunionfruitfly/tuxedocafe/blob/f83dd5d5e20b8cfe44e27e7f2d0dda4113fe4979/docs/decisions/0006-ultra-cafe-lighting.md); [An Efficient Representation for Irradiance Environment Maps](https://graphics.stanford.edu/papers/envmap/); [Deringing Spherical Harmonics](https://www.activision.com/cdn/research/Deringing_Spherical_Harmonics_PPS_V2.pdf)
- Rig and comfort: [XPBD](https://matthias-research.github.io/pages/publications/XPBD.pdf); [Xbox Accessibility Guideline 117](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/117); [WCAG 2.3.1](https://www.w3.org/WAI/WCAG22/Understanding/three-flashes-or-below-threshold.html)
- Sound and haptics: [Microsoft Spatial Sound](https://learn.microsoft.com/windows/win32/coreaudio/spatial-sound); [PannerNode panningModel](https://developer.mozilla.org/docs/Web/API/PannerNode/panningModel); [A tale of two clocks](https://web.dev/articles/audio-scheduling); [XINPUT_VIBRATION](https://learn.microsoft.com/en-us/windows/win32/api/xinput/ns-xinput-xinput_vibration); [GamepadHapticActuator.playEffect()](https://developer.mozilla.org/en-US/docs/Web/API/GamepadHapticActuator/playEffect)
- Pipeline and loop: [Using custom workflows with GitHub Pages](https://docs.github.com/en/pages/getting-started-with-github-pages/using-custom-workflows-with-github-pages); [GitHub Pages limits](https://docs.github.com/en/pages/getting-started-with-github-pages/github-pages-limits); [About releases](https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases); [Adding self-hosted runners](https://docs.github.com/en/actions/how-tos/manage-runners/self-hosted-runners/add-runners); [Git LFS billing](https://docs.github.com/en/billing/concepts/product-billing/git-lfs); [Fix Your Timestep!](https://gafferongames.com/post/fix_your_timestep/)

## Legal

**Parody, not affiliation.** The game parodies the hand-holding travel-photo trend. It uses no names, hashtags or photographs of the people behind it, and recreates none of their images.

**Characters and brands.** Cartoon props carry an original brand, never ACME. The temple stage borrows an adventure-film archetype without the hero's name, hat or whip. The Tokyo kaiju is an original design. No real brand or logo appears on props, vehicles or storefronts.

**Real places.** Stages are stylized and built from public references. Daytime images of the Eiffel Tower are public domain, while its illuminations are protected and professional use of the lit tower needs SETE's authorization ([SETE](https://www.toureiffel.paris/en/business/use-image-of-eiffel-tower)), so Paris stays at golden hour with the lights off. No church, cathedral or sacred site is a destruction target. Check the final stage names and landmarks with counsel before a commercial release; this README is not legal advice.

**Her likeness.** A real person's face is used only with a signed release covering the game, its marketing and changes to the likeness; otherwise the face is synthetic. Releases stay outside the repository.

**Ratings.** Hazards are slapstick, with no blood, and her presentation is never suggestive. Aim for ESRB E10+; the final descriptors come from the rating process.

**Engine license.** RaySynapse is MIT-licensed. Its copyright and permission notice ships in `NOTICES.md`, with the Windows player and on the web build's credits page, alongside the notices RaySynapse's own `NOTICES.md` lists for the parts the players ship, such as GLM.

Licenses: code TBD, assets TBD.
