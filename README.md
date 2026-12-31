<h1 align="center">Bug Cam GX</h1>
<p align="center">A free camera for F-Zero GX: pick any track, fly around it, and film it with camera paths.</p>
<p align="center"><a href="https://github.com/vSamGX/bug-cam-gx/raw/main/download/Bug-Cam-GX.zip"><b>Download for Windows</b></a></p>

![The Bug Cam GX window](pics/app.png)

This is an early version (v0.3.3). It is a fan project, not made or approved by Nintendo.
**It contains no game files. You need your own ISO of the Japanese F-Zero GX (GFZJ01).**

## What it does

- **A choice at the start.** Press Start on the title screen, then play the normal game or open the debug camera.
- **All 37 tracks**, with their background, light and moving scenery.
- **Free camera.** Fly, look, roll and zoom, with adjustable speeds and smooth movement. Save views and go back to them.
- **Keyboard and mouse, or a controller.** It switches by itself to whatever you use. With the mouse you look around, click and drag points and checkpoints on the track, and use the whole menu.
- **Camera paths.** Up to 32 keyframes on each of 4 paths, smooth or straight, with your own timing. The path is drawn on the track.
- **A machine on the track.** Choose any of the 41 machines. It drives a line round the whole track at the speed you set, with ten cameras: free, the Studio's run camera, behind, front, both sides, above, low and close, free but always looking at it, or riding along while you move and look around.
- **Your replays.** Add Time Attack replays from your memory card (`.gci` files or a whole `.raw` card) and watch them from any camera, on the exact line they were driven. Pause, wind, slow down, jump to a moment, and play two runs on the same track together, each with its line drawn on the road. Replays of the US and European game are read too, and so are garage machines.
- **Machine size** from 25 to 1000 percent. Only the picture changes, not the line.
- **The driving line** drawn on the road, with arrows that show the direction.
- **Your own route.** Fly around and tap Z to place points, on the road or anywhere in the air. The machine takes them as a shortcut from the track and back, or drives only your path.
- **Checkpoints made visible**, with their numbers. Choose how many, and set their width and height separately, for all of them or for one you pick (up to 30 times). Where an enlarged checkpoint crosses another one, a thick red line shows it: useful for explaining shortcuts.
- **Distance and skip limits.** See how far along the lap you are, how many checkpoints can be passed at once in the air, and how far ahead a machine may land before the game blows it up (1000 m, on Serial Gaps 1500 m).
- **Mines, falling rocks and plates** where the game puts them, with optional markers for mines, rocks, boost, jump, ice, slip, dirt and pit areas.
- **Widescreen**, with the game's own 16:9 picture.
- **Your own tracks.** Add an export or mod pack from [GX Track Texture Studio](https://github.com/vSamGX/gx-track-texture-studio) and look at it here.

## Getting started

1. [Download the zip](https://github.com/vSamGX/bug-cam-gx/raw/main/download/Bug-Cam-GX.zip) and unzip it.
2. Start **Bug Cam GX.exe**. If Windows asks, choose *More info*, then *Run anyway*.
3. Choose your ISO. It is only read, never changed.
4. Click **START IN DOLPHIN**, or make a new ISO with the camera in it.

Close other Dolphin windows first: a GameCube controller adapter only works in one at a time.

## Updating

Click **Check for updates** in the program. If there is a newer version it asks first, then replaces itself and opens again. Your settings stay. It only goes online when you click. Versions before v0.3.0 don't have this button: download the zip once more.

## Controls

The screen shows the keys or buttons too. Press H (keyboard) or A (controller) to hide or show them.

### Keyboard and mouse

Leave the Bug Cam GX program open: it passes the keys and the mouse on to the camera. Press a key or click in the game window to begin.

| Key | What it does |
|---|---|
| W A S D / E Q | Fly / up and down |
| Mouse | Look around |
| Wheel | Flying speed; with the right button held: zoom |
| Shift / Ctrl | Faster / slower while held |
| Z C / R | Tilt / level the camera, or back to the free camera |
| M or middle button | Menu |
| Left button | Pick the point or checkpoint under the cross; hold it to move or resize |
| Space / Up Down | Machine goes or stops / its speed |
| 1 to 9, 0 | Camera angles |
| X / V / T | Checkpoints / hazards / distance and skip limits |
| P / K / Delete | Add a point / move it here / delete it |
| Left Right / Enter | Choose a point / play the path |
| Ctrl+Z / Ctrl+Y | Undo / redo |
| **With a replay open** | |
| Space / Home | Play or pause / back to the start |
| Left Right | One second back or on; with Shift: one picture |
| Up Down | Faster / slower |
| F / L | Camera on the other machine / show or hide the lines |
| Alt | Let the mouse go |

**In a menu:** click a line, or turn the wheel over it. Hold a value and pull left or right to change it quickly. The right button goes back.

SETTINGS, CONTROLS fixes it to keyboard and mouse or to the controller.

### Controller

| Button | What it does |
|---|---|
| Stick / C-stick | Fly / look around |
| L / R | Down / up |
| D-pad | Zoom and tilt |
| X / Y | Slower / faster |
| B | Level the camera, or back to the free camera |
| Start | Menu |
| Tap Z | Add a point (keyframe) where the camera is |

**Hold Z** for the camera path: A play, left/right choose a point, up/down its time, X move it here, B delete it, Y show or hide the path.

**Hold A** for the machine and markers: left/right camera angle, up/down speed, B stop or go, X checkpoints, Y hazards, Z back to the start line.

**With a replay open, hold A:** stick left/right winds, up/down speed, B play or pause, Z back to the start.

**In a menu:** green lines with an arrow open another page. Hold Z to look past the menu while you change something. X and Y jump through long lists.

## Good to know

- Keyboard and mouse only work with the Windows program and Dolphin. On a console you would use the controller.
- The skip limits follow the game's own rules and were checked in races on two tracks. Going backwards or landing past the start line has no limit. Whether such a lap counts was not tested.
- Tested in Dolphin only. Nobody has tried it on a real GameCube or Wii yet.
- **Replays:** the game drives a replay once, unseen, before you can watch it. That took 6 to 13 seconds in Dolphin at higher speed, so expect longer at normal speed. Up to 63 replays, Time Attack with one racer only: Grand Prix and multiplayer replays are left out. Of 38 replays tried, one Time Attack replay goes wrong at the same place as in the game's own replay screen. European replays should work like US ones, but none was tried. Sparks, boost trails and other short effects are not shown.
- Camera paths are lost when you leave the camera for the normal game or close the game.
- The machine follows its line exactly: it does not race, crash or set off mines. Story chapter 5 has no line of its own, but you can place one.
- Sizes of single checkpoints are cleared when you open another track.
- If you turn on **Widescreen**, turn Dolphin's own *Widescreen Hack* off, or the picture is stretched twice.
- The folder `Bug Cam GX data` holds parts of your game after use. Don't share it.

## Planned

CPU racers, 3D zones, arrows and labels of your own, a machine you can program, and the US version.

## Building it

You need Python 3, [Zig](https://ziglang.org/) (set `ZIG` to its path), the [F-Zero GX decompilation](https://github.com/karamzov123/fzero-gx-decomp) in `reference/fzero-gx-decomp`, and your own ISO.

```
py -3 tools/disc.py "your.iso" get game/GFZJ01
py -3 tools/build.py
py -3 tools/make_app.py
```

`src/` is the mod, `app/` the Windows program.

## Thanks

To the F-Zero GX decompilation project, midiman, CosmoCortney, Raphaël Tetreault and the F-Zero GX modding community. Programmed with the help of AI (Claude).

F-Zero is a trademark of Nintendo. No licence has been chosen for this project yet, so please ask before reusing the code.
