# AVT 0.7.0 verification

The VS2022 x64 Release build and all five CTest suites pass, including NIF hair
partition ID regression cases. The generated ESP/SEQ/MCM assets are also checked.
No in-game test has been performed. Test on a disposable save:

1. Compare normal hair with a truly unequipped full helm, then equip it and toggle
   AVT off/on. Repeat with hoods, guard helmets, Miraak and hairline/long-hair styles.
2. Test the player, followers and NPCs already wearing helmets when loading a cell
   or save. Full hair and hairline must return after the hidden-gear rebuild.
3. Show armour again; helmet hair clipping must not persist. Repeat toggles and
   visible-accessory changes. Naturally bald actors should stay bald.
4. Check FEC replacement bodies and decapitated/eaten corpses retain their existing
   appearance. Verify actual equipped gear, body morphs and bonuses remain intact.

Older validation and provider notes follow.

# Final Licentia NEXT integration — October 19, 2026

Authoritative development workspace: D:\SkyrimModding\ModDevelopment.
C:\Users\Alex\ModDevelopment is only a compatibility junction for existing CMake caches.
All 15,123 migrated files were SHA256 verified. Development notes belong on D:.
Skyrim remains running at Alex's request. No installed mod, active profile, or save was changed.
Install the finished binary ZIPs with MO2 after exiting the game; preserve existing MCM settings.

## Implemented behavior

AVT uses the OBody NG 4.4.3 public API and winning ORefit JSON rules. Hidden covering
equipment removes only outfit OClothe adjustments; personal OBody/RaceMenu morphs remain.
Visible forced-fit pieces retain their adjustments. Restoring uses the current worn outfit,
not a cached outfit. Provider readiness gates changes and defers restoration while busy.
Invalid distribution JSON disables this adapter and logs the problem. FEC replacement
actors remain excluded. Real equipped armor, bonuses, and held weapons stay equipped.

OOO defaults to O/Shift+O in full inventory/container menus, preserving gameplay O for
OBody. QuickLoot is not supported. Active OStim scenes block destructive actions.
Quest, equipped, favorite, identified unique, named/enchanted instances, keys and books
remain protected. Unknown noncommodity objects are conservatively refused.
Completionist tracking is not treated as rarity: common tracked items can have surplus
copies processed while one needed copy is reserved. Player inventory and four actual
museum storage references are checked for retained copies. Museum storage itself is
protected. Ever-collected flags are not mistaken for physically donated objects.

The generated catalogue has 12,789 validated roots/items: 251 unique, 12,471 tracked,
63 museum lists and four storage references. Nested and dynamically added list entries
are evaluated at runtime. Ninety-eight stale addon references are excluded and listed
in the packaged provenance JSON. Rebuild the catalogue after modlist changes.
Missing/malformed active catalogue entries fail closed.

Offer auto-detects the actual Wintersun worship tracker and uses a compiled Papyrus
bridge to its SetFavor function, updating derived globals and the cumulative favor
ledger while respecting its cap and Elven Lamp scaling. Session/worship changes reject
stale rewards. The bridge's native session function is declared in the shipped PEX.
Nine vanilla Divine amulets are mapped automatically; additional deity-specific gear
requires explicit [DeityItems] configuration. Devotee transitions remain on Wintersun's
normal update schedule. Inventory removal and asynchronous Papyrus reward are not an
atomic transaction: a late provider failure is logged and can prevent favor delivery.

Pricing uses live barter settings and a fixed neutral Whiterun general-goods profile,
with half of the combined multiplicative Speech/enchantment/potion uplift. This is a
Belethor-like baseline, not an exact live Belethor quote: merchant-specific race,
relationship, quest, location and conditional perk entry points are not evaluated.
Value triggers confirmation rather than defining rarity. Existing quantity, confirmation,
source-count and load-session guards remain in place.

## Validation and limits

Both x64 Release SKSE DLLs are built with VS2022/MSVC 19.44 against the pinned CommonLib.
AVT has five CTest suites; OOO has five. Coverage includes 1,405 C++ checks,
26 Windows build preflight checks, and six Python catalogue-parser cases.
Build/compile evidence is in avt-integration-final.log and ooo-release-final.log.
Tests cover confirmation races, signed stack counts, numeric overflow/nonfinite inputs,
barter interactions, copy reservations, worship bounds, menu conflicts and ORefit policy.
The native Papyrus bridge compiles with the installed compiler. Binary ZIP verification
checks AMD64, SKSE exports/imports, source/config/DLL bytes, bridge and catalogue payloads,
and excludes provider compile stubs. Source ZIPs include reproducible build tools.

Real build errors fixed include pinned handle/accessor ABI mismatches, an OStim faction
rank signature mismatch, and a Papyrus native binding that otherwise required an absent
PEX. Regular-shell tool discovery and moved-cache/staging guards remain enabled.

These checks do not prove gameplay behavior. After installation, test F10 hide/restore
with forced and excluded outfits, outfit changes while hidden, dead/FEC actors, save/load,
OBody changes, common-item duplicates versus museum needs, protected stack instances,
deity switching, favor near its cap, and high-value cancellation in a disposable save.
No gameplay validation was performed while the existing Skyrim session stayed running.


# Historical test notes

# AVT 0.6.0 validation

Windows update, October 19, 2026: actual Release DLL compiled and linked using
VS2022/MSVC 19.44.35229. Five CTest suites pass: the original three policy suites,
182 additional Licentia edge checks, and 13 Windows build preflight checks.
New tests cover strict IED nodes, light-plugin IDs, head-slot overlap, corpse
head exclusions and personal/visible-equipment transform protection. The build
preflight recovers bundled CMake/CTest from an ordinary shell and rejects moved
or incomplete caches without rewriting them. No in-game validation performed.
The historical Linux-only findings below describe the original source handoff.

Completed here: 30 base slot checks; 34 category checks; 32 appearance policy
checks; generated ESP/SEQ/VMAD, MCM JSON/translation and INI binding checks.
Native APIs reviewed against CommonLib commit
8593e41c1f780b5b16b227f4f62e574d01e0ac3d and RaceMenu NiTransform v3 declarations.
The uploaded 0.4.0 baseline retains its mesh-leaf IED/MCM fixes.

Windows/MSVC build, DLL linking, native callbacks, runtime/body-provider
compatibility and performance are NOT verified in this Linux environment.
The user confirmed a prior 0.4.0 build and Miraak/weapon behavior.

Runtime acceptance:
1. Build and install the ZIP; enable ArmorVisibilityToggle.esp. Check log 0.6.0
   and RaceMenu adapter connection. Keep only one installed AVT DLL.
2. Toggle with Solitude, Markarth and every other city guard helmet. Repeat
   with Miraak, a circlet, different races and hair/head combinations.
3. Kill enemies with FEC fire effects while hidden. Check charred replacement
   bodies stay visible and lootable; living head must not appear through them.
   Repeat toggle, save/load and cell unload/reload with charred/skeletonized,
   frozen, normal and decapitated corpses. Verify effects are not erased.
4. Compare body shape against genuinely unequipping chest armour on a test
   save. Test TAWOBA breastplates, high heels, NPC OBody presets, and visible
   accessories. Toggle both ways; normal outfit transformations must return.
5. Enter a new cell while hidden and load a save previously made in armour.
   The new actor's native body/personal morphs must be preserved.
6. Check IED displays remain hidden without flashing, and drawn/sheathed
   genuinely equipped weapons remain visible. Exercise all category controls.
7. Any script-created persistent body morph that still reshapes naked geometry
   needs that mod's explicit adapter; do not clear all actor morphs as a workaround.
