# Repository snapshot

This Git working tree was imported from the latest matching source archive.
Use this repository for subsequent work. Absolute development-machine paths
in historical notes below describe the original build workspace, not a required
checkout location. No dependency/build caches were migrated. See ../README.md for
current installation/development instructions and ../CHANGELOG.md for version history.

# AVT 0.7.0 - November 1, 2026

Built from the supplied 0.6.0 source ZIP, which matched the development tree.
Full helmet hair repair now recognizes NIF 131/132/141 and head/neck 130/230,
repairs culled hairline ancestors, and rebuilds once for entirely missing hair.
Original partition flags are retained/restored; visible headgear and death-body
exclusions remain. See HAIR_REPAIR.md. Equipment and personal morphs are untouched.
VS2022 x64 Release builds; all five CTest suites pass. Generated MCM assets are
checked separately. These checks do not prove in-game appearance. Earlier build
and integration notes below are historical. No installed MO2 mod or save changed.

# Final Licentia NEXT integration â€” October 19, 2026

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


# Historical handoff (superseded where inconsistent)

# Windows continuation, October 19, 2026

Current fixed sources: C:\Users\Alex\ModDevelopment\ArmorVisibilityToggle and
C:\Users\Alex\ModDevelopment\OfferOrObliterate. Actual x64 Release DLLs now
compile/link with VS2022/MSVC 19.44. Eight CTest suites pass across both projects:
1,285 C++ checks plus 26 Windows build checks. See LICENTIA_COMPATIBILITY.md
and updated TESTING.md for exact evidence and remaining provider gaps.
OOO raw handles, crosshair ABI and missing ContainerMenu accessor link issues
were fixed. Build scripts discover bundled CMake/vcpkg and refuse moved caches.
Alex selected O/Shift+O only in full inventory/container menus by default;
AllowWorldItems=0 preserves OBody's gameplay O. Actual SKSE Menu Framework uses
double-press F8, despite the stale guide saying F10. No installed mod or save
was changed. Wintersun's winning tracker is from SDA Patch Hub SE. Offer remains
disabled; provider adapters and in-game validation are still outstanding.

# Original source handoff (historical)

Alex supplied ArmorVisibilityToggle-v0.4.0-source(1).zip as the authoritative
baseline on October 19, 2026. These projects are edited source, NOT Windows-built
binaries. The working copy was on a Linux service; it never had access to D:.
Use this local Windows environment to compile/test with the actual VS2022
Build Tools already installed under Program Files (x86). Output ZIPs go directly
to D:\zips, independently from source folders.

AVT source derives from the uploaded baseline, not an older cached archive.
Requirements: F10 hides selected visuals across all loaded actors/followers/dead
NPCs/newly loaded actors, retains real worn inventory and gameplay bonuses,
keeps actual held/equipped weapons visible. Existing MCM/IED leaf mesh suppression
and Miraak fix retained. 0.5.0 targets all guard helmets hiding heads; FEC charred
corpses disappearing; naked body shape must match genuine unarmored shape,
without outfit-imposed chest/body transforms. Persistent personal RaceMenu/OBody
morphs must not be cleared. Optional RaceMenu NiTransform v3 adapter removes only
hidden equipment's internal SDTA/HH_OFFSET overrides and preserves visible gear
metadata nodes. Check actual providers before extending this to scripted morphs.

OOO requirements recovered from Alex's other chat: O=Offer, Shift+O=Obliterate,
quantity selector, legal player/owned/free-container/follower inventories and
free-to-take world items; never stealing/pickpocketing. Block equipped/favorite,
quest, unique/treasured/Completionist-popup items. Top-left errors. More than
250 septims requires confirmation, Enter confirm, Tab/Esc cancel. Exact Offer
question: Are you sure you want to offer this item to <god>?
Item is permanently removed. Deity has unlimited gold. Must have aligned deity.
Unit payout floor(base neutral merchant sale * (1 + favor excess above 100%
+ 10% per aligned equipped deity item + half normal Speech/enchant bonuses)).
+0.1 percentage points favor per item whose unit payout exceeds 250; multiplying
cheap items into a big stack must not farm favor. Permit combat/follower dialogue;
exclude cutscenes. Modal itself pauses to choose safely.

OOO IS A PROTOTYPE with explicit pending integration:
- Religion was not identified (Alex answered Not sure). DO NOT assume vanilla
  shrine blessings imply chosen deity or invent favor. Inspect the active MO2
  profile/load order/mod plugin/scripts, identify Wintersun/Pilgrim/other provider,
  then connect active alignment, correct deity and writable persistent favor.
  Generic INI supports percentage globals and alignment spell/global; a provider
  using Papyrus properties/events requires a real adapter. Initial Offer is
  deliberately disabled, not silently simulated. Log lists candidate globals.
- Exact merchant-specific conditional perks are NOT implemented: current formula
  uses game barter settings, Speech, Speechcraft modifiers and explicit extra
  bonus. Implement correct provider/perk-aware pricing after identifying the
  installed economy overhaul and expected merchant reference conditions.
- Completionist/treasure popup registration has no universal vanilla API. Current
  implementation blocks unknowns/enchanted/named/ID-tagged items conservatively,
  supports configured protection FormLists and deny/allow lists. Inspect the
  installed Completionist/LOTD/unique provider before claiming complete coverage.
- UI is a new native IMenu loading the game's existing MessageBoxMenu movie and
  drawing custom text. Validate its modal input isolation and layout against the
  actual UI stack. Do not permit Enter to equip/take an underlying inventory item.
  No custom SWF, PEX or religion plugin is bundled.

Compilation has NOT run on Windows. Portable tests: AVT 30+34+32 = 96 checks,
OOO 28 checks. MCM ESP/SEQ/VMAD/INI/translation reproducibility checks pass.
First do both native Release builds and ctest; fix all compiler/link errors.
Then runtime-test all checklist items in TESTING.md on a disposable test save.
In particular test guard helmets, FEC charred/skeletonized and decapitated bodies,
SDTA/HH_OFFSET restore, actor load/unload, favor persistence, source-pane ownership,
quantity, protected instances, pricing changes and cancel behavior.
No elapsed time or prototype code review counts as an in-game test.

Build cache absolute paths: keep a project in one source location. If moved,
remove that project's build cache; do not replace version strings in generated
vcpkg/CommonLib files. Build.cmd recognizes an existing developer prompt and the
known BuildTools path. If discovery fails use VsDevCmd.bat -arch=x64 -host_arch=x64,
then powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\build.ps1.
Dependency overlay and string_view_literals PCH fix are from working AVT.

User prefers one next diagnostic command at a time. Continue coding within the
authorized two-mod scope; do not pretend access to another machine. Never
publish, send messages or overwrite installed MO2 mods during a running game.
