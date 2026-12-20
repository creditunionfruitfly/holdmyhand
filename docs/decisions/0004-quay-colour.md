# ADR 0004 — Colour response for the Paris quay

Proposed for the opt-in Paris review. The camera looks toward a low sun while the first-person arm, Her face and the dark side of the street share one exposure.

## Decision

Use study E on the quay. Keep the studio and the capsule at their existing settings. Grade after the temporal reconstruction, once per display pixel. Preserve the linear photometric inputs to the [path bake](../../tools/bake/README.md). The same Slang runs in both players. All coefficients are in [daylight.json](../../data/daylight.json).

The studio stays a neutral reference for character materials. In Paris the fitted response opens the midtones. Limiting the chroma expansion controls orange reflections on both actors. The original RaySynapse filmic shoulder takes over between peak linear values of one and four to keep the afternoon sky coloured.

## Calibration

The offline Paris camera used Blender 5.3.1 with AgX and Medium High Contrast. Measure its response at zero exposure compensation with a synthetic linear Rec.709 chart. Use a float image and save through the render view as 16-bit RGB with dithering off. The chart contains no character data.

- Use 256 levels at equal intervals from −14 to +10 stops relative to 18% grey.
- Use one neutral row. Generate 224 chromaticities using NumPy default_rng with the run seed, drawing a 224 by 3 uniform array on [0,1) and squaring each channel. Add 24 rows from the three primary colours, each raised by eight equal grey offsets from zero through 0.68.
- Include seven check colours in linear RGB, given below. Normalize each row to unit Rec.709 luminance and multiply it by the level.
- Fit a grey ramp in display RGB by least squares. With t the square root of scene intensity, the numerator uses powers three and four. The denominator uses powers zero, one, three and four, with a unit constant. Constrain all coefficients to be nonnegative.
- Fit two three-channel transforms around this curve. Every row sums to one. Use rows 1 to 248 with stride four and columns 65 to 224 with stride two, zero based. Refine the transforms and curve jointly, including the neutral and check rows at columns 65 through 241 with twice the residual weight. The ungraded fit's median absolute error on the seven check colours at columns 90 through 193 was 0.78 of 255.

```text
1     .425 .262
1     .64  .49
1     .98  .95
.334  .425 .62
1     .33  .039
.5    .63  .72
1     .53  .231
```

## Review

Compare the opening view, turns at frames 166, 658 and 806, and the face and grip at 658. The neutral curve held the dark folds open but left little separation between roof and sky. The unmodified fit made transmitted sunlight too orange in the hair. Evaluate adjustments against the same lighting and poses. Temperature uses the engine's whiteBalance parameter. Stops are additional to the documented EXR exposure.

| Study | Chroma expansion | Neutral share | Temperature | Stops | Observation |
| --- | ---: | ---: | ---: | ---: | --- |
| A | 0.42 | 0.10 | −0.25 | +0.16 | Skin and pale cotton separate in the shade. The sky pales near the river. |
| B | 0.66 | 0.33 | −0.18 | +0.12 | Copper returns to the lit hair. |
| C | 0.52 | 0 | −0.12 | +0.26 | Brighter skin, strong red in the lit ends. |
| D | 0.78 | 0.48 | −0.10 | +0.10 | Red cast on the near arm. |
| E | 0.42 | 0.10 | −0.25 | +0.16 | A with the filmic shoulder. Retains the peach sky and a cool edge on the cuff. |

The [guard](../../tests/unit/shading.test.mjs) checks neutral preservation and monotonicity through the full positive finite half-float range. Recheck the same views after a change of HDR environment or material exposure.
