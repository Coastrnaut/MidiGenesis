---
description: "Task list for MG-2628"
---

# Tasks: Lossless decompile of a pickup and of overflow lanes through MIDI (MG-2628)

**Input**: specs/2628-mg-2628-extends-mg-665-lossless-decompile-of-same-pitch-overlapping/ (spec, plan, research, data-model, contracts, quickstart)

**Tests**: requested by the spec (FR-006, FR-007); written first.

## Phase 1: Setup

- [X] T001 Add `bool readPickup = true;` to `DecompileOptions` in include/midigenesis/mgl/decompiler.h with a comment: false gives the MG-665 output (test seam, planted fault; no CLI option)

## Phase 2: Foundational

- [X] T002 Name the existing evidence for AC-3..AC-5 (RR10-0007, codex-wave-027:41, R-IDEA-30804) in specs/2628-mg-2628-extends-mg-665-lossless-decompile-of-same-pitch-overlapping/evidence/covered.md, with the tests that cover them

## Phase 3: User Story 1 - pickup read back as PICKUP (P1) MVP

**Independent test**: `backlog.r8_355.ac02`

- [X] T003 [P] [US1] Write tests/cli/mgl_decompile_pickup_mg2628.cmake (first line `cmake_minimum_required(VERSION 3.25)`): a planted plan with `PICKUP 1/4`, bar-0 notes, a tempo and two sections; compile to .mgproj and .mid; decompile both with the CLI; require a `PICKUP 1/4` line, no `GAP_` section, no bar-0 METER line; recompile at the same seed and compare note events by decompiling both MIDI files with `--notes --json` and comparing their note lists, plus the meter and tempo lines; print `backlog.r8_355.ac02: OK`
- [X] T004 [US1] Register `backlog.r8_355.ac02` in tests/mgl/CMakeLists.txt next to cli.mgl_decompile_overlap (PASS_REGULAR_EXPRESSION, TIMEOUT 300) and add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it
- [X] T005 [P] [US1] Add a pickup step to tests/core_standalone/mgl_r6_decompile_overlap_check.cpp: compile the planted pickup plan, decompile with readPickup true (PICKUP present, no filler, notes/meters/tempos equal after recompile) and with readPickup false (planted fault: the old GAP_ shape, so the AC-2 check would fail); also a non-pickup score with a short first bar inside a section stays on the old path
- [X] T006 [US1] Implement pickup detection and bar mapping in src/mgl/decompiler.cpp per plan.md Design 1-3 (probe timeline must rebuild the exact meter map; sections from score bar 1; patches BARS 0..totalBars-1 for tracks and overflow lanes)

## Phase 4: User Story 2 - overflow lanes through MIDI (P2)

**Independent test**: `mgl.r6_decompile_overlap_lossless`

- [X] T007 [US2] Add a MIDI-route step to tests/core_standalone/mgl_r6_decompile_overlap_check.cpp: decompile the planted overlap fixture with lanes, compile, write SMF, read back, check original track names and order, fold `<name>_overlap*` tracks by name, compare per-track sorted (start, duration, pitch, velocity) with the original; planted faults: one note removed and one note added each give a difference

## Phase 5: Polish

- [X] T008 Build `midigenesis` and `mg_core_tests` through the build token and run quickstart.md's regex (feature tests plus mgl.decompile, cli.mgl_decompile_overlap, cli.mgl_import, cli.mgl_plan_level_roundtrip, cli.mgl_lint_summary_mg1723); record results in specs/2628-mg-2628-extends-mg-665-lossless-decompile-of-same-pitch-overlapping/evidence/tests.md
- [X] T009 Run governance.interface_index and governance.r6_test_honesty (add an honesty entry if the new test needs one) and governance.cmake_script_policy

## Dependencies

T001 before T005/T006; T003/T005 (tests) before T006; T007 independent of T006 except the shared file with T005 (do T005 then T007); T008 after all; T009 last.

## Parallel examples

T003 and T005 touch different files and can be written together.

## Implementation strategy

MVP is US1 (AC-2, the open ask). US2 closes the MG-665 residual.
