# MG-440 Motif lane: evidence

This was a worktree agent run on 2026-11-30, on top of MG-439 (f575531).

## Red phase and build

- `red-phase-build.log`: `motif_lane_check` failed to link with LNK2019 (`MotifRelation::label`, `MotifLane::occurrenceCount`, `MotifLane::text`). The header, the core test and the panel test were written first.
- `configure.log` and `build-release.log`: the Release build (/W4 /WX) had 0 warnings and 0 errors.
- The same Qt AUTOGEN stale-timestamp effect seen in MG-439 hid the new panel header. Deleting the autogen timestamp fixed it; it was a build-system artefact and no code changed.

## Tests

`ctest-release-targeted.log`: 132/132 passed.

`core.motif_lane` (Qt-free):
- The oracle is the MG-033 transform that was applied before `placeMotif`. A placement on two tracks yields exactly 3 occurrences with the expected tracks, times and positions:
  - original
  - inverted (the bass track)
  - transposed up 2 steps
- Every tagged note appears in exactly one occurrence, and no untagged note appears in any.
- A sequence of two repetitions splits into an original and a "transposed up 1".
- The key in force is used: G major after a key change gives "original".
- Exact labels are checked for transposed down 3, inverted, retrograde, retrograde inversion, augmented ×2, diminished ÷2, inverted + augmented ×3, and a fragment (first 3 of 4 notes).
- Unknown relations carry the right reason for:
  - an altered pitch (pitches do not match)
  - a changed duration (rhythm does not match)
  - a C# in C major (outside the scale)
  - a chord note at the same start (simultaneous notes, with 5 notes kept in one occurrence)
  - a motif id the song does not store (listed as "Unknown motif 'ghost'")
- A symmetric motif lists "also matches", and an empty provenance shows "lineage not stored in the song".
- Building the lane leaves the song byte-identical, and the output is deterministic.

`test_motif_lane_panel` (offscreen):
- The MG-529 naming scan finds no defects.
- The lane text shows stored and unknown motifs.
- The filter narrows the list to one motif.
- Pressing Down from the motif row onto its first occurrence emits `occurrenceActivated` with that occurrence's exact track, start (0) and end (2160).
- The panel is read-only (the song is byte-identical), and it rebuilds after a document change.

Regression: all `core.*`, `test_core_model`, `regression.*`, `oracle.*`, `golden`, `test_project*`, `test_studio`, the edit and section/track/harmony panel tests, the melody and generator tests, and all `ux.*`, `docs.*` and research tests. The UX inventory is unchanged (the panel adds no dialog).

## Other checks

- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: the Qt-free core preset passed 10/10.
- `arch-check.log`: clean.
- `research-check.log`: S573 was added (bibliographic record only).
- `ux-capability-check.log`: 4 capability rows were added.

## Spec Kit

- Analyze found one medium issue: the clarification about simultaneous notes contradicted the edge cases. It was resolved before implementing by keeping simultaneous notes in the occurrence and labelling it.
- During design, the data model was refined: stored motif degrees are tonic-relative, so transposition is octave-free.
- Converge appended T014 (low: contract signature), which is done.
- Checklists are left unchecked for the lead: requirements.md 0/16, motif-lane.md 0/16.

## Limitations

- Relations are exact transformations only, and every other case is labelled unknown.
- Untagged repetitions are not discovered.
- Lineage is the stored provenance text.
- The panel is not docked.
- No listening or user evidence is claimed.
