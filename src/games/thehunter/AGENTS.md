# theHunter HDR development

- `addon.cpp` owns permanent ReShade callbacks, clone descriptors and settings.
  Install loader changes only after the user exits; never close their game.
- `build_core.ps1` builds the reloadable core and its tone-map shader without
  rebuilding the loaded add-on. Use `install_dev.ps1 -CoreOnly` for live updates.
  Changes to the core ABI, settings schema or output proxy require a restart.
- Core calls hold the loader reload gate. Keep owning containers, bytecode,
  clone targets and callback registration in the loader. Do not retain core
  predicates or call them under resource-map locks.
- Captures and snapshots are manually timed by the user. Do not arm them or
  take game screenshots automatically. Raw captures/bytecode stay outside git.
- Keep any future hotkeys optional, with a persistent Enable hotkeys checkbox
  near the bottom of the overlay.
- Report live image validation separately from compilation and reload checks.
