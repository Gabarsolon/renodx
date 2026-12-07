# Resident Evil 3 Remake: DX11 non-RT HDR

**Version 1.0.1.** RenoDX HDR for the Steam `dx11_non-rt` branch of Resident
Evil 3 (2020), running in DirectX 11. Tested on build 11047294 (2023-04-27),
on one NVIDIA RTX 5060 Laptop GPU system with Windows 11 and an HDR display.

The add-on provides HDR tone mapping, independent game/UI brightness, color
grading, sharpening and HDR10 presentation in borderless/windowed mode.
The user confirmed that all sliders work in the development build, including
UI Brightness after the HDR output and CAS fixes.

## Requirements and installation

1. In Steam, select Resident Evil 3 -> Properties -> Betas -> `dx11_non-rt`.
   Run this branch in **DirectX 11**. This add-on does not support the current
   DX12/ray-tracing version or DX12 mode in the older branch.
2. Install [ReShade](https://reshade.me) **with full add-on support** for
   `re3.exe` (DirectX 10/11/12). Tested with ReShade 6.8.0.2155.
   Install the Microsoft Visual C++ x64 runtime if it is missing.
3. Close the game and copy `renodx-re3-nonrt.addon64` next to `re3.exe`.
4. Enable Windows HDR and the game's HDR setting. Start with borderless mode.
   With plain TAA, disable the game's **FidelityFX CAS** sharpening; see the
   compatibility notes below.
5. Press Home and open RenoDX to adjust the image. Set Peak Brightness to your
   display's peak luminance; Game Brightness and UI Brightness are independent.

The release is **one add-on file**. It does not need DevKit, a shader core DLL,
REFramework, NVIDIA DLSS libraries or ReShade effects. ReShade is a separate
requirement. Do not combine this with an RE2 or another RE3 HDR-output add-on.

When upgrading the development installation, with the game closed, remove its
`renodx-re3-nonrt-core.dll` and `renodx-devkit.addon64`, then replace the host.
Keep your `ReShade.ini` to preserve settings. Do not copy someone else's preset
or game configuration over your own.

## Controls

- Tone Mapping: Vanilla or RenoDX, peak/game/UI brightness, working color space
  and gamma correction.
- Color Grading: exposure, highlights, shadows, contrast, saturation, LUT
  strength/scaling and additional grading controls.
- Effects: noise, film grain, sharpening type and RCAS sharpening strength.
- HDR Output: HDR10 output, output tag, HDR in Borderless and Windowed, and
  DDC/CI monitor brightness where supported by the display.
- Advanced Rendering Format: optional NVIDIA-only precision upgrade; off by
  default and requires a restart. Broader compatibility remains unverified.

When HDR in Borderless and Windowed is enabled, the main swapchain's requests
for exclusive fullscreen are suppressed. Borderless HDR is the tested path;
exclusive fullscreen with this option disabled needs separate validation.
The monitor brightness control needs a monitor that supports DDC/CI.

## HDR fixes

The profile pairs the captured RE3 HDR output shader (`6AB2B106`) with the
scene's Game/UI brightness compensation. The CAS compute pass (`887BA775`)
preserves values above SDR white in the HDR path instead of clipping them.
The Vanilla CAS path retains the original clamp. The pass keeps its pixel
coordinates integer typed; the 1.0.0 version carried them in float registers,
which passed offline WARP comparisons but did not write its output in the game.
The rewritten pass has not been compared offline with the original shader.

HDR10 output coordinates the 10-bit swapchain with PQ/Rec.2020 encoding and
DXGI's HDR10 color space. Existing native rendering hooks use exact build and
byte-signature checks; unsupported executables retain those checks. The add-on
does not modify the executable on disk.

## Known limits and troubleshooting

- **FidelityFX CAS in 1.0.0:** with plain TAA and in-game CAS enabled, Game
  Brightness did nothing and UI Brightness affected the world. Fixed in
  1.0.1 and verified in the game with CAS on. Other AA modes have not been
  rechecked with the fix. On 1.0.0, turn CAS off.
- **RE3DLSS-DX11 1.0.0 by Scott Dinwiddie:** Tested with its bundled REFramework,
  **plain TAA and in-game FidelityFX CAS off**. The user verified DLAA and DLSS
  Performance (1280x720 -> 2560x1440), normal HUD/image output, independent game/UI
  brightness and skipping the tested cutscene without freezing. Use that add-on's
  sharpening slider if wanted. An earlier combined test with CAS enabled froze
  after a cutscene; the CAS-off checks passed, but broader transition stability
  remains unverified. These checks used the unchanged HDR v1.0.0 release binary.
- Tested on one PC and one executable build. All scenes, menu variants,
  cutscenes, other GPUs and third-party add-ons have not been exhaustively tested.
- The old non-Steam test installation crashed around HDR/window-mode changes.
  The clean Steam installation worked; the old installation's exact cause is
  unproven. REFramework and other rendering-hook compatibility is unverified.
- Development DevKit/host crashes were traced to cross-module checked-iterator
  bookkeeping in a shared registry; the guarded registry is included here.
  DevKit is not part of the release. Long-session stability needs broader testing.
- The optional Rendering Format upgrade is NVIDIA-only and unverified across
  hardware. Keep it off when troubleshooting.
- On a different executable, native borderless-HDR hooks may be rejected.
  Do not disable the signature checks. Include `ReShade.log`, executable version and reproduction steps in a bug report.
  The native HDR component writes its diagnostics into ReShade.log.

To uninstall, close the game and remove `renodx-re3-nonrt.addon64`.

## Build and development

From the repository root, with the game closed:

```powershell
cmake --build --preset clang-x64-release --target re3-nonrt
# build/Release/renodx-re3-nonrt.addon64
```

The Debug build supports shader-only hot reload. Native hooks, shader
registrations, resource rules and injection-layout changes require an exit.

```powershell
cmake --build --preset clang-x64-debug --target re3-nonrt devkit mcp_bridge
./src/games/re3-nonrt/build_core.ps1
./src/games/re3-nonrt/install_dev.ps1 -WithDevKit
# Later, while playing:
./src/games/re3-nonrt/build_core.ps1
./src/games/re3-nonrt/install_dev.ps1 -CoreOnly
```

The permanent Debug host retains hooks/callbacks and bytecode ownership. A
stateless payload supplies six replacement shaders (pixel and compute), checked
against the ABI and injection layout and validated on the tracked D3D11 device.
Pipeline lookup is enabled before utility initialization so runtime replacements
can invalidate existing pipelines. An accepted-generation log by itself does
not prove GPU execution; inspect the actual output for a live-reload test.
Increment CORE_VERSION for any injection-layout change, including equal-size
changes. Release builds embed the shaders and omit the payload watcher.

Manual release check: launch without DevKit/core, enter HDR gameplay in
borderless, compare Game/UI Brightness independently and check sharpening.
Check startup and display-mode transitions separately. Captures and snapshots
are manually timed by the user. Source-only build success is not a visual test.

## Credits and license

Built on RenoDX by Carlos Lopez Jr. (ShortFuse) and contributors. Ported from
Musa Haji's RE2 RenoDX profile, with RE3 adaptation and HDR output work by
Gabarsolon. Sharpening includes Lilium's RCAS work. ReShade is by crosire.
MIT license; see the repository LICENSE and packaged notices. Not affiliated
with or endorsed by Capcom.
