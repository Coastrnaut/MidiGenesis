# MG-438 Track management: evidence

This was a worktree agent run on 2026-11-30, on top of MG-437 (commit 39fc267).

## Red phase and build

`red-phase-build.log`: `track_ops_check` failed to compile with C2039 (`'group': is not a member of 'mg::Track'`). The test and the header were written first.

`configure.log`, `build-release.log`, `build-release-2.log` and `build-release-fix.log`: Release builds (/W4 /WX) with 0 warnings and 0 errors. The second build re-ran the glob so that it picked up the panel test. The fix build is described under "Bugs found by the tests".

## Targeted and regression tests

`ctest-release-targeted.log`: 126/126 passed.

`core.track_ops` (Qt-free) covers:
- No existing identity changes, and undo is exact through `UndoHistory` for every operation.
- Rename: names are trimmed and validated, and a rename that changes nothing or targets a locked track is refused.
- Move: the position is clamped, a move that changes nothing is refused, and moving a locked track is allowed.
- Group: set, list and clear. Clearing restores the exact song bytes, groups survive a JSON round trip, and songs without a group have no `"group"` key.
- Removal protocol: refused when the confirmation is missing, belongs to another track, is stale, or the track is locked. Removal followed by undo is exact.
- A removed identity is never reissued, even after a save/load round trip.
- Removing the last track is allowed.
- Channel choice: drums go on channel 10. When all channels are used, the least-used one is shared and a notice says so.
- 20 adds produce unique, increasing identities.
- Instrument: a locked track, an unchanged program and an invalid program are refused.
- Colour: a low-contrast colour (`#FEFEFE` on light) and a malformed colour are refused and leave the layer model unchanged. An accepted colour is stored by identity, and nullopt resets it.

`test_track_manager_panel` (offscreen):
- The MG-529 naming scan reports no defects.
- By keyboard: rename, move up (the selection follows the identity), group and instrument (1-based GM number). That is 4 undo steps, identities are unchanged, and undoing all 4 restores the song exactly.
- Removal: cancel leaves the song unchanged. Confirm removes the track in one undo step, and undo is exact. The confirmation text names the track and its 3 notes.
- A locked track is refused before the dialog is shown.
- A low-contrast colour is refused with a "too little contrast" reason. A good colour is stored in the layer model and never in the song. The palette reset works.
- Adding a track reconciles the layer model.

Regression: all `core.*` suites (including `core.section_edit`), `test_core_model`, `regression.*`, `oracle.*`, `golden`, `test_project*`, `test_studio`, `test_edit`, `test_mixer`, `test_export`, `test_section_edit_panel`, and all `ux.*`, `docs.*` and research tests. The existing fixture hashes and regression outputs are unchanged, because the `group` key is written only when it is set.

## UX inventory

The removal confirmation dialog adds a `QMessageBox` that the MG-302 inventory scan detects. I regenerated the inventory with `python -I scripts/ux_inventory.py generate` (menus 8, actions 40, docks 16, controls 199, dialogs 20). I also added 18 capability-map rows for the undocked panel controls (`ux-capability-check.log`).

## Bugs found by the tests

The first ctest run under parallel load hit an intermittent SEGFAULT in `core.track_ops`. The cause was in the test itself: it built a `std::set` from `begin()` and `end()` of two different temporary vectors, which is undefined behaviour. I fixed it by building the set from one named vector. Afterwards there were 20 clean direct runs, and the 126/126 ctest run above.

## Core preset, architecture and research

`core-configure.log`, `core-build-debug.log` and `ctest-core-debug.log` cover the Qt-free core preset.

`arch-check.log` is clean. `research-check.log` records that S571 was added and that S505 now also informs MG-438.

## Spec Kit

Analyze found 0 critical and 0 high issues. Converge found nothing to add. The checklists are left unchecked for the lead: requirements.md is 0/16 and track-management.md is 0/21.

## Limitations

- The panel is not docked.
- Colours are view preferences and are not covered by song undo, by design. "Palette colour" reverts them.
- Groups are flat labels, with no routing.
- No user evidence is claimed.
