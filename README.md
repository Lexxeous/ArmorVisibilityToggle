# Armor Visibility Toggle (AVT)

**Current source version: 0.7.0.** A Skyrim SE/AE SKSE plugin that hides selected equipment visuals for the player, followers, NPCs and corpses while keeping the real equipment equipped and its gameplay bonuses intact.

Press **F10** to toggle visibility. Newly loaded actors follow the current state. The menu supports rebinding the key and choosing which categories to hide.

[Version history](CHANGELOG.md) Â· [Testing and known validation limits](docs/TESTING.md) Â· [Third-party acknowledgements](docs/THIRD_PARTY.md)

## Requirements

| Dependency | Purpose |
| --- | --- |
| Skyrim Special Edition 1.5.97 or Steam Anniversary Edition 1.6.1170 | Supported executable versions; VR, GOG and other runtimes are not supported by this build |
| [SKSE64](https://skse.silverlock.org/) matching the executable | Plugin loader and game interfaces |
| [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444), matching the executable | Runtime address resolution |
| [SkyUI](https://www.nexusmods.com/skyrimspecialedition/mods/12604) | Mod Configuration Menu; enable `SkyUI_SE.esp` |
| [MCM Helper](https://www.nexusmods.com/skyrimspecialedition/mods/53000) | Settings/registration framework; enable `MCMHelper.esp` and install its scripts and DLL |

Optional integrations include [Immersive Equipment Displays](https://www.nexusmods.com/skyrimspecialedition/mods/62001) for attached inventory displays, RaceMenu's NiTransform v3 interface for equipment-specific bone offsets, and OBody NG's public API for ORefit outfit adjustments. The OBody adapter was developed against **4.4.3** and reads the winning `OBody_presetDistributionConfig.json`; these integrations are not required for ordinary worn-armor hiding. No dependency binaries or game assets are bundled in this source repository.

## Installation

This repository contains source code, not a ready-to-install SKSE DLL. Use a matching binary release ZIP when one is published, or build the installation ZIP below.

1. Close Skyrim and install the binary ZIP with your mod manager. Replace the previous installation and keep only one `ArmorVisibilityToggle.dll` enabled.
2. Enable the included ESL-flagged `ArmorVisibilityToggle.esp` and its SkyUI/MCM Helper masters. Keep the included SEQ, MCM configuration and translations.
3. Launch through SKSE. Open **Mod Configuration > Armor Visibility Toggle > Categories** after the menu registers.
4. Press **F10** in gameplay to hide/show the selected categories.

## Settings and behavior

Checked categories are hidden while the global toggle is active; unchecked categories remain visible.

| Category | Examples | Default |
| --- | --- | --- |
| Armour | Clothing, helmets, gloves, boots, protective shoulders/pauldrons | Hide |
| Accessories | Rings, necklaces, circlets and decorative worn pieces | Show |
| Tools | Displayed pickaxes, axes, fishing rods, torches and lanterns | Hide |
| Stowed weapons and shields | IED inventory weapon, shield and ammunition displays | Hide |
| Belt items and holders | Pouches, potions, flasks, holders and other belt displays | Hide |

Actual equipped weapons remain visible, including their normal sheathed models. Equipped shields and held torches are preserved. An unequipped IED copy can belong to a hideable category; copies matching held equipment are conservatively retained.

The visibility flag is stored in the SKSE co-save. Category, key and refresh settings persist in `Data/MCM/Settings/ArmorVisibilityToggle.ini`; defaults are in `data/MCM/Config/ArmorVisibilityToggle/settings.ini`. Settings reload during scene sweeps, including while paused. The default interval is **500 ms**, configurable from **100 to 2000 ms**.

Hidden helmets repair suppressed head/hair geometry, including full-face helmets and hairline partitions. FEC replacement death bodies and dismembered/eaten actors are protected from inappropriate living-head repairs. The optional ORefit adapter adjusts outfit fitting without clearing personal OBody/RaceMenu morphs.

## Compatibility and troubleshooting

Rendering changes do not unequip items. Scripts inspecting worn inventory still see the actor as dressed. Combined holder/item meshes cannot be split into separate visibility choices. Unusual attachment providers and localized item names may require additional classification rules.

Other body, skeleton, physics or visibility mods can override the resulting scene. The adapter cannot create missing body assets or undo arbitrary third-party scripted morphs. Keep personal presets and test complex combinations on a disposable save.

If the MCM is missing, check the ESP, SEQ, SkyUI and MCM Helper requirements. For helmet/hair issues, see [HAIR_REPAIR.md](docs/HAIR_REPAIR.md). Logs are normally at `Documents/My Games/Skyrim Special Edition/SKSE/ArmorVisibilityToggle.log` (the game documents path can vary).

The imported 0.7.0 build records report a Windows x64 Release build, five passing CTest suites and asset checks. They do not establish completed in-game validation for the current version. See [TESTING.md](docs/TESTING.md).

## Development

### Toolchain and build

Use Windows, Visual Studio 2022/Build Tools with **Desktop development with C++**, MSVC v143, a Windows SDK and CMake tools, plus Git for Windows. CMake requires version 3.21 or newer. Python 3 is needed only to regenerate/validate MCM assets; it is not needed by the normal AVT packaging script.

`vcpkg.json`, `vcpkg-configuration.json`, `cmake/` and `ports/` define the pinned CommonLibSSE-NG fork and nlohmann-json dependencies. DirectXTK is imported before CommonLib to satisfy the pinned package configuration. The build discovers installed VS/vcpkg tools and can bootstrap a private vcpkg checkout if needed; first builds need internet access.

From the repository root, use `Build.cmd` for the interactive wrapper, or:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1 -OutputDirectory "$PWD\artifacts"
```

This builds the DLL, runs native checks and creates `artifacts/ArmorVisibilityToggle-v0.7.0.zip`. The script's historical default output directory is `D:\zips\AVT`; override it on other machines. The staging tree is `dist/ArmorVisibilityToggle/`, and the raw DLL is under `build/Release/` and `build/mod/SKSE/Plugins/`.

Do not migrate an existing CMake cache from another checkout. Configure a fresh build directory; dependency downloads/caches and compiler outputs are intentionally ignored by Git.

### Policy and asset checks

Policy-only builds do not require Skyrim or CommonLib:

```powershell
cmake -S . -B build-tests -G "Visual Studio 17 2022" -A x64 -DAVT_BUILD_PLUGIN=OFF
cmake --build build-tests --config Release
ctest --test-dir build-tests -C Release --output-on-failure
python tests/validate_assets.py
```

Regenerate the committed MCM registration ESP, SEQ, translations and configuration with `python tools/generate_mcm.py` when changing their generator. Commit both generator and matching `data/` assets. These small generated assets are required inputs to packaging and are intentionally tracked.

### Source layout

- `docs/`: testing, implementation notes and third-party acknowledgements.
- `src/`: native rendering, classification, appearance and optional provider adapters.
- `config/`: SKSE plugin INI defaults.
- `data/`: distributable MCM/ESP/SEQ/translation assets.
- `tools/`: reproducible asset generator.
- `tests/`: policy, preflight and asset-validation checks.
- `Build.cmd`, `build.ps1`, `BuildSupport.ps1`: Windows build/package entry points.

[CODEX_HANDOFF.md](docs/CODEX_HANDOFF.md) and [LICENTIA_COMPATIBILITY.md](docs/LICENTIA_COMPATIBILITY.md) retain historical implementation notes. Machine-specific paths and cross-project comments in those notes are historical, not general installation instructions.

## License

**GPL-3.0-or-later.** See [LICENSE](LICENSE) for the complete GPLv3 text. Third-party code and headers retain their own notices; see [THIRD_PARTY.md](docs/THIRD_PARTY.md).
