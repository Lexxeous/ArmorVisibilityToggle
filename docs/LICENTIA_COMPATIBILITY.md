# Current releases - November 1, 2026

AVT 0.7.0 restores native head/hair NIF partitions under hidden full helmets and
tracks their original visibility. OOO 0.5.0 uses SkyUI's standard centered quantity
slider with mouse input and exclusive E/Enter, Tab/Escape and A/D/arrow controls.
The corrected native Yes/No ABI and existing provider/equipment protections remain.
Sources match the supplied AVT 0.6.0 and corrected OOO 0.4.0 source ZIPs. x64 Release
builds and automated checks pass; these are not in-game/GFx validation. Install
new archives through MO2 after exiting Skyrim. No installed mod/profile/save changed.
See each project's current TESTING.md and HAIR_REPAIR.md or UI_RESEARCH.md.

Earlier release and provider notes below are historical where inconsistent.

# Licentia NEXT build and compatibility findings

Inspected October 19, 2026. Sources are in `C:\Users\Alex\ModDevelopment`;
installed game/mod/profile files were read without replacing mods or saves.

## Confirmed environment

- Active portable MO2 profile: `D:\Modlists\LicentiaNEXT\profiles\Licentia NEXT`,
  1,587 enabled mod directories. `LN Copy` is not the selected profile.
- Actual Stock Game executable: Skyrim SE **1.6.1170.0**; existing SKSE log
  reports **2.2.6**. Both DLLs explicitly support that game runtime.
- RaceMenu **0.4.19.16**, FEC **6.1.0**, Wintersun **3.2.0** are installed.
- Other enabled providers include IED, OBody NG/ORefit, Completionist NG/Addons,
  LOTD/Curator's Companion, Vokriinator Black, Trade and Barter and SkyRem Economy.
- Winning loose inventory/container movies come from Complete Widescreen Fix
  219, ahead of Nordic/SkyUI variants. MessageBoxMenu has no loose override;
  a BSA movie can still supply it. This is not a complete BSA asset resolution.
- RaceMenu's winning INI comes from INI tweaks for racemenu: body morphs and
  automatic equipment transforms enabled, BodyGen disabled.
- OBody's winning distribution JSON comes from ORefit JSON Master List.
- AVT MCM user settings come from `overwrite\MCM\Settings\ArmorVisibilityToggle.ini`.
  Preserve these when installing a new version.
- Wintersun's winning `wsn_trackerquest_quest.pex` comes from **SDA Patch Hub SE**.
  Both base and winning installed scripts were decompiled locally with the
  already installed Champollion tool for inspection; no third-party scripts
  were changed or included in the mod packages.

## Build results and regression fixes

Both x64 Release DLLs compile and link with VS2022/MSVC 19.44.35229. AVT has five
passing CTest suites; OOO has three. Existing 124 C++ checks plus 1,161 new
Licentia checks total **1,285 C++ checks**, with **26** PowerShell build checks
across the two projects. Tests abort/throw on failure in Release as well as Debug.

OOO had genuine compiler/link errors: ItemList owner and ContainerMenu target
are raw RefHandles; the pinned multi-runtime CrosshairPickData declares target
as an array; ContainerMenu::GetItemList is declared but not defined in the pinned
library. The code now resolves raw handles, uses the verified flat target offset
and accesses runtime menu data. Compile-time API/ABI assertions pin these facts.

Behavior fixes: refuse unrepresentable world-stack counts; reject input queued
for an older/undrawn prompt page; reject starts queued across save/new-game
transitions; cancel if the source's total item count changes before removal.

Both build scripts discover VS2022's installed CMake/CTest/vcpkg in an ordinary
shell, and refuse moved/incomplete project caches with an explicit diagnostic.
No dependency versions or generated dependency files were mass-edited. The PCH
string_view literal fix and DirectXTK-before-CommonLib imports are retained.
Build output retains compiler/link failures and successful retries separately.
Windows pthread feature probes reporting failure are expected while CMake
successfully discovers Windows Threads; they are not DLL build failures.

Binary inspection confirms the standard SKSE exports and no separately shipped
fmt/spdlog DLL requirement. MSVC runtime DLLs, including AVT's atomic-wait runtime,
are present in Windows System32. DLL loading inside Skyrim is not yet tested.

## Compatibility still requiring integration or gameplay checks

**These builds are not a fully integrated or gameplay-certified release.**

1. **Wintersun Offer remains disabled by default.** WorshipID is a Papyrus
   property, not a shrine-blessing inference. SetFavor synchronizes six derived
   globals and an actor value; it also handles the Elven Lamp. Updating only
   WSN_Favor_Global would be incorrect. A provider adapter must recheck worship
   at commit and respect the winning SDA-patched script. None is fabricated.
2. **Trade and Barter / SkyRem / Vokriinator pricing:** the neutral quote reads
   live fBarterMin/Max, Speech and modifier actor values, but does not evaluate
   all conditional perk entry points or merchant-specific conditions. The
   installed Trade and Barter readme explicitly documents independent buy/sell
   adjustments beyond the base barter settings. Exact overhauled pricing is
   not verified or claimed.
3. **Completionist/LOTD protection is not fully mapped.** Completionist.esp's
   FormLists contain fishing markers, shrines, excluded cells and notification
   sounds, not a universal treasure registry. Actual addon INIs include item
   FormIDs and multiline lists. Conservative built-in item protections and
   configured deny lists remain; craftability alone does not prove that a
   tracked collectible is disposable. Complete registry mapping is outstanding.
4. **OBody ORefit:** AVT preserves all personal/body morph keys. Its equipment
   bone-transform adapter cannot by itself remove outfit-dependent vertex
   refit sliders. A targeted ORefit adapter and a genuine unequipped comparison
   on a disposable save remain necessary; never clear every OBody/RaceMenu morph.
5. **Input/UI:** the hotkey guide assigns O to OBody and F10 to SKSE Menu Framework.
   The actual winning framework INI instead uses **double-press F8**, so that
   guide's F10 entry is stale. OBody ignores its key in ordinary menus but OOO's
   world-item use can conflict with OBody outside menus if its saved key is O.
   Its current saved Papyrus key cannot be established from the static guide.
   Alex selected menu-only OOO activation to preserve both mods' O bindings.
   OOO now defaults to AllowWorldItems=0 and requires full InventoryMenu or
   ContainerMenu at both key dispatch and action start. OBody's installed
   script ignores its key while these menus are open. No installed keys changed.
6. **UI modal isolation and layout** still require Skyrim tests with Nordic,
   widescreen, Auto Input Switch and gamepad/mouse. QuickLoot is not adapted:
   use full InventoryMenu/ContainerMenu; no claim is made that OOO can operate
   the QuickLoot selection. Combat and ordinary dialogue must stay available,
   while cinematic/OStim/crafting/photo-mode transitions need gameplay checks.
7. **AVT hooks/body effects:** the implementation checks its hook sites before
   patching and preserves held equipment, FEC replacement visuals and gore.
   Only an actual game test can establish coexistence with the entire enabled
   SKSE stack, late FEC replacements, guards and OBody refits. See TESTING.md.

Inspect `licentia-snapshot.json`, the build logs and each project's TESTING.md
alongside this report. Installing a built DLL is not evidence that it ran.
