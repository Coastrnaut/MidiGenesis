# Implementation Plan: Branch diff counts right

**Branch**: `fix/part-edit-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4161-mg-4161-branch-diff-counts-right/spec.md`

## Summary

1. `diffEnvelopes` (src/workspace/version_diff.cpp): after matching notes by number, pair each removed note with the
   first unpaired added note of equal content (track, start, duration, pitch, velocity, release velocity with 0 = 64,
   articulation, motif, lock); such pairs leave `notes` and go to the new `VersionDiff::renumbered`. `noteFields` adds
   `release_velocity`; the song list adds `setting:<name>` for each differing song setting, by the merge's rule (amended after the merge of MG-4159). `empty()` counts
   `renumbered`; `summary()` adds "Renumbered: N." only when N > 0.
2. `studio branch diff` (src/cli/studio/studio_branch.cpp) prints `counts.notes_renumbered`.
3. `mergeEnvelopes` (src/workspace/selective_merge.cpp): MG-4159 (merged in from combo/slot7-recheck 7bc02b7c97) owns
   it: a whole-song merge takes chords and sections like notes, names each chord or section left outside its scope
   `chord:<tick>` / `section:<bar>` (`outside_scope`), and takes every song setting by the `takeWhole` rule (else
   `both_changed` / `outside_scope`). This branch's own version of these changes was dropped for MG-4159's.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new (mg_core workspace, studio CLI family)

**Storage**: none new; stored projects are read unchanged | **Testing**: CTest, a Qt-free check driving the studio
command family on in-memory workspaces (the `studio branch diff` / `studio branch merge --dry-run` code of the CLI)

**Target Platform**: Windows x64 (record), Linux/macOS dev | **Project Type**: desktop app + CLI + Qt-free core

**Performance Goals**: pairing is O(removed x added) on unmatched notes only | **Constraints**: identical versions stay
empty; merges without such changes report as before; Qt-free core

**Scale/Scope**: 4 source files, 1 test file

## Constitution Check

II offline deterministic: pairing in note-number order. IV MIDI correctness: merge result unchanged. V proportionate: one
check per AC with planted faults. VI honest: nothing dropped silently. PASS before and after design.

## Project Structure

```text
include/midigenesis/workspace/version_diff.h   VersionDiff::renumbered
src/workspace/version_diff.cpp                  pairing, release_velocity, settings
src/workspace/selective_merge.cpp               left-out chords/sections, settings via takeWhole
src/cli/studio/studio_branch.cpp                notes_renumbered
tests/cli/studio/branch/mg4161_branch_diff_check.cpp, tests/core/CMakeLists.txt (core.mg4161.branch_diff)
```

**Structure Decision**: fix in place. merge_action.cpp (owned by another agent) is not touched.

## Complexity Tracking

None.
