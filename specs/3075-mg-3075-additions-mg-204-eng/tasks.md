---

description: "Task list for MG-3075"
---

# Tasks: MG-3075 static-harmony finding and commentary limit asserted

**Input**: spec.md, plan.md, research.md, quickstart.md in `specs/3075-mg-3075-additions-mg-204-eng/`

**Tests**: this feature is tests only (FR-001..FR-003).

## Phase 1: Setup

- [X] T001 Confirm the slot builds `mg_qt_tests` with the existing `test_orch_theorist` passing (baseline) in build/windows-msvc-ninja/Release

## Phase 2: User Story 1 - held chord reported only past the limit (P1)

**Goal**: AC-1. **Independent test**: `test_orch_theorist` slot `staticHarmonyFinding`.

- [X] T002 [US1] Add slot `staticHarmonyFinding` in tests/unit/test_orch_theorist.cpp: fixture at `staticBars` 1 gives exactly two `theory.static_harmony` findings at bars 9 and 13 on chord C, Info severity, explanation contains "held for 2 bars" and "bars 9-10" / "bars 13-14"; warning count equals the default review's; `staticBars` 2 and default 8 give none
- [X] T003 [US1] In the same slot, plant inline MGL holding one chord for 9 bars (finding at bar 1, "held for 9 bars", "bars 1-9") and for 8 bars (none) under the default limit, in tests/unit/test_orch_theorist.cpp

## Phase 3: User Story 2 - over-long commentary refused (P2)

**Goal**: AC-2. **Independent test**: `test_orch_theorist` slot `commentaryLengthLimit`.

- [X] T004 [US2] Add slot `commentaryLengthLimit` in tests/unit/test_orch_theorist.cpp: scripted mock commentary of 600 ASCII bytes kept unchanged with mock provenance; 601 bytes gives empty commentary, offline provenance, fallback reason "invalid commentary", findings identical to the review without a provider

## Phase 4: Polish and verification

- [X] T005 Build `mg_qt_tests` through the build token and run `ctest -R "^test_orch_theorist$"` through the test token (quickstart.md)
- [X] T006 Planted fault 1 (local, reverted): skip the static-harmony loop in src/orchestration/specialists/theorist.cpp; `staticHarmonyFinding` fails
- [X] T007 Planted fault 2 (local, reverted): drop `s.size() > 600` in src/orchestration/specialists/theorist.cpp; `commentaryLengthLimit` fails
- [X] T008 Confirm `git diff` shows no change in src/, tests/fixtures/ or any golden; commit tests/unit/test_orch_theorist.cpp

## Dependencies

T001 → T002 → T003; T004 independent of T002/T003 (same file, so sequential edits); T005 after T003 and T004; T006, T007 after T005; T008 last.

## Implementation Strategy

US1 is the MVP (AC-1); US2 completes AC-2. Both land in one commit after T005-T007.
