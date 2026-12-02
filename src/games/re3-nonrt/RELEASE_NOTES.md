# RE3 non-RT HDR v1.0.0

Initial stable release for Resident Evil 3 (2020), Steam `dx11_non-rt`,
DirectX 11, tested build 11047294 (2023-04-27).

- RenoDX HDR tone mapping, independent game/UI brightness and color grading.
- HDR10 output with borderless/windowed HDR support and guarded native hooks.
- RE3 HDR output-shader coverage and HDR-preserving CAS sharpening.
- Film grain, sharpening and supported DDC/CI monitor brightness controls.
- Shared-registry synchronization fix used during development with DevKit.
- One standalone add-on; development tools and shader hot reload are excluded.

Install ReShade with full add-on support, then copy the add-on next to `re3.exe`.
Enable Windows/game HDR and use DirectX 11. See INSTALL.txt for upgrading from
our development build. Keep your saved settings.

Validation: the user confirmed all sliders work in the development build.
The Vanilla CAS baseline matches the original in 15 offline GPU cases; the HDR
path preserves values above 1.0, and all six replacement shaders passed WARP
creation. The standalone release's final gameplay check is recorded separately
before publication. Tested on one system; all scenes, other GPUs and long-session
stability need broader coverage. DX12/RT and third-party rendering-mod
compatibility are unsupported/unverified.
