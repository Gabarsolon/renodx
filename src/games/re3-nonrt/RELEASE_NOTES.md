# RE3 non-RT HDR v1.0.1

Bug fix for Resident Evil 3 (2020), Steam `dx11_non-rt`, DirectX 11.

- Fixed: with in-game FidelityFX CAS on (seen with TAA), the scene was shown
  without tone mapping, Game Brightness did nothing and UI Brightness changed
  the whole picture. The replaced CAS pass was not writing its output. CAS no
  longer needs to be turned off.

Upgrade: with the game closed, replace `renodx-re3-nonrt.addon64`. Settings are
kept.

Validation: the user confirmed in the game, with TAA and CAS on, that this
release build keeps Game and UI Brightness independent and the picture correct. Other
anti-aliasing modes, other GPUs and third-party rendering mods were not
rechecked. A reported freeze when toggling in-game HDR is not addressed.
