---

description: "Task list for MG-3073"
---

# Tasks: MG-3073 tonic ending, kept bars and pivot chord asserted

**Input**: spec.md, plan.md, research.md, quickstart.md in `specs/3073-mg-3073-additions-mg-206-eng/`

**Tests**: this feature is tests only (FR-001..FR-003).

## Phase 1: Setup

- [ ] T001 Confirm the existing `test_orch_harmony` cases build and pass in build/windows-msvc-ninja/Release (baseline)

## Phase 2: User Story 1 - tonic ending (P1)

- [ ] T002 [US1] Add slot `candidatesEndOnTonic` in tests/unit/test_orch_harmony.cpp: 8 candidates on the fixture, at least one; each last chord parses with root 7 (G), equals "G", `tonicEnding` true; with chord index 3 (bar 4, D) locked through the state each candidate keeps bar 4 = D, lists 4 as kept, has no ReviseChord on bar 4 and `tonicEnding` false

## Phase 3: User Story 2 - kept bars with their own reasons (P1)

- [ ] T003 [US2] Add slot `keptBarsHaveOwnReasons` in tests/unit/test_orch_harmony.cpp: planted MGL `HARMONY main { G | [ Em | C ] x2 | Am | C | D ; LOCK BAR 6 }` (sections A and B of 4 bars, same tracks as the fixture); without a hand lock bars 2-6 are kept and bar 7 is not; with chord index 6 (bar 7) locked bars 2-7 are kept and unchanged, none revised, the dry run on a private copy has no lock violation, and the rationale contains "bar 2 kept: lies inside a repeat group", "bar 6 kept: inside an MGL harmony lock range" and "bar 7 kept: holds a locked chord"

## Phase 4: User Story 3 - pivot chord (P2)

- [ ] T004 [US3] Add slot `modulationPivotChord` in tests/unit/test_orch_harmony.cpp: G major -> D major at bar 3 gives a non-empty pivot equal to the proposed harmony's bar 2, every pitch class of the pivot is in G major and in D major (scale intervals from each tonic); with chord index 1 (bar 2, Em) locked, bar 2 stays Em, 2 is in keptBars, the rationale names "bar 2", and bar 3 is still A

## Phase 5: Polish and verification

- [ ] T005 Build `mg_qt_tests` and run `ctest -R "^test_orch_harmony$"` through the tokens (quickstart.md)
- [ ] T006 Planted fault 1 (local, reverted): drop the tonic replacement of the last bar in src/orchestration/specialists/harmony_specialist.cpp; `candidatesEndOnTonic` fails
- [ ] T007 Planted fault 2 (local, reverted): drop the repeat-group reason in src/orchestration/specialists/harmony_specialist.cpp; `keptBarsHaveOwnReasons` fails
- [ ] T008 Planted fault 3 (local, reverted): drop the pivot edit in src/orchestration/specialists/harmony_specialist.cpp; `modulationPivotChord` fails
- [ ] T009 Confirm no change in src/, fixtures or goldens; commit tests/unit/test_orch_harmony.cpp

## Dependencies

T001 → T002 → T003 → T004 (same file) → T005 → T006..T008 → T009.

## Implementation Strategy

US1 and US2 (P1) first, then US3; one commit after verification.
