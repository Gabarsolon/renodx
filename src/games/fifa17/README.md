# RenoDX for FIFA 17

HDR add-on for FIFA 17 PC (x64, Direct3D 11, Frostbite `2015.4`). Single player, offline only.

Tested briefly in a Kick-Off match (2560x1440, scRGB, borderless, ReShade 6.8.0): it works. Menus, replays, other
weather and stadiums are not checked one by one. The replacement shaders match the originals in an offline test (below).

## How the game renders (from the DevKit snapshot and shader dumps)

- Scene: `r16g16b16a16_float`, 2560x1440.
- Grading LUT: 33³ `r10g10b10a2_unorm`, rebuilt by a compute shader. Tone curve, color grade and the game's
  brightness setting are all baked into it. Its output is the finished SDR picture, sRGB encoded.
- Final pass (`0x72F2C706` and its permutations): scene + bloom, exposure and vignette, then PQ encode (scene 1.0 =
  100 nits), then one LUT sample. It writes the back buffer and a second RGBA8 target (same color, luma in alpha).
- UI is drawn afterwards into the back buffer.

## What the add-on does

| Part | Behaviour |
|---|---|
| Swapchain | scRGB FP16 (or HDR10), flip model, borderless; the game renders into an FP16 copy of the back buffer |
| Final pass | Applies the game's grade to the unclipped HDR scene, then tone maps to your peak (`common.hlsl`) |
| Vanilla mode | The game's own SDR picture |
| UI | Drawn by the game as before, shown at UI Brightness |

The game's grade is an SDR LUT, so colors above SDR white are extrapolated from it. This is HDR from the real scene
buffer, not an inverse tonemap of the finished picture.

## Coverage

32 pixel shaders PQ-encode the scene and sample the 33³ LUT. All 32 are replaced.
385 other shaders bind `colorGradingTexture` but use a 32³ sRGB LUT; none of them is replaced. The captured frame
used the 33³ path, so they are probably for other quality settings. This is not verified for every scene.

A scene that looks flat SDR (nothing brighter than the menus) may use one of them, or draw through an RGBA8 target.
To find out, with the DevKit installed take a **Snapshot** in that scene, find the late draw whose pixel shader reads
a 3D texture, and note its hash and the LUT size. A hash with no file in `tonemap\` is not covered.

## Install

1. Install ReShade 6.8.0+ **with full add-on support** on `FIFA17.exe` (Direct3D 10/11/12).
2. Copy `renodx-fifa17.addon64` next to `FIFA17.exe`.
3. In Windows: HDR on (`Win+Alt+B`); Auto HDR and RTX HDR off for `FIFA17.exe`.
4. Start the game, press `Home`, open the **RenoDX** tab. Set **Peak Brightness** to your display's peak,
   **Game Brightness** and **UI Brightness** to taste (203 is the default).
5. Check, in a Kick-Off match:
   - Floodlights, sky and white kits get brighter than the HUD.
   - **Tone Mapper** `Vanilla` with Game = UI Brightness looks like the SDR game; `RenoDRT` keeps similar midtones.
   - Peak, Game and UI Brightness each change what they say, visibly and at once.
6. Then check menus, team selection, walk-out, replays, goal celebration, pause menu, half-time, day, night, rain,
   and Alt+Tab. Note any scene that stays SDR, is much darker or brighter, flickers or turns black.
7. Report problems with `ReShade.log` from the game folder.

To remove it: delete `renodx-fifa17.addon64` from the game folder.

| Symptom | Try |
|---|---|
| Black screen or wrong window size | In `ReShade.ini`, section `[renodx]`: `SwapChainForceBorderless=0` and/or `SwapChainPreventFullscreen=0` |
| Crash at start | Remove `renodx-fifa17.addon64`; report `ReShade.log` |
| Everything stays SDR | Check Windows HDR, then report `ReShade.log` |
| Pause or menu background black or clipped | Note the scene. It probably reads the second target or copies the back buffer |
| Highlights clipped in one scene only | Try **Resource Upgrades**, `R8G8B8A8_UNORM`: `Output size`, restart |

## Settings

| Setting | Meaning |
|---|---|
| Tone Mapper | `Vanilla`, `None` (no roll-off, diagnostic), `ACES`, `RenoDRT` (default) |
| Peak / Game / UI Brightness | Nits. Peak starts at 1000; after the first frame its reset button uses what Windows reports |
| SDR EOTF Emulation | Match how the SDR monitor shows the game: `2.2` (default), `BT.1886`, or off (sRGB) |
| Color Grading | Exposure, highlights, shadows, contrast, saturation, highlight saturation, blowout |
| Display Output (restart) | scRGB or HDR10, borderless (on by default), exclusive fullscreen prevention |
| Resource Upgrades (restart) | Experimental, all off |

## Offline check

Run on 2026-12-05 on the Windows software rasterizer (WARP): all 32 replacements in `Vanilla` mode equal the originals on
both targets (largest difference 3.5e-7); `RenoDRT` produced no NaN or infinity. It does not cover anything visual.

## Building

The final-pass replacements in `tonemap/` are decompiled game code and are **not** in this repository. Generate them from
your own shader dumps (RenoDX DevKit, **Dump Shaders**), then build the `fifa17` target as any RenoDX game:

```powershell
python -I src\gamesifa17	ools\gen_tonemap.py <dump_dir> <repo_dir> <path to cmd_Decompiler.exe>
```

Without that step the add-on builds without HDR scene shaders.

## Possible later work

- The 32³ permutations, if a scene turns out to use them.
- The engine's own HDR path: the exe contains `HdrOutputEnable` and `HdrGradingEnable`. Not tried.
- The source grading cubes are PQ encoded and could hold values above SDR white that the SDR LUT builder clips.
  Not checked.
