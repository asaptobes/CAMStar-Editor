# CineCam Director

A standalone cinematic camera plugin for offline GTA VI story mode on Windows. The plugin runs through ViceHook and has its own controls, menu, settings and camera. Kerosene is optional.

**0.1.0 preview** · x64 · game build 1.0.2.1 (1794606036) · targets ViceHook 0.3.5. Compiled and tested with a simulated ViceHook host. In-game verification is pending.

## First shot

1. Copy `CineCam-Director.asi` into the layer's `mods` folder next to `ViceHook.dll`. On Vodka this is beside `vodka.exe` under `mods`. The plugin does not include the loader or the game.
2. Start story mode and park a car. Turn off other script cameras, first-person overrides and freecams.
3. Press **End** to open Director, then **V** to lock to the car you are in. On foot, aim at a vehicle and press **T**.
4. Press **3** and select **Orbit**. Press **O** to preview. Change angle, distance, height, sweep and speed while paused. For a full 12-second turn, use 360 degrees, 30 degrees per second and Linear motion.
5. Press **H** to hide CineCam, start your recorder and press **B**. Press **Space** to pause or resume, **C** to stop at the current position and **End** to return to gameplay.

CineCam moves the camera in real time. Capture footage with your usual recorder. H hides only CineCam graphics. Use the game's HUD settings and turn off other overlays separately.

## Controls

| Key | Action |
| --- | --- |
| End | Enter or leave Director and save settings on exit |
| 1 / 2 / 3 / 4 | Lens, Target, Shots, Keys |
| Up / Down, Left / Right, Enter | Select a row, adjust, activate. Hold Shift for larger steps |
| Tab / H | Fold the menu / hide or restore the entire CineCam display |
| W A S D, Q / E | Fly, descend / ascend |
| Mouse, or arrows with menu folded | Pan and tilt while unlocked |
| Shift / Ctrl | Fast / precision flight |
| Z / X, R / F, 0 | Narrow / widen FOV, roll, level the horizon |
| V / T / G | Current vehicle / object under reticle / surface under reticle |
| N / U | Cycle aim points / release the subject and resume free aim |
| O / B | Cue the first frame / restart selected shot |
| Space / C | Pause or resume / stop and fly from this position |
| K / P | Record a key / play keyframe path |

## Framing and motion

**Target** offers the vehicle center, both rear lights together, each rear light and each of four wheels. Light and wheel positions are estimates from model bounds. A typical car size is used when dimensions are unavailable. For closer work, press **U**, aim at the part, then press **G**. This follows the collision surface in local space. Use the three offsets in Target for fine adjustments. A point on a wheel follows the car body, without tire spin. Objects without a selectable collision entity may be unavailable.

**Shots** keeps separate settings for Static, Dolly in, Dolly out, Right to left, Left to right, Orbit and Keyframes. Angles start behind the subject. +90 faces the right side, -90 the left, and 180 the front. Height is relative to the aim point. Distance is horizontal. The dolly's near distance plus travel gives its far distance. A slide is centered on the selected angle. A negative orbit sweep reverses the direction.

Speed is the average across the shot. Linear maintains a steady rate on preset moves. Ease in / out slows both ends. Play once holds the last frame, Loop jumps to the first, and Ping-pong reverses direction. For a seamless continuous orbit use a full turn, Linear and Loop. Select Preview and use left / right to scrub. Camera paths can cross geometry, so preview before recording. For a stationary subject, park before you shoot. The plugin does not freeze the world or move the vehicle.

**Keys** records up to 32 world-space poses with FOV and roll. Press K at each position, then P to play a smooth spline. A locked subject overrides recorded pan and tilt. Press U before P to use the original angles. Keep adjacent camera rotations under 180 degrees for predictable turns. The Keys page saves or loads one path beside the plugin in `CineCam-Director.path`. Save before closing the game or reloading. Loading replaces the current keys. Back up or rename this file to keep multiple takes.

## Troubleshooting

- If End does nothing, check `ViceHook.log` for `[CineCam]`, the build number and the plugin's load status. Use the End navigation key, not a keypad digit. The script runs after story mode loads.
- Close other camera modes first. Press End before reloading plugins, switching saves or starting a cutscene. If mouse look is limited by the gameplay view, fold the panel with Tab and use arrows.
- ViceHook blocks keyboard gameplay input while Director is active. Mouse buttons and controllers may still reach the game. Keep them idle while shooting.
- To reset settings, close the game and move `CineCam-Director.cfg` out of the mods folder. To uninstall, remove this plugin's .asi. Keep the loader if other plugins use it.

## Build and test

Use PowerShell and an x64 UCRT [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases) toolchain. The build was tested with release 20261215. No Kerosene checkout or game installation is needed for compilation or tests.

```powershell
.\build.ps1 -Bin C:\tools\llvm-mingw\bin -Test
```

With the toolchain on PATH, omit `-Bin`. The plugin is written to `dist\CineCam-Director.asi`. The tests cover shot geometry, interpolation, input, target tracking, persistence and camera teardown using simulated native responses. They do not verify rendering, collision meshes or input routing in the game.

## Credits

The script camera and shape test approach draw on [Kerosene 0.12.1](https://github.com/ACDevkit/Kerosene/tree/v0.12.1-alpha) by ACDevkit and contributors, including Kyuhl's Spooner. See [third-party credits](THIRD_PARTY.md) for SDK provenance and licenses. This is an independent fan project.
