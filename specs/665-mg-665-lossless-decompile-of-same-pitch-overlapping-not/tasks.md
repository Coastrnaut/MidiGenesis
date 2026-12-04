---
description: "Task list for MG-665 (R6-224) lossless decompile of same-pitch overlapping notes"
---

# Tasks: Lossless decompile of same-pitch overlapping notes

**Input**: Design documents from `specs/665-mg-665-lossless-decompile-of-same-pitch-overlapping-not/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/decompile-overflow-lanes.md, quickstart.md
**Tests**: required (test-first). Named tests: `mgl.r6_decompile_overlap_lossless`, `mgl.decompile`.

## Phase 1: Setup

- [X] T001 Copy the X8 plans byte-for-byte from `.autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/mgl/local-llm-tools_P012_2026.mgl` and `local-llm-tools_P025_7.mgl` to `tests/fixtures/r6_decompile_overlap/x8/` and record source path, seed and sha256 in `tests/fixtures/r6_decompile_overlap/x8/SOURCES.md`
- [X] T002 [P] Write the planted overlap composition `tests/fixtures/r6_decompile_overlap/planted.json` (track LEAD: partial overlap, equal start, contained note, triple overlap needing 2 lanes, exact duplicate, a CC and a bend; track `LEAD_overlap` already present without overlaps; track BASS with overlaps; track PAD without overlaps)

## Phase 2: Foundational (API surface, no behaviour)

- [X] T003 Declare `OverflowLane {name, track}`, `DecompileResult::overflowLanes`, `RoundtripOptions {keepOverlaps}`, the `roundtripProjection(c, options)` overload and `foldOverflowLanes(compiled, result)` in `include/midigenesis/mgl/decompiler.h`; add the lossless projection option and the fold helper in `src/mgl/decompiler.cpp` (decompile behaviour still drops overlaps)

## Phase 3: User Story 1 - Decompiling a score with same-pitch overlaps keeps every note (P1)

**Goal**: no note event lost or added on overlap inputs; inputs without overlaps unchanged.
**Independent test**: `ctest --preset windows-msvc-release -R "^mgl\.r6_decompile_overlap_lossless$"`.

### Tests (write first, see them fail)

- [X] T004 [US1] Write the Qt-free test program `tests/core_standalone/mgl_r6_decompile_overlap_check.cpp` covering AS1 (planted fixture lossless after decompile, format, parse, compile, fold), AS2 (both X8 plans compiled with seeds 2026 and 7, overlap count > 0 each and 8 in total, lossless roundtrip with the same seed), AS3 (exactly one `mgl.decompile.overlap`, severity note, count, every lane name in the message, no "dropped"), AS4 (lane role/channel/program equal to the original, lanes hold notes only, no same-pitch overlap inside any compiled track), AS5 (no-overlap inputs: the planted PAD-only composition and `compile/reference.mgl` compiled with seed 4 give no lane, no overlap diagnostic and plan text byte-identical to golden files `tests/fixtures/r6_decompile_overlap/no_overlap_pad.expected.mgl` and `no_overlap_reference.expected.mgl` written by the program's `--write-golden` mode on the pre-change build in T005), AS7 (lanes after all original tracks, `overflowLanes[i].track` correct, fold gives one track per original) and AS8 (lossless comparison detects one removed and one added note; the default projection still drops overlaps); prints `mgl_r6_decompile_overlap_check: OK`
- [X] T005 [US1] Register `mgl.r6_decompile_overlap_lossless` (program linking mg_core only, args `${MG_FIXTURE_DIR}`, PASS_REGULAR_EXPRESSION `mgl_r6_decompile_overlap_check: OK`) and `mgl.decompile` (alias running the existing `test_mgl_decompiler` binary, Qt builds only) in `tests/mgl/CMakeLists.txt`; re-run `cmake --preset windows-msvc`; build Release; run the named tests and write the no-overlap golden files with `--write-golden` on this pre-change build, commit them, and record that `mgl.r6_decompile_overlap_lossless` fails (overlaps dropped)

### Implementation

- [X] T006 [US1] Implement lane assignment in `src/mgl/decompiler.cpp`: per pitch and lane `busyUntil`; a representable note goes to the first lane with `start >= busyUntil`, else a new lane; lane 0 notes emitted exactly as before; unrepresentable notes counted as before and occupy no lane
- [X] T007 [US1] Emit lane tracks in `src/mgl/decompiler.cpp` after all original tracks: names from the track `Names` allocator, base `<plan track name>_overlap` ("valid unique MGL identifier, base `<plan track name>_overlap`, allocator suffix `_2`, `_3`, ... on collision"), same role/channel/program, one PATCH bars 1..total with `note` ops only; fill `DecompileResult::overflowLanes`
- [X] T008 [US1] Change `mgl.decompile.overlap` in `src/mgl/decompiler.cpp` to severity note with message `<n> same-pitch overlapping note(s) were moved to overflow lane track(s) <lanes>` and the new hint; keep code, report order and first path
- [X] T009 [US1] Build Release and run `mgl.r6_decompile_overlap_lossless` until it passes

## Phase 4: Existing suite (`mgl.decompile`, AS6)

- [X] T010 [US1] Update `tests/unit/test_mgl_decompiler.cpp`: the `roundtrip` helper folds overflow lanes and compares lossless projections; richRoundtrip/richPlanText/richReport expectations carry an MG-665 version note
- [X] T011 [US1] Update `tests/fixtures/mgl/decompile/rich_composition.expected.mgl` and `tests/fixtures/mgl/decompile/expected_report.json` for the LEAD overflow lane and the overlap note severity, with an MG-665 version note (fixture README or the test comment)
- [X] T012 [US1] Run `mgl.decompile` and `test_mgl_decompiler`, `core.mgl_standalone`, `test_mgl_robustness`, `cli.mgl_` until green

## Phase 5: Polish and evidence

- [X] T013 Merge main (commit at once), Release build, test-count check `ctest --preset windows-msvc-release -N -R "^(mgl\.r6_decompile_overlap_lossless|mgl\.decompile)"` = Total Tests: 2, run the named tests
- [X] T014 Full Release ctest `ctest --preset windows-msvc-release -j 8` at below-normal priority; rerun load-related timeouts alone; core-release build/tests skipped (B6, gate covers)
- [X] T015 Write evidence under `.autonomy/evidence/MG-665/<stamp>/` (named-tests.log, count-check.log, full-release-ctest.log, fixtures.sha256, manifest.json with command, exit code, log sha256, revision)
- [X] T016 Checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`), slot clean, final P9 report

## Dependencies

T001, T002 -> T004; T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010/T011 -> T012 -> T013 -> T014 -> T015 -> T016.

## Parallel opportunities

T001 and T002 (different fixture files). Everything else touches `src/mgl/decompiler.cpp` or depends on its build.

## Implementation strategy

MVP = Phase 3 (lossless decompile with the new test green); then the existing suite update, then evidence.
