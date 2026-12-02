# theHunter: Call of the Wild — RenoDX HDR 1.0.0

D3D11/x64 HDR10 profile with separate peak, game and UI brightness controls,
exposure and original-colour-grading strength. The standalone release is one
`renodx-thehunter.addon64`; no development core or DevKit is required.

See [INSTALL.txt](INSTALL.txt) for requirements, installation and the controls.
Windows HDR must be enabled on an HDR-capable display. ReShade with full add-on
support is required; 6.8.0 was used for local testing. DLSS is optional and needs
the separate theHunter DLSS **1.0.1 or later** for HDR-aware Super Resolution,
plus an RTX GPU and a separately obtained DLSS runtime.

Native brightness separation/highlight response and the coordinated DLSS SR
image were checked locally at 2560x1440. The user confirmed the road artifacts
and lighting flicker disappeared after fixing aliased G-buffer targets. Other
builds, scope transitions, menus, video, weather and controlled GPU timings still
need broader coverage. The final optimized standalone HDR/DLSS pair was installed
without development cores/DevKit; the user confirmed DLAA, SR, lighting and brightness controls
still look correct. This source also supports development hot swapping.

## Rendering plan and current state

The saved manual captures establish a floating-point scene before the combined
tone-map/LUT pass. The initial daylight variant is CRC32 `D2C49B84`; an evening
snapshot identified `BC11BD04`, which the initial profile missed. The profile now
includes 48 related variants across filmic, extended-Reinhard and exponential
curves, preserving their original LUT crossfades, grain and caustics. These use a
gamma-2.0 3D LUT before writing RGBA8 color. Motion blur later writes another
RGBA8 target. Those are the HDR preservation points; the finished SDR backbuffer
is not an HDR source.

The December 2 manual DevKit snapshot confirms the original tone mapper writes
through an **sRGB RTV**, with a 32x32x32 gamma-2 LUT at t11. The later motion-blur
and FSR path reads the encoded color through UNORM views. Replacing the render
target with float removes hardware sRGB encoding; the custom tone mapper must
explicitly encode its result once, and the final proxy must decode it once.

The profile extends the exposed scene through graded `ToneMapPass`. Each curve
family uses its own analytic neutral-gray solve with the current shader
coefficients. Exact vanilla
LUT addressing, final gain/fade and the separate SDR luma alpha are retained.
The original SDR shader branch remains available, including a magic-value guard
for running the editable shader without the game add-on's injection buffer.

An HDR10 output proxy synchronizes runtime SDR/HDR signaling, with separate
peak/game/UI brightness settings. Float-clone targets are attached to the actual
RGBA8 outputs of the identified tone-map, motion-blur and FSR draws, including
reduced-resolution post color.
This avoids relying on creation-time resource matching and leaves unrelated
normal/mask targets alone.
HDR shader output is guarded by the actual float RTV format. Cloning and shader
injection target D3D11; other APIs are excluded from swapchain changes.
SDR output skips the scene/post-color clone activation; existing HDR clones are
retired at presentation. The output proxy remains loaded, so selecting SDR is
not the same as removing the add-on.

DLSS 1.0.0 evaluates finished SDR color. The coordinated DLSS 1.0.1 update
queries this profile's versioned C interface, requests a
float output target and decodes extended sRGB before HDR NGX evaluation. It
encodes the result again for the remaining game composition. Flags and AddRef'd
COM views cross the add-on boundary; ReShade classes and STL ownership do not.
Successful feature creation/evaluation does not establish correct HDR output.

Phone imagery appears in the manually captured scene, but independent phone UI
brightness, all UI blending cases, video and menu transitions remain unverified.
Do not assume that widening all RGBA8 resources or scaling the final image solves
those paths. Default contrast, saturation and original grading remain neutral.

## Development

Use the repository's Clang presets:

```powershell
cmake --preset clang-x64
cmake --build --preset clang-x64-debug --target thehunter devkit mcp_bridge
```

Outputs: `build/Debug/renodx-thehunter.addon64`,
`renodx-devkit.addon64` and `renodx-mcp-bridge.exe`.

Only DevKit was initially deployed for inspecting the original game. The
game-specific HDR prototype needs an exit before installation. Preserve the
existing ReShade and DLSS
configuration. Never close a game the user is playing; install locked binaries
on the user's next exit. Captures are timed manually by the user.

### Reloadable HDR core

`addon.cpp` is the permanent loader. It owns ReShade registrations, settings,
clone-target descriptors and GPU-resource integration. `core.cpp` exports a
versioned, borrowed-state API for game-specific logic and the embedded tone-map
shader. Build and install the development pair with the game closed:

```powershell
./src/games/thehunter/build_core.ps1
cmake --build --preset clang-x64-debug --target thehunter
./src/games/thehunter/install_dev.ps1 -GameDir '<game binary folder>'
```

For subsequent core/tone-map changes, run `build_core.ps1` again and install with
`-CoreOnly`. The loader checks for a changed core every 500 ms during presentation
and loads a shadow copy. In-flight core calls drain before replacement; settings
and resource ownership stay in the loader. Shader bytecode is copied into
loader-owned storage because RenoDX runtime replacements borrow their spans.
Old bytecode remains valid for pending pipeline revisions. Missing/incompatible
cores leave the current core active; without an external DLL the built-in core
provides the implementation from the loader's last full build. Keep both updated
development files installed. Loader changes, settings-schema changes,
shared-buffer layout changes and output-proxy shader changes require a restart.
Do not unload the permanent loader in a running game. Release builds exclude
external core loading and use the built-in implementation; only debug builds
load a development core. Do not mix debug and release RenoDX add-ons in one
game process. The initial standalone launch stopped with the debug DevKit
present; removing that development tool allowed the optimized pair to launch
and initialize HDR10 normally.

`renodx-thehunter-loader.log` records accepted/rejected generations. A live test
rejected an incompatible core and accepted the restored valid core in the same
game process. A separate native D3D11 test checked API/host rejection, retained
controls, SDR/HDR flags, the resource predicate, target callback and pixel-shader
creation. Neither check establishes image quality.

The current internal core API is version 2 and supplies all 48 shaders as a
borrowed table. The loader validates the complete table and copies its bytecode
before accepting a generation. This does not change the separate DLSS C
interface version. All 48 shaders compile and create on D3D11 WARP; the user
confirmed independent game/UI brightness in the evening scene and a DLSS SR mode.
Other time-of-day/weather combinations remain unverified in-game.
The manually triggered night bulb snapshot also confirms active FP16 clones at
tone mapping, motion blur, the native-resolution upscale target and final output
proxy with HDR enabled. This verifies format/path coverage, not measured display
peak brightness.

A separate shadow instability below a night-time bulb is still under
investigation. The user also observed it with HDR output disabled and scene
upgrades bypassed, then with the game's original TAA/FSR at the same low render
resolution. That comparison points to an underlying game shadow instability,
rather than a defect exclusive to HDR or DLSS reconstruction. Retaining full
engine TAA before DLSS reduced it but blurred the image; that experiment and an
ineffective fixed shadow-kernel test were removed. The shadow is not fixed and
must not be confused with the fixed G-buffer aliasing artifact below.

### Geometry/post-color aliasing

The December 2 manual snapshot and F11 captures identify both reduced-resolution
post-color textures as G-buffer MRTs earlier in the same frame. Keeping their
float clones active during geometry produces bright road polygons and unstable
lighting, already visible in the pre-DLSS image. The reloadable core now tracks
this profile's post-color resources and disables their clones at presentation;
the verified post passes activate them again. Packed geometry stays in original
RGBA8 while later HDR post color uses FP16. Swapchain clones and other profiles'
resources are excluded.

The core registers a metadata-only RenoDX consumer and balances it on unload.
It registers no events or resource callbacks and owns no clone descriptors/GPU
resources. Resource/view flags follow `DeactivateCloneHotSwap`; handles are copied
out before accessing the other metadata map. Only the small tracked target list
is visited each frame. Synthetic checks cover both resource and view resets and
preservation of unrelated clones. The fix loaded as core generation 4 in the
same running game. The user confirmed both the road rectangle and lighting
flicker disappeared and that the image looks good.

Use DevKit MCP to dump/decompile the original shader into the game's
`renodx-dev/dump`. Keep raw bytecode and scratch disassembly outside this source
folder. First verify a 1:1 editable baseline through the live shader directory,
then add the tone-mapping change. Build success alone is not gameplay proof.

On this machine, the managed 3Dmigoto decompiler is a 32-bit executable and also
needs the **x32** `D3DCompiler_46.dll` from the official 3Dmigoto 1.3.16 archive
beside it. The standalone managed decompiler ZIP omits that dependency. An x64
copy produces loader error `0xC000007B`; a missing copy produces `0xC0000135`.
Neither DLL belongs in a game release package.

The original shader was dumped through DevKit MCP, decompiled and compiled with
FXC. Its unchanged baseline was activated through DevKit live loading (one file,
one activated replacement), and the user reported no obvious image change.
That is a baseline smoke check, not a measured pixel-equivalence comparison or
an HDR validation. The first snapshot was at Ultra Performance (853x480).

The first native prototype was installed on the user's next exit. Runtime logs
confirm the game add-on loaded, the tone-map replacement registered, and the
primary swapchain uses `r10g10b10a2_unorm` with `hdr10_st2084` signaling. DLSS
successfully evaluates native 2560x1440 DLAA alongside it. For this test, FSR is
Off and the add-on render-scale override is 100%; both configuration files were
backed up before the temporary change. These logs do not establish that the
whole post chain preserves highlights or that the brightness controls work.

## First live correction

The initial test exposed a missed scene-target upgrade: Game Brightness had no
effect and UI Brightness scaled the entire frame. The native manual snapshot
showed the tone-map output was still RGBA8/sRGB with no clone, while the final
swapchain had its float proxy. DevKit clone activation on that exact scene
resource enabled its FP16 path. The user then confirmed Game Brightness affects
the world, UI Brightness affects only UI, and the sun highlights respond.

The permanent C++ correction attaches the clone target at those verified draws,
matching the proven live activation rather than relying on early resource
eligibility. Preserve other add-ons' existing clone ownership, require a
single-sample RGBA8 color target at a verified pass, and make all renderer calls
and reloadable predicates outside the resource metadata lock. The correction
and the coordinated DLSS development core are installed for a fresh-start test.
The earlier DevKit activation was transient and does not persist across exits.

## Required live verification

1. Compare the original and decompiled baseline at the same scene/output.
2. Verify HDR range through tone map, motion blur, final copy and UI composition.
3. Check HDR10 signaling and runtime SDR/HDR switching, including resizing.
4. Confirm game/UI brightness independence and highlight peak behavior.
5. Test native/DLAA, menus, phone, scopes, loading, day/night and weather.
6. Extend the existing DLAA/SR gameplay checks to the scenes and modes above.
