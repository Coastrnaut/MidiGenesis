---
description: "Tasks for MG-2704 album duplicate guard controls"
---

# Tasks: Album near-duplicate guard controls (MG-2704)

**Input**: Design documents from `specs/2704-mg-2704-extends-mg-746-album-near-duplicate-guard-with-intended-reus/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/album-duplicate-controls.md

**Tests**: requested by the spec (core.album_dup_controls, cli.album_dup_controls).

## Phase 1: Setup

- [ ] T001 Confirm src/CMakeLists.txt globs src/analysis/**/*.cpp so the new unit needs no list edit (re-run `cmake --preset windows-msvc-ninja` after adding the file)

## Phase 2: Foundational

- [ ] T002 Declare `DupProbeKind`, `DupControlsReport` (palette, baseline, probes, miss_rates, mask, unrelated_copy; fields per data-model.md, "numbers rounded to 6 places", "null when count 0"), `dupProbe()`, `albumDuplicateControls()` and `albumDuplicateControlsJson()` in include/midigenesis/analysis/album_duplicate_controls.h (schema `mg.album.duplicates.controls/1`, version `mg-2704/1`)

## Phase 3: User Story 1 - probes and miss rate (P1) MVP

**Goal**: every measured song gets transpose, time_scale and mode_change probes judged by the unchanged guard.
**Independent test**: core.album_dup_controls probe section on main-01..04.

- [ ] T003 [US1] Implement `dupProbe()` (transpose +5 clamped 0..127; time_scale onsets/durations x2 and sections x2; mode_change by the initial key, major: tonic+4/+9/+11 down 1, else tonic+3/+8/+10 up 1; pitched tracks only) in src/analysis/album/album_duplicate_controls.cpp
- [ ] T004 [US1] Implement probe rows: two-song album {source, probe}, no motifs, `albumDuplicates`, outcome caught/missed/probe_unchanged/not_applicable, flag kinds and representations, miss rates per kind (probe_unchanged counted as missed) in src/analysis/album/album_duplicate_controls.cpp
- [ ] T005 [US1] Add `--controls` (boolean param) to src/cli/studio/studio_album_duplicates.cpp: default output untouched, `controls` key only when set; params and output schema updated

## Phase 4: User Story 2 - baseline (P2)

- [ ] T006 [US2] Implement the baseline over clear pairs (count, median with even-count mean, max; unknown skipped) and flag margins (null when the baseline is empty) in src/analysis/album/album_duplicate_controls.cpp

## Phase 5: User Story 3 - palette (P2)

- [ ] T007 [US3] Implement palette rows per album pair (shared, only_a, only_b ascending GM programs of pitched tracks with notes, drum presence, overlap = shared/union or null) in src/analysis/album/album_duplicate_controls.cpp

## Phase 6: User Story 4 - mask specificity (P3)

- [ ] T008 [US4] Implement mask rows (removed = notes before - notes after the MG-746 mask; inside = notes of declared whole uses found by onset and pitch; mask_exact) and the unrelated-copy control (first span, over the pitched tracks in order, of the first measured song with no masked note, at least 16 notes and at least 8 distinct elements in a representation with a span threshold, copied at the same ticks into a new track of a copy of the second measured song, guard run with the album motifs) in src/analysis/album/album_duplicate_controls.cpp
- [ ] T009 [US4] Implement `albumDuplicateControlsJson()` with the statement and the initial-key note in src/analysis/album/album_duplicate_controls.cpp

## Phase 7: Tests

- [ ] T010 [P] Write tests/r6/autonomy/album_duplicates/album_dup_controls_check.cpp: main-01..04 album; transpose and time_scale 100% caught, mode_change miss rate printed; palette and baseline hand-checked on a small built album; planted faults rejected (identity probe -> probe_unchanged and missed; a flagged pair counted in the baseline -> margin check fails; a mask removing one extra note -> mask_exact false; unrelated copy masked away -> missed); one-song album (probes run, palette and baseline empty) and a drums-only song (not_applicable); rerun byte-identical; under 60 s; register core.album_dup_controls in tests/core/CMakeLists.txt
- [ ] T011 [P] Write tests/r6/autonomy/album_duplicates/album_dup_controls.cmake: real midigenesis_ws; default output has no `controls` and equals a second default run; `--controls` adds schema mg.album.duplicates.controls/1 with 3 probe kinds, outcome unchanged; album head token and order equal before and after `--controls` (read-only); rerun byte-identical; source check (no near-literal mechanism words outside comments in the new files); register cli.album_dup_controls in tests/cli/CMakeLists.txt

## Phase 8: Polish

- [ ] T012 Regenerate the interface index and CLI reference goldens touched by the new param (tests/resources/generated/reference/...), honesty-reasons and core-step dropped rows if needed; run mg_repo_check cmake-script-policy
- [ ] T013 Build mg_core_tests, midigenesis_ws, midigenesis_studio_core; run `ctest -R "^(core\.album_dup_controls|cli\.album_dup_controls|core\.r6_album_dup_(guard|mask)|cli\.r6_album_duplicates|governance\.(interface_index|r6_test_honesty))$"`

## Dependencies

T001 -> T002 -> T003..T009 (same file, sequential) -> T010, T011 [P] -> T012 -> T013. US1 is the MVP; US2-US4 add sections to the same report.

## Parallel example

T010 and T011 touch different files and can be written together once T009 is done.

## Implementation strategy

MVP = US1 (probes) behind `--controls`; then baseline, palette, mask; then tests and goldens.
