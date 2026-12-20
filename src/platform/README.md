# Character review

Build the player as usual. Both hosts use the same clip clock, transforms and camera. The default route still uses the capsule. In the web build it makes no requests for character assets.

For the [eye camera](http://localhost:8080/holdmyhand/?scene=lookdev), run `pnpm serve`. To review a still use [the look-back](http://localhost:8080/holdmyhand/?scene=lookdev&stage=paris&frame=166) or [the other hand](http://localhost:8080/holdmyhand/?scene=lookdev&frame=0&hand=right&view=palm&light=low). Pass the same settings as space-separated arguments on Windows.

```sh
out/windows/holdmyhand.exe --scene lookdev --stage paris --frame 166
pnpm smoke --scene lookdev
pnpm smoke --scene lookdev --build windows
```

| Key | Action |
| --- | --- |
| Space | Play, pause or replay after the end |
| ← / → | Step backward or forward by one frame |
| Home | Return to the first pose |
| F1 through F8 | Ready, run, shock, panic, leap, slide, exhilaration, amusement |
| 1 through 8 | Eyes, front, side, rear, face, grip, palm, angle |
| M | Change the runner's hand |
| L | Cycle soft, low and edge light |

This review plays a recorded performance. Changing the camera, light or hand does not feed back into the game. Web smoke samples the first pose, the grip close-up and the shock cue under both base paths. Windows smoke runs each hand to the last frame on the GPU.
