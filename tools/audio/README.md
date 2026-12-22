# Encore un pas

The Paris cue starts with a small upward tug. The accordion reaches the downbeat a little early and the strings follow. At the low beam, both hands are close to the ground. Leave almost a bar for the steel and the scrape across stone. The same gesture returns in D major as Her face lifts. Let the last note go before the next turn through the loop.

## Session

Open the [six-part run MIDI](../../audio/score/paris-run.mid) to rearrange the notes. The conductor track carries the tempo, metre and five spotting marks. The two alternatives use the same twelve bars. The slower take leaves space between the answering phrases. The faster take adds muted upstrokes, rim notes and a fuller bass drum.

| Arrangement | Quarter notes per minute | Frames per 3/4 bar at 48 kHz | Loop length |
| --- | ---: | ---: | ---: |
| [Stroll](../../audio/score/paris-stroll.mid) | 112.5 | 76,800 | 19.2 s |
| [Run](../../audio/score/paris-run.mid) | 135 | 64,000 | 16 s |
| [Rush](../../audio/score/paris-rush.mid) | 150 | 57,600 | 14.4 s |

Use the [printed stems](../../assets/audio/) to hear the original timbres. Align all three at frame zero and keep the session tempo fixed. The MIDI program numbers are guides. The sound of the print comes from an original instrument session, including the room tails.

* **Reeds** carries a low rank and three upper ranks. Bar pressure, separate starts and a slight detune put movement into held notes. A little filtered noise marks the button coming up. The free reed study in [Acoustics in Practice](https://euracoustics.org/documents/14/AiP_2021_02_Accordion_acoustics.pdf) informed the harmonic range and the short pitch dip.
* **Strings** holds the offbeat guitar, answering mandolin and bowed lines. The two sides trade short phrases. Keep the centre clear for the people in front of the camera.
* **Pulse** combines the plucked bass with brushes, rim and drum. It gives the scene a metre independent of the two runners. Never move a sole contact onto a beat.

## Sous la vanne

The Flood Clock answers the upward gesture of the Paris tune with a falling horn call. The three [temple prints](../../audio/score/temple.json) follow the same conductor. Keep each instrument on its own track when bringing the [MIDI](../../audio/score/temple-run.mid) into a session. The conductor carries the downbeat, time signature and the turn from D minor to D major.

- **Hide** holds low and high frame drums with short rim notes. The low strokes break twelve sixteenths into groups of three, three, two, two and two. Let the hanging gallery ring on the seventh bar.
- **Brass** puts the call on a pair of muted horns above a low tuba part. Breath pressure opens the high harmonics at the head of a note and settles on the longer vowels.
- **Copper** answers in the upper register with metal bars and resonant bowls. Listen for the contour of the reeds inside the clock.

The [stroll](../../audio/score/temple-stroll.mid) leaves gaps in the rim part. The [rush](../../audio/score/temple-rush.mid) puts a fingertip roll between the heavier hits. Each room tail wraps back onto its own print. All instruments and both room responses come from the original synthesis session. No recorded samples enter the score.

## La piste du sel

[Open the run score](../../audio/score/sahara-run.mid) with pitch automation enabled. The opening line climbs through a second halfway between E♭ and E. The third starts on F and bends halfway up to F♯. The guitar holds those pitches, then answers the Paris tune on the higher strings. The wire channel sets pitch bend sensitivity to two semitones with RPN 0 and releases the wheel before the loop. Keep it on a separate channel.

The [stroll](../../audio/score/sahara-stroll.mid) leaves space after the bends. In the [rush](../../audio/score/sahara-rush.mid) the rattle doubles. Use the [three printed parts](../../audio/score/sahara.json) for the original sound.

- **Steel** carries the lead and the rotary organ. A short, wide guitar return and a dotted eighth echo put the answer between picked notes.
- **Ground** holds the fingerpicked part, an electric bass and two passes through a driven cabinet. The Rift track gives the fretted roots. The amp print adds a fifth and a doubled octave.
- **Hands** takes the frame of hand drum strokes into a full kit. At bars five, seven and eleven a crash opens seven eighths and the ride starts another five. Keep the conductor in 3/4. Each pair of bars comes back to the shared downbeat.

The instruments, pitch curves, cabinet and returns are original synthesis. The audio check reads every part to the end of its last bar and checks the two held quarter tones, the wheel reset and the displaced accents at every tempo.

## Checks

Run `pnpm audio:check` from the root. The [manifest](../../audio/score/manifest.json) counts interleaved sample frames, with one value for each channel in a frame. Each stem has its own digest and measured integrated loudness. Check both channels at the wrap and audition two turns of the whole group. For an independent meter reading on a new print, use

```sh
ffmpeg -i assets/audio/paris-run-reeds.wav -af ebur128=peak=true -f null -
```

The guard reports sample peak in dBFS. The independent fourfold check on the initial nine stems put the loudest true peak at −9.3 dBTP. Loudness uses the 48 kHz tables from [ITU-R BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I%21%21PDF-E.pdf) and both gates in [EBU Tech 3341](https://tech.ebu.ch/docs/tech/tech3341.pdf#page=5).

## The waterworks

The [Journey cue sheet](../../audio/sfx/temple.json) holds five mono effects and one stereo bed. The bed starts by retaining the Paris room print so a pause after the crossing can seek directly to the same sound field. A soft change of perspective brings up water on both sides. Listen for the uneven clicks of a ratchet, the darker returning hiss under the roof and the release into the last spillway.

- **Boulder** rolls on a broad band of stone noise. The narrow badge taps mark its rotation.
- **Pendulum** rattles the chains before the displaced air arrives.
- **Fracture** puts a group of light breaks just ahead of the slab. Listen for the splash below.
- **Dart** is one bolt from socket to catch, with a short whistle in the middle. Place a voice on every moving projectile.
- **Aperture** lets a copper tone pass through the lock as the stone replaces the last stretch of paving.

## The west wind

The [Salt Road sheet](../../audio/sfx/sahara.json) continues the stereo print through the exit. The first two 135 BPM phrases match the previous bed down to the sample. Then listen for the winding drum of the clock receding into the wind. Leaves turn on the two banks of the spring. The final stretch has the low return from the canyon walls.

- **Sunwheel** carries the last copper toll into the open third of the guitar. Its pitch lies halfway between F and F♯.
- **Tumble** is sandstone with grit between each face and the road. **Canvas** is a double snap of fabric over a low rush of air.
- **Silt** is a stream of small bubbles escaping the cut. **Caught** needs an actual missed jump. **Loose** marks the first step that moves again.
- **Grain** and **track** are the two shoes on sand, six takes each. **Furrow** follows a slide. Preserve the uneven spacing of the steps against the drums.

The short turns between the alignment markers have three new breaths. Their jaw onsets follow the existing pose timing. Once the last stone clears, the band drops away and a plucked D answers the opening toll. Its third climbs from the quarter tone to the major third. The chime stays in front of the listener at a constant distance to keep it in tune. The last release follows the finish line at any speed.

All the sounds come from a separate synthetic session with the same cue boundaries and metering as the earlier banks.

## Paris movement and ambience

The [second manifest](../../audio/sfx/manifest.json) indexes a mono sound bank for the moving sources. Read one clip at a time. The first and last sample of each range are zero, so seeking never plays a fragment of the adjacent effect. The stereo ambience has its own file.

| Cue | Listen for |
| --- | --- |
| `rubber`, `heel` | Six variations per runner. The short harder contact belongs to Her. The near shoe has more energy low down, followed by a soft release. |
| `sleeve`, `land`, `skid` | Folds in the joined cuffs, both soles taking weight, then the long scrape past the beam. |
| `snap`, `case` | A latch, a speeding ratchet and the rush down. Each landing excites a different group of detuned strings through the frame. |
| `cask`, `keg` | Irregular stone contacts under the pulse of 28 staves. The smaller radius gives a faster roll. |
| `beam`, `swing` | A few links take load before the rush of air. Keep the higher swing quieter. |
| `gasp`, `startle`, `laugh`, `smile` | Wordless timing sketches for an adult synthetic voice. Resonant breath, a catch, a short laugh and a small exhale. These are replaceable independently of music and effects. |
| `paris-quay.wav` | Leaves and terrace sounds on the left, water and a small motor to the right. Wind builds as the pair leave the start. |

The breath instruments use oscillators, noise and changing filters. The [vowel reference](https://csound.com/manual/misc/formants/) informed the placement of the resonances. No actor, voice clone or recorded ambience is present. Keep new vocal recordings and identifying material outside this tree until cleared for game use.

## Stereo reference

Run the same plan used for the Windows stereo buses without opening an audio device. For a default CPU build, from the repository root with FFmpeg installed, run

```sh
cmake --build --preset cpu --target print-tests
cmake -E make_directory out/print
out/cpu/tests/print-tests assets out/print
ffmpeg -f f32le -ar 48000 -ac 2 -i out/print/left.f32 out/print/left.wav
```

Use `right.f32` for the other grip. The optional directory receives the normal Run mix for each hand. The test also renders all three initial tempos and several changes, including the last partial bar. The peak check sums absolute contributions from the three faders to cover the case where turning a channel down removes cancellation. Only the scripted Paris take can be printed in advance. Browser HRTF playback uses the same timings and source trajectories with its own spatial filters.


## Twelve-track edit

For a new stereo session, from the repository root, run

```sh
cmake --preset cpu
cmake --build --preset cpu --target paris-session
out/cpu/paris-session assets out/paris-edit
```

Choose a fresh output directory for each revision. In either `Left` or `Right`, put every WAV in `Tracks` at the project start. Use separate stereo tracks, faders at unity and centre balance. Keep `Reference.wav` muted until you want to compare. The twelve tracks already include the performance automation, early reflections and Doppler. The tracks have the same origin and length as the pictures. The longer uncut loops in `assets/audio` belong to the separate score session.

`Cues.csv` gives the first **arrival** sample on the 48 kHz clock and the original clip length before pitch automation. Divide the arrival sample by the sample rate to find the start in seconds. When replacing a sound, line up the transient within it too. The hoist recording ends when the case hits the paving.

`ctest --preset cpu -R paris-stems -V` reconstructs the stereo performance for each hand from the twelve quantized 24-bit tracks. The largest allowed difference is half a rounding step per track plus one float epsilon. The web player places individual mono sources around the listener, so use the browser itself for the headphone check.

## Playback

Start the web build with `pnpm serve` and open [the Paris take](http://localhost:8080/holdmyhand/?scene=lookdev&stage=paris&frame=0). Choose **Play with sound**. Use the settings button to balance the submixes, change the tempo and switch hands. H hides the controls. The time display reads seconds. The marker list goes straight to an action or expression. Space pauses or resumes. A turns sound on and off.

For Windows, run `holdmyhand.exe --scene lookdev --stage paris --frame 0`. Use A to start sound and T to request the next tempo tier. F9 adjusts effects, F10 voice and F11 music. Each cycles through the monitor levels in [mix.json](../../data/mix.json). The console reports the setting. Space pauses or resumes, M switches hands and Home returns to frame zero.

The browser uses the [AudioContext clock](https://web.dev/articles/audio-scheduling). The Windows backend starts three stereo voices in one [XAudio2 operation set](https://learn.microsoft.com/windows/win32/xaudio2/xaudio2-operation-sets) and reads [SamplesPlayed](https://learn.microsoft.com/windows/win32/api/xaudio2/ns-xaudio2-xaudio2_voice_state). The preview supports a fixed performance. Live obstacle events, Spatial Sound objects on Windows and controller vibration remain separate work.
