# Resident Evil 3 DX11 non-RT

- Continue this as a separate RE3 add-on. Preserve the working RE2 profile.
- The user launches the game. Never close an active game or replace its loaded
  add-on. Let the user time screenshots and DevKit snapshots manually.
- Analyze the user's `re3.exe`; do not modify game executables on disk. Existing
  graphics hooks must retain exact build/signature checks.
- Native HDR, swapchain format, shader encoding and DXGI color space must agree.
  A successful color-space call alone does not establish correct HDR output.
- The current module owns native rendering hooks. Do not hot-unload it; the
  shader payload leaves permanent hooks and callback ownership in its host.
- Use build_core.ps1 and install_dev.ps1 -CoreOnly for live shader updates.
  Native hooks, shader registrations, resource rules and injection layout
  changes require the user to exit before rebuilding/replacing the host.
- DevKit and the host share the command-action registry. Rebuild and install
  both together after changing that registry's shared layout or synchronization.
- Separate startup, fullscreen/borderless transitions and menu color validation.
  Build success is not a successful in-game test.
- Keep any future hotkeys optional with a persistent checkbox near the bottom.
