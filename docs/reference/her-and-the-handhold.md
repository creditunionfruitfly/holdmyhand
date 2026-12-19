# Her and the hand-hold

P3 answers a question the P1 capsule cannot answer. Can the two characters stay connected through every movement at their own scale, with the camera at his eyes? P2 takes the approved bodies and puts the player in control of the pull.

## P3 performance review

Use **Her** in the game. The owner's synthetic sheet is the identity reference. Keep it outside the repository. The [character data](../../data/character.json) records her specified height and approximate front-view landmarks. Compare the clothed silhouette from crown to sole, then inspect the back and profile independently. Measure joint centres, arm segments and shoulder travel on the actual rigs. Perspective, shoes and hair make pixel heights unreliable bone lengths.

The Character TD and Rendering Engineer supply the **same production rigs, skinning path and materials** in the run and review scene. Use `?scene=lookdev` and `--scene lookdev` once implemented. Show the full body only in the review views. In the run stay at his eyes and follow her shoulders, hair, extended arm and the route.

| Review | Evidence required on WebGPU and Direct3D 12 |
| --- | --- |
| Identity | Front, side, three-quarter and rear, then the face in each expression. Match the shirt collar and cuffs, trousers, belt, shoes, hairline, hair length and facial silhouette to the sheet. Inspect the neck seam through a turn. |
| Movement | One continuous, full-speed take from start through both dodges, jump and landing, slide and recovery, pull, look-back and return to stride. Repeat from the side and rear with the whole body in frame. Scrub the foot plants, weight transfer, shoulder rotation, elbow poles and sleeve contact. Reject sliding feet, snapping, stretched bones or interpenetration. |
| Acting | Play shock, panic, exhilaration and amusement with the corresponding eye lead, head turn, blinks, speech shapes and recovery. Keep the run and grip continuous through each reaction. |
| Close grip | Fill the review frame with both hands. Inspect palm and back views at slack, onset of pull, full reach and recovery for each handedness setting. Show opposed thumbs, separate curled fingers with plausible web spaces, nail beds, knuckle folds and contact shadows on both characters. Check the cuffs clear the wrist bends. |
| Materials | Hold the same poses in neutral diffuse light, low side light and backlight. Inspect pores, material roughness, fingertip transmission, nail highlights, cornea, tear line, moving hair and garment seams. Check the image in motion for flicker and ghosting. |
| Runtime | Supply the exact revision, seed, preset, adapter, clip and frame identifiers, unedited player captures and pass times. Measure each backend against its own reference. Review the Cycles groom comparison separately. |

Export a per-step trace of both shoulder, elbow, wrist and grip transforms in metres, with foot contacts and movement cues. Measure each shoulder-to-wrist distance against the sum of that rig's upper-arm and forearm lengths. Track fingertip and palm separation at corresponding contact points, accounting for the authored grip offsets. Record worst frames, including transitions. Fix the pose, torso lean or spacing if reach fails. Scaling fingers or hiding a wrist with the camera invalidates the review.

Inspect pressure at the thumb web and the alternating overlap of the fingers in [Mizuno K's clasp](https://www.pexels.com/photo/close-up-of-a-tattooed-couple-intertwined-hands-13765704/). Check the arc of the knuckles and the nail silhouettes in [Valeria Boltneva's close-up](https://www.pexels.com/photo/a-close-up-on-couple-hands-holding-10000860/). Use [Enson Renton's side light](https://www.pexels.com/photo/a-close-up-shot-of-interlocked-fingers-8200106/) to study the shadows between adjacent fingers. Keep the hand designs original and omit identifying details, jewelry and tattoos.

A still, test rig, obscured grip or placeholder head cannot pass P3. Save a failed pose with the responsible role and repeat the same playback after the correction.

## Photographic framing

These independent photos are for perspective study only. Keep photos outside the project and never sample faces, materials or textures from them. The table uses manual landmarks from [character.json](../../data/character.json). For comparison, keep the photographed height, extend the sides equally to 16:9 and measure from the top left. The percentages are observations rounded to one decimal place.

Run `node docs/reference/framing.mjs out/smoke/main-finish.png` after a smoke test. Open `out/review/framing.html` and select a composition. Click the clasp in the player frame for its offset from the reference. Load a second capture or mirror the reference to compare handedness. The tool embeds only the player frame and the landmarks. It sends no image to a service.

| Source | Grip centre in the widened frame | What to compare |
| --- | --- | --- |
| [Forest · Erik Mclean](https://www.pexels.com/photo/faceless-woman-leading-boyfriend-through-autumn-forest-4365411/) | 47.9% across, 71.5% down | His sleeve enters low and widens toward the viewer. The connected arm leads directly into her shoulder. |
| [Meadow · Jonathan Borba](https://www.pexels.com/photo/woman-holding-man-hand-and-persuades-him-to-follow-her-on-meadow-6596898/) | 48.3%, 77.9% | The reach breaks the silhouette of the back. The horizon stays readable above it. |
| [Ridge · Marius Nacu](https://www.pexels.com/photo/woman-standing-at-the-edge-of-a-cliff-while-holding-a-hand-of-a-person-10498121/) | 46.5%, 84.3% | The follower's arm enters diagonally from the opposite edge. Watch the clear gap around the near elbow. |
| [Look-back · Raul Albright](https://www.pexels.com/photo/a-point-of-view-of-a-person-holding-hands-with-a-woman-13769570/) | 51.7%, 82.8% | The turn brings her eyes over the near shoulder while the hands remain joined low in the frame. |

For a source of width `w` and height `h`, a landmark `(x,y)` maps to `(0.5 + (x - w/2) / (h × aspect), y/h)`. This preserves the scale of the original subject. It cannot recover a lens or subject distance. Use these examples to compare composition rather than clamping hands to a screen coordinate.

## P2 camera review

1. Mount the camera at his eye bone. Start with the documented default vertical FOV, with optional motion turned off. Fit body spacing and shoulder rotation to measured reach before adding motion. Preserve the continuous shot.
2. Use the [camera controls](../../README.md#the-hand-hold-rig-and-camera) at both FOV limits and default, for each handedness. Compare the grip, arm diagonal, headroom and landmark against the study, with and without reduced motion. Mirror the pose and elbow poles while keeping the scene and text correctly oriented.
3. Replay the same poses in gray-box Paris and through a hazard chain. Check her shoulder frames the landmark, her hair clears the grip, both hands stay inside the near plane's visible range and the next hazard reads through a turn. Preserve the focus on her face when she looks back.
4. Record both builds' captures, camera transforms, measured grip coordinates, tension and the worst instance of occlusion. Revisit the rig if a natural shot requires impossible reach. Check the reduced-motion trace has no shake, roll, bob or FOV kick.
