# Tasks: MG-511 Comparison journey

**Input**: spec.md, plan.md, data-model.md, contracts/comparison-journey.md, research.md, quickstart.md
**Tests**: required (test-first). Optional real validation (owner walkthrough and listening) is separate and not claimed.

## Phase 1: Setup

- [X] T001 Register source S906 and docs/round3/research/mg-511-comparison-journey.md; run `python -I scripts/research_check.py`
- [X] T002 Register `core.comparison_journey_standalone` and `test_comparison_journey_sqlite` in tests/candidate_decisions.cmake

## Phase 2: Foundational (test first)

- [X] T003 Write the failing core check tests/core_standalone/comparison_journey_check.cpp (memory store; capture, reopen the service, capture again; equal; a planted change in each category makes them differ)
- [X] T004 Declare include/midigenesis/orchestration/comparison_journey.h (JourneyFingerprint, captureJourney, journeyDifferences); record the red build in .autonomy/evidence/MG-511/red-phase.log

## Phase 3: User Story 1 - Compare, listen, revise, decide (P1)

- [X] T005 [US1] Implement `captureJourney` and `journeyDifferences` in src/orchestration/comparison_journey.cpp
- [X] T006 [US1] Write tests/workspace_qt/test_comparison_journey_sqlite.cpp steps 1-7 (browse, note diff, metrics, A/B plan, annotations, preference, view preference, offline revision, ranking, keep as alternative, partial acceptance, rejection, export) with per-step assertions; main changes exactly once

## Phase 4: User Story 2 - Resume after restart (P1)

- [X] T007 [US2] Add close/reopen and read-only reopen to tests/workspace_qt/test_comparison_journey_sqlite.cpp: fingerprints equal, raw candidate bytes equal, browser rows equal, export manifest identities equal after reopen, writes refused read-only, no attempts

## Phase 5: Divergences (FR-007)

- [X] T008 Write docs/round3/comparison-journey.md (journey, covered features, evidence, divergences: undocked MG-497..506 panels, A/B controller not wired to the main transport, candidate decisions window only via Edit menu)

## Phase 6: Polish

- [X] T009 Release build, journey and MG-497..510 targeted tests, Qt-free core Release build and core test; logs under .autonomy/evidence/MG-511/

## Dependencies

T001-T002 -> T003-T004 -> T005 -> T006 -> T007 -> T008 -> T009.

## Implementation strategy

The fingerprint module is the oracle; the SQLite journey test is the gate.

## Phase 7: Convergence

- [X] T010 Assert the edge case "a candidate whose base moved because of the partial acceptance is marked base moved and kept" (browser row of the rejected candidate: baseMoved, still listed) in tests/workspace_qt/test_comparison_journey_sqlite.cpp per spec Edge Cases (partial)
