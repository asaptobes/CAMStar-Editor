<p align="center"><img src="assets/camstar-wordmark.png" alt="CAMStar Editor" width="680"></p>

# CAMStar Editor

A standalone cinematic camera plugin for offline GTA VI story mode on Windows. The plugin runs through ViceHook and has its own controls, menu, settings and camera. Kerosene is optional.

**0.1.2 experimental** · x64 · game build 1.0.2.1 (1794606036) · targets ViceHook 0.3.5. Compiled and tested with a simulated ViceHook host. In-game verification is pending.

## Drive replay experiment

This branch adds a single in-memory driving take. It repositions your actual vehicle. Test it on a short, clear route in offline free roam away from missions. Keep a separate save. Never load both versions together.

1. Sit in the driver's seat. Press **End → 7 Drive → Record new drive**. The editor closes. Drive normally while the REC timer runs. Recording a new take replaces the old one.
2. Park and press **End** to finish. If still moving when capture ends, the camera stays off so you can park. Then press End to open the editor.
3. Stay in the same car and driver seat. **Page Down** starts the drive at the first pose. Press **V** to track the car or **U** to fly freely. **M** gives a rear view. **H** hides the editor.
4. **L** pauses the car independently of the camera. On tab 7 adjust Replay rate, enable Loop drive or scrub the Take row with left/right. Loop cuts from the finish to the start. With looping off, the last frame holds.
5. Press **J** to restart the driving take and selected camera shot together. The shot has its own duration, repeat settings and pause control (Space). **C** stops only the camera move.
6. **Page Down** stops replay and returns the original car to its pre-replay parked pose. **End** does this and closes the editor. Losing focus stops replay. A driver or vehicle change stops further writes, including the return move. Stop replay before plugin reloads.

The take captures body position and rotation for up to 120 seconds or 24,000 frames. It does not record steering, wheel spin, engine sound, traffic or pedestrians. Normal physics and collision remain enabled. Jitter, clipping and visible streaming delays are possible. Changing saves, closing the game or reloading the plugin loses the take. There is no AI driving or road clearing in this build.

## Install or upgrade

Use the [0.1.1 release](https://github.com/asaptobes/CAMStar-Editor/releases/tag/v0.1.1) for regular filming. For replay testing, build this branch or use the experimental ZIP. Close the game and move your existing camera .asi outside mods before swapping builds. Keep your settings and paths.

## First shot

1. Copy `CAMStar-Editor.asi` and the `CAMStar-Editor` artwork folder into your layer's `mods` folder next to `ViceHook.dll`. On Vodka use `Vodka\mods`. The plugin does not include the loader or the game.
2. Start story mode and park a car. Turn off other script cameras, first-person overrides and freecams.
3. Press **End** to open CAMStar, then **V** to lock to the car you are in. On foot, aim at a vehicle and press **T**.
4. Press **3** and select **Orbit**. Press **O** to preview. Change angle, distance, height, sweep and speed while paused. A 40° sweep at the default 2° per second takes 20 seconds.
5. Press **H** to hide CAMStar, start your recorder and press **B**. Press **Space** to pause or resume, **C** to stop at the current position and **End** to return to gameplay.

CAMStar moves the camera in real time. Capture footage with your usual recorder. H hides only CAMStar graphics. Use the game's HUD settings and turn off other overlays separately.

## Controls

| Key | Action |
| --- | --- |
| End | Enter or leave CAMStar and save settings on exit |
| 1 / 2 / 3 / 4 / 5 / 6 / 7 | Lens, Target, Shots, Keys, Mount, Saves, Drive |
| Up / Down, Left / Right, Enter | Select a row, adjust, activate. Hold Shift for larger steps |
| Tab / H | Fold the menu / hide or restore the entire CAMStar display |
| M | Attach or detach the rear mount. Press H while mounted to drive |
| W A S D, Q / E | Fly, descend / ascend |
| Mouse, or arrows with menu folded | Pan and tilt while unlocked |
| Shift / Ctrl | Fast / precision flight |
| Z / X, R / F, 0 | Narrow / widen FOV, roll, level the horizon |
| V / T / G | Current vehicle / object under reticle / surface under reticle |
| N / U | Cycle aim points / release the subject and resume free aim |
| O / B | Cue the first frame / restart selected shot |
| Space / C | Pause or resume / stop and fly from this position |
| K / P | Record a key / play keyframe path |

## Filming cars

**Clean takes.** Press **1** and select **Hide UI** to remove the panel, reticle, guides, status and editor messages. **Hide on play** does this automatically when starting or resuming playback. The display stays hidden when the shot ends. Press **H** to restore it.

**Handheld dolly.** Under **1 → Lens**, enable **Handheld**. Start at 20% strength and 0.8× rate. On **3 → Shots**, choose Dolly in. The default 4 m at 0.2 m/s takes 20 seconds. The motion adds subtle sway and small angular corrections to free flight, presets and keyframes. It freezes on pause and repeats at the same shot time. Saved keys remain clean.

**Rear action camera.** Select a car with **V** or **T**, then press **M**. Use **5 → Mount** to set the lateral offset, setback, height, pan, tilt, roll and lens. The default 95° lens faces backward. Try 180° pan with the camera above the roof to look forward. The rigid mount follows body pitch and bank and ignores look-at and handheld settings. **H** hides the UI and returns keyboard control to the game. While driving, only H, Tab and End control the editor. Press H to adjust again or End to exit.

**Engine detail.** Press **2** and choose **Hood / engine** or **Trunk / rear deck**. Adjust the three offsets to center the engine bay. For a front three-quarter shot, start with a 145° camera angle. These points follow the body and do not animate with hinged panels.

## Defaults and user presets

The factory settings use linear travel, 0.8 m/s flight, 0.2 m/s dollies and slides, 2°/s orbits and 10 seconds per keyframe segment. Hold Ctrl for precision or Shift for faster repositioning. The first import of CineCam settings keeps your framing, switches to linear and limits speeds to the new defaults. It preserves any slower settings.

Press **6 → Saves**. Use **Save as default** for the setup you want each time you open the camera. **Last session** restores your previous exit settings, which also load automatically until you save a default. **Factory settings** lets you try the original setup without overwriting your default.

Choose **User preset** and use left/right to pick one of eight slots. **Save preset** or **Replace preset** stores the lens, all shots, movement, handheld, UI options, rear mount and named vehicle focus with offsets. **Load preset** applies those settings to the selected vehicle or the next one you select. Surface hits and world positions do not transfer. Save keyframe paths separately under **4 → Keys**.

## Framing and motion

**Target** offers the vehicle center, front and rear light pairs, individual lights, hood, trunk and each of four wheels. Light and wheel positions are estimates from model bounds. A typical car size is used when dimensions are unavailable. For closer work, press **U**, aim at the part, then press **G**. This follows the collision surface in local space. Use the three offsets in Target for fine adjustments. A point on a wheel follows the car body, without tire spin. Objects without a selectable collision entity may be unavailable.

**Shots** keeps separate settings for Static, Dolly in, Dolly out, Right to left, Left to right, Orbit and Keyframes. Angles start behind the subject. +90 faces the right side, -90 the left, and 180 the front. Height is relative to the aim point. Distance is horizontal. The dolly's near distance plus travel gives its far distance. A slide is centered on the selected angle. A negative orbit sweep reverses the direction.

Speed is the average across the shot. Linear maintains a steady rate on preset moves. Ease in / out slows both ends. Play once holds the last frame, Loop jumps to the first, and Ping-pong reverses direction. For a seamless continuous orbit use a full turn, Linear and Loop. Select Preview and use left / right to scrub. Camera paths can cross geometry, so preview before recording. For a stationary subject, park before you shoot. The plugin does not freeze the world or move the vehicle.

**Keys** records up to 32 world-space poses with FOV and roll. Press K at each position, then P to play a smooth spline. A locked subject overrides recorded pan and tilt. Press U before P to use the original angles. Keep adjacent camera rotations under 180 degrees for predictable turns. The Keys page saves or loads one path beside the plugin in `CAMStar-Editor.path`. Save before closing the game or reloading. Loading replaces the current keys. Back up or rename this file to keep multiple takes.

## Troubleshooting

- If End does nothing, check `ViceHook.log` for `[CAMStar]`, the build number and the plugin's load status. Use the End navigation key, not a keypad digit. The script runs after story mode loads.
- Close other camera modes first. Press End before reloading plugins, switching saves or starting a cutscene. If mouse look is limited by the gameplay view, fold the panel with Tab and use arrows.
- CAMStar blocks keyboard gameplay input except in clean rear-mount mode. Mouse buttons and controllers may still reach the game.
- To reset settings, use **6 → Factory settings → Save as default**. To uninstall, remove this plugin's .asi. Keep the loader if other plugins use it.

## Build and test

Use PowerShell and an x64 UCRT [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases) toolchain. The build was tested with release 20261215. No Kerosene checkout or game installation is needed for compilation or tests.

```powershell
.\build.ps1 -Bin C:\tools\llvm-mingw\bin -Test
```

With the toolchain on PATH, omit `-Bin`. The plugin is written to `dist\experimental\CAMStar-Editor.asi`. Tests use simulated native responses to check the camera and replay, including driver checks, interpolation, pause, loops and parking restoration. They do not verify rendering, collision meshes or input routing in the game.

## Credits

The script camera and shape test approach draw on [Kerosene 0.12.1](https://github.com/ACDevkit/Kerosene/tree/v0.12.1-alpha) by ACDevkit and contributors, including Kyuhl's Spooner. See [third-party credits](THIRD_PARTY.md) for SDK provenance and licenses. This is an independent fan project.
