# Changelog

## 0.7.0

- Corrected hidden-helmet hair detection for NIF partitions 131/132/141 and head/neck 130/230; these are not ordinary armor slot numbers.
- Restored culled hairline ancestors and requested a one-time rebuild when configured hair geometry was missing after helmet loading.
- Retained/restored original partition visibility flags when equipment is shown again.
- Preserved visible headgear, naturally bald actors, replacement death bodies and dismembered-head exclusions.
- Added regression coverage for hair/partition mapping and restoration rules.

## 0.6.0

- Reloaded MCM categories and refresh interval during recurring visibility sweeps.
- Continued scene updates while the game is paused, so changes can apply while the Journal/MCM remains open.
- Retained 0.5.0's head, death-body and outfit/body protections.

## 0.5.0

- Expanded guard/full-face helmet coverage using actual worn inventory and ARMO/ARMA masks; restored suppressed FaceGen ancestors.
- Protected FEC and identified replacement death-body armor and avoided applying living-head repair to these actors.
- Rebuilt natural body/skeleton geometry on visibility changes.
- Added optional RaceMenu NiTransform v3 handling for equipment-owned internal bone overrides while preserving personal morphs and kept-equipment overrides.
- Integrated OBody's public outfit-only ORefit API, live readiness and winning fitting rules without clearing personal body presets.
- Hid mesh geometry beneath IED attachments instead of competing with IED's root visibility flags.
- Added Windows tool-discovery/cache guards and expanded compatibility/policy checks.

## 0.4.0

- Added the SkyUI/MCM Helper configuration page, category checkboxes, keyboard rebinding and configurable scene-refresh interval.
- Added categories for armour, accessories, tools, stowed weapons/shields and belt items/holders.
- Added full-face helmet/head reconstruction support, including the Miraak mask case.
- Classified explicitly protective shoulders/pauldrons as armour rather than relying only on decorative slots.
- Added IED attachment recognition and filtering, keeping actual held equipment visible.
- Added generated ESL-flagged MCM registration ESP, SEQ, defaults and translations; follow-up corrected page translation-key collisions.

## 0.3.0

- Improved Windows build/toolchain discovery, installer guidance and dependency setup.
- Added a local CommonLib port overlay fixing the renamed upstream download URL/checksum while retaining the pinned revision.
- Made the installation ZIP output location explicit and configurable.
- Kept the 0.2.0 global rendering-only behavior; the versioned plugin diff contains version/log changes rather than a new hiding algorithm.

## 0.2.0

- Replaced the player-only proxy-item technique with native worn-armor rendering interception.
- Extended the toggle to followers, NPCs and other loaded actors; newly loaded actors inherit the current global state.
- Kept original equipment instances, slots, enchantments, tempering and gameplay bonuses equipped instead of substituting duplicate armor.
- Preserved logical worn masks while separating head/hair rendering behavior.
- Added persistent global visibility state through SKSE serialization and policy checks.

## 0.1.0

- Initial player-only F10 proof of concept for hiding major head/body/hands/feet gear.
- Temporarily unequipped real armor and used runtime invisible proxy armor; a second toggle restored the original equipment.
- Left weapons and accessory-only pieces outside the hiding scope.
- Documented lack of save persistence, instance-data limitations and restrictions on outfit/save changes while hidden.
