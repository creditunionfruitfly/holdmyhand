# Paris sound direction

## The hand is the lead instrument

Start with two different shoes on the quay. One pair is close and heavy. The other moves just ahead, with a shorter, harder sound. Then let a shirt cuff brush past his wrist. When the hand changes sides, that little sound should move with it.

Give Her the first warning. He hears her catch her breath and has time to follow her glance before the piano lands. By the last piano she knows the trick. The same mechanism rattles, she lets out an amused breath, and the pair stay in stride. Keep her reactions short enough for the audience to hear the other runner answer with his feet.

An easy test is to close your eyes during the [Paris take](http://localhost:8080/holdmyhand/?scene=lookdev&stage=paris&frame=0). Listen for the direction of the roll, the instant both feet leave the ground and the scrape under the ironwork. Open your eyes and check the landing. Repeat with the music off, then swap hands. The river stays on the right.

## Spotting

Times below mark the first samples of each cue at the listener for the left-hand version, rounded to milliseconds from the sample sheet. Some clips have a quiet lead. Use the sheet for edits and the motion for judgment. Each hand gets its own spatial pass.

| Time in seconds | Action | Direction |
| ---: | --- | --- |
| 0.321 | First paired plant | Rubber against stone in front. Keep the second sole lower, wider and nearer. |
| 1.443 | Barrel | Let the gaps between staves change with the roll. A dull knock travels underneath. |
| 1.690 | Hoist releases | A small latch, then a ratchet gathering speed. Leave space for the intake at 2.437. |
| 2.916 | Piano | The case flexes first. The strings answer with a brief, untidy chord. Change the dampers on each of the four impacts. |
| 4.704 | Panic | A single broken vowel after the second impact. Her attention is already on the next opening. |
| 6.306 | Landing | End the gap in the footfalls with the full weight of the joined pair. Retain the sleeve. |
| 8.021 | Slide | Keep the skid low and dry. At 8.188 the ironwork passes overhead and the high frequencies move above the listener. |
| 10.520 | Laugh | Two unequal pulses over the change to major. The score makes room for the exhale. |
| 13.237 | Amusement | A small breath through a smile. The last piano arrives at 13.799, then let the running rhythm win. |

Source material lives in the [motion bank](../../audio/sfx/manifest.json), [score](../../audio/score/manifest.json), [spotting code](../../src/audio/take.cpp) and [mix sheet](../../data/mix.json). The four synthetic reactions indicate timing, intensity and position. For final performance, cast an original adult voice with permission. Keep the first gasp, alarm, laugh and last breath together as a continuous performance before selecting individual takes. Avoid spoken exposition.

## The score

**Encore un pas** is a twelve-bar waltz. The accordion has a slightly uneven draw. Guitar catches the offbeats and mandolin answers across the stereo field. Let the bass and the brushes hold three while the feet run across the bar lines. The upward A–B–C♯–D gesture belongs to the pull on the hand. Leave a hole in bar seven for the slide. Bring back D with F♯ in bar nine, as the light opens on the river.

Start with the 135 BPM arrangement. The 112.5 and 150 BPM performances give the same tune different amounts of air. Switch at a writable bar line. The steps and impacts always follow the pictures. The tempo selector lets a listener audition the three arrangements in this fixed take. Live tempo selection from the Chaos Meter belongs to gameplay.

Keep the interval of the pull as the stages change. Try a frame drum under the last two plucked replies before the temple transition. In Tokyo, let two short synth notes inherit the mandolin's rhythm. In orbit, carry only the contour on breath and let the runner hear vibration through the suit. Save a clean return to the original reed for the dive home.

## Editing

The [audio tools](../../tools/audio/README.md) export both hand positions. Work on one at a time.

1. Start a new project in 3/4 at 135 BPM. Put the twelve stereo WAVs in the selected hand's Tracks folder on separate tracks at the same origin. Begin at unity, with the balance centred. Keep the reference on a muted track. The stereo prints already contain the movement, room returns and volume rides.
2. Solo the two shoes and sleeves. Bring back the landing, hazards and reactions. Raise the river until the bank has a direction. Bring in the three music tracks last. Try the take through headphones, laptop speakers and a mono fold.
3. In a separate project, use the MIDI to change the notes. Keep the uncut score loop and the performance edit separate. At 135 BPM the score lasts 16 seconds, slightly longer than the 956-frame shot. Use the original loop length in the manifest when round-tripping.
4. Check the three faders independently in the player. Muting the score should leave both the incoming hazard and her response legible. In the close camera listen for a single location for each reaction. Listen again while switching the grip and while seeking into the skid.

Apple documents [time signature](https://support.apple.com/guide/garageband/set-the-time-signature-gbnd727cec12/mac), [tempo](https://support.apple.com/guide/garageband/set-the-tempo-gbnd8eff7615/mac) and [audio and MIDI import](https://support.apple.com/guide/garageband/import-audio-and-midi-files-gbndd01649ed/mac) in GarageBand for Mac. The MIDI carries the performance notes. The WAVs preserve the original instruments.

## Optional auditions

Use the local session as the reference. Try one change per audition and level-match it against the same picture. Keep unused takes outside the repository. The project contains original local synthesis. None of the following briefs require sending the character sheet, the score or a voice sample to another service.

**Suno instrumental sketch** for comparing the arrangement

> A playful chase beside a river, 3/4, quarter note at 135 BPM, twelve bars. Intimate acoustic ensemble. A small accordion draws a rising phrase, a muted guitar ticks on the offbeats, a mandolin replies from a distance. Plucked bass and brushed snare. Leave the seventh bar almost empty. D minor, a bright turn to D major at bar nine, a last pickup that can go straight back to the beginning. Instrumental, dry and close.

Keep any successful arrangement idea in the listening notes. Rebuild the parts on the existing grid so the three families remain independently mixable. Check actual tempo, metre and phrase length by ear and against the score.

**ElevenLabs effects** for comparing individual materials

* Hoist. *One pin pulls free from a metal catch. A wooden ratchet slips, teeth accelerating, ending in a sudden stop. Close isolated mechanism in open air. Dry tail.*
* Sleeve. *An adult runner changes grip on a companion's hand. Starched cotton folds under a blue wool cuff, a single quiet pull, a tiny release. Close microphone. Only fabric.*
* Piano. *A heavy upright piano lands unevenly on stone. One caster touches, the wooden frame buckles, then loose strings ring together and decay. Dry exterior. One impact.*

Try [separate effects](https://elevenlabs.io/docs/eleven-creative/playground/sound-effects) before adding the two early reflections. For an [alternate music study](https://elevenlabs.io/docs/overview/capabilities/music/best-practices), isolate the quiet seventh bar and the return to major. Compare the timing of the gap first. Record the source, permission and edits for any candidate that advances to review. Preserve the local instruments until a replacement has cleared provenance, loop, loudness and playback checks.
