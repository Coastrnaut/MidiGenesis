# Tasks: MG-351 Power-loss testing

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/powerloss-child.md
**Tests**: the feature is a test suite (red phase: test against a helper stub that never acknowledges)

## Phase 1: Setup

- [X] T001 Register `workspace_powerloss_child` (tests/tools/workspace_powerloss_child.cpp, links mg_workspace_qt) and `test_workspace_powerloss` (tests/workspace_qt/test_workspace_powerloss.cpp, RUN_SERIAL, MG_POWERLOSS_CHILD path) in tests/workspace_saving.cmake
- [X] T002 Research note docs/round3/research/mg-351-power-loss-testing.md (S708, S709, optional owner power-cut procedure marked not performed)

## Phase 2: User Story 1 - acknowledged saves survive termination (P1)

- [X] T003 [US1] Test: count statements of save 3 (`--count`), then for every statement k and phase before/after kill at save 3 on a fresh copy of a 2-save workspace; oracle per data-model.md (acked present with equal envelope hash, "+1 allowed only when the phase is after at the last statement", extra version decodes, integrity clean, next commit ok), in tests/workspace_qt/test_workspace_powerloss.cpp
- [X] T004 [US1] Test: 10 cycles on one file, each killing the helper with QProcess::kill right after an ACK (and once right after READY, before any save), then the oracle; in tests/workspace_qt/test_workspace_powerloss.cpp
- [X] T005 [US1] Red phase: helper stub that prints READY and exits 9 without saving → test fails; log .autonomy/evidence/MG-351/red-phase.log
- [X] T006 [US1] Implement tests/tools/workspace_powerloss_child.cpp per contracts/powerloss-child.md

## Phase 3: User Story 2 - simulated write failure at every statement (P1)

- [X] T007 [US2] In-process test: statement hook returns `ws.store.io` (simulated) at statement k (before phase) for every k of one commit: commit fails; head, version count, event count and inventory blob list unchanged; integrity clean; retry commits, in tests/workspace_qt/test_workspace_powerloss.cpp

## Phase 4: User Story 3 - honest evidence (P2)

- [X] T008 [US3] Test output prints one line per kill point and failure point; evidence README in .autonomy/evidence/MG-351/ separates termination, simulated failures and "hardware power cut: not performed"

## Phase 5: Polish

- [X] T009 Release build, targeted ctest (powerloss, crash, durability, atomic), research checks

## Dependencies

Setup → US1 → US2 → US3 → Polish.

## Optional real validation (not performed, not claimed)

- Owner hardware power-cut procedure in research.md.
