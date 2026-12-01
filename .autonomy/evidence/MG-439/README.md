# MG-439 Harmony lane: evidence

This was a worktree agent run on 2026-11-30, on top of MG-438 (fc9cd44).

## Red phase and builds

- `red-phase-build.log`: `harmony_lane_check` failed to link with LNK2019 (`keyName`, `keyAtBar`, `HarmonyLane::text` and others). The header, the core test and the panel test were written before the implementation.
- `configure.log`, `build-release.log`, `build-release-fix.log` and `build-release-converge.log`: Release (/W4 /WX) built with 0 warnings and 0 errors.
- The first full build failed to link `HarmonyLanePanel` because no moc file was generated for it. The files had been restored from the scratchpad with old timestamps, so Qt AUTOGEN considered its parse cache current. Deleting the autogen timestamp fixed it. This was a build-system artefact; no code changed.

## Release tests

`ctest-release-targeted.log`: 127/127 passed (final run, after convergence).

`core.harmony_lane` (Qt-free) covers:
- Lane positions on a 4/4 → 3/4 fixture match bar/beat values computed by hand. This includes "bar 5 beat 3" after the meter change.
- Lane metadata:
  - length in beats
  - the key in force, including the key change at bar 7 (1-based)
  - overlap and zero-length flags
  - time order for chords stored out of order
  - text for an empty lane
  - the bass shown for slash chords
- Each of the 7 edit kinds:
  - preview equals commit, and undo is exact
  - notes, tracks, sections and tempo stay byte-identical
  - the symbol edit follows the MG-111 rules: the Roman numeral is cleared and the region is returned
  - a span edit returns the union of the old and new regions
  - add and delete
  - lock and unlock
  - set key, replace key, set the song key at bar 1, and remove a key change
- Refusals: locked chords (symbol, span, delete), no change, bad symbol, bad position, bad length, bad key and unknown scale, a missing key change, and a new overlap.
- Stale references are refused when the referenced chord was deleted, when the index was forged with a matching fingerprint, when the chord moved or was re-symbolled, and after an unrelated song change. A fresh reference works. A changed song is refused at commit as a stale preview.

`test_harmony_lane_panel` (offscreen) covers:
- The MG-529 naming scan finds no defects, and the lane text is readable.
- Keyboard flow: select a chord, type a symbol, Preview (Space), then Commit (Space). The result equals the core preview, takes one undo step, and undo is exact.
- An outside edit that deletes an earlier chord drops the pending preview, keeps Commit disabled and refuses a commit. The selection survives by identity; the inspector shows the current symbol, and a fresh preview and commit work.
- A locked chord is refused with `harmony.locked`, and unlocking it works.

Regression covers all `core.*` (section_edit, track_ops, timeline_*), `test_core_model`, `regression.*`, `oracle.*`, `golden`, `test_project*`, `test_studio`, `test_edit` (MG-111), `test_section_edit_panel`, `test_track_manager_panel`, and all `ux.*`, `docs.*` and research tests. The UX inventory is unchanged because the panel adds no dialog.

## Core preset

`core-configure.log`, `core-build-debug.log` and `ctest-core-debug.log`: the Qt-free core preset passed 9/9.

## Other checks

- `arch-check.log`: clean.
- `research-check.log`: S572 added.
- `ux-capability-check.log`: 14 capability rows added for the undocked panel.

## Spec Kit

- Analyze: 0 critical and 0 high findings.
- Converge appended T015 (low: show the bass of slash chords), which is implemented and tested.
- Checklists are left unchecked for the lead: requirements.md 0/16, harmony-lane.md 0/18.

## Limitations

- The panel is not docked, and the lane is not yet drawn inside the timeline view (the lead integrates views).
- Chord timing is edited in whole beats.
- No user evidence is claimed.
