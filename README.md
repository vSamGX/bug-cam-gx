<h1 align="center">Bug Cam GX</h1>
<p align="center">A free camera for F-Zero GX: pick any track, fly around it, and film it with camera paths.</p>
<p align="center"><a href="https://github.com/vSamGX/bug-cam-gx/raw/main/download/Bug-Cam-GX.zip"><b>Download for Windows</b></a></p>

![The Bug Cam GX window](pics/app.png)

This is an early version (v0.1.0). It is a fan project, not made or approved by Nintendo.
**It contains no game files. You need your own ISO of the Japanese F-Zero GX (GFZJ01).**

## What it does

- **A choice at the start.** Press Start on the title screen, then play the normal game or open the debug camera.
- **All 37 tracks**, with their background, light and moving scenery.
- **Free camera.** Fly, look, roll and zoom, with adjustable speeds and smooth movement. Save views and go back to them.
- **Camera paths.** Up to 32 keyframes on each of 4 paths, smooth or straight, with your own timing. The path is drawn on the track.
- **Widescreen**, with the game's own 16:9 picture.
- **Your own tracks.** Add an export or mod pack from [GX Track Texture Studio](https://github.com/vSamGX/gx-track-texture-studio) and look at it here.

## Getting started

1. [Download the zip](https://github.com/vSamGX/bug-cam-gx/raw/main/download/Bug-Cam-GX.zip) and unzip it.
2. Start **Bug Cam GX.exe**. If Windows asks, choose *More info*, then *Run anyway*.
3. Choose your ISO. It is only read, never changed.
4. Click **START IN DOLPHIN**, or make a new ISO with the camera in it.

Close other Dolphin windows first: a GameCube controller adapter only works in one at a time.

## Controls

| Button | What it does |
|---|---|
| Stick / C-stick | Fly / look around |
| L / R | Down / up |
| D-pad | Zoom and tilt |
| X / Y | Slower / faster |
| B | Level the camera |
| Start | Menu |
| Tap Z | Add a keyframe where the camera is |
| Hold Z + A | Play the path |
| Hold Z + left, right | Choose a keyframe |
| Hold Z + up, down | Change its time |
| Hold Z + X / B / Y | Move it here / delete it / show or hide the path |

The help at the bottom of the screen shows the rest.

## Good to know

- Tested in Dolphin only. Nobody has tried it on a real GameCube or Wii yet.
- Camera paths are lost when you leave the camera for the normal game or close the game.
- If you turn on **Widescreen**, turn Dolphin's own *Widescreen Hack* off, or the picture is stretched twice.
- The folder `Bug Cam GX data` holds parts of your game after use. Don't share it.

## Planned

CPU racers, following a machine from several angles, visible checkpoints, 3D zones, arrows and labels, a machine you can program, and the US version.

## Building it

You need Python 3, [Zig](https://ziglang.org/) (set `ZIG` to its path), the [F-Zero GX decompilation](https://github.com/karamzov123/fzero-gx-decomp) in `reference/fzero-gx-decomp`, and your own ISO.

```
py -3 tools/disc.py "your.iso" get game/GFZJ01
py -3 tools/build.py
py -3 tools/make_app.py
```

`src/` is the mod, `app/` the Windows program.

## Thanks

To the F-Zero GX decompilation project, CosmoCortney, Raphaël Tetreault and the F-Zero GX modding community. Programmed with the help of AI (Claude).

F-Zero is a trademark of Nintendo. No licence has been chosen for this project yet, so please ask before reusing the code.
