# Tasks: MG-391 History integration

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/history-gate.md](contracts/history-gate.md)
**Tests**: the feature is the tests; red phase = the gate run against a deliberately broken invariant hook (a scripted
lost-version simulation must be detected) recorded in .autonomy/evidence/MG-391/red-phase.log

## Phase 1: Setup

- [X] T001 Register `core.workspace_history_integration_standalone` (tests/workspace_alternatives.cmake) and `test_history_integration` (tests/workspace_saving.cmake, RUN_SERIAL)

## Phase 2: User Story 1 - no history loss, restart, archive (P1)

- [X] T002 [US1] tests/core_standalone/workspace_history_integration_check.cpp: seeded runner (200 seeds x 30 steps) with operations edit main, edit alternative, branch from observed version, diff checks, merge (keep-current resolution), undo/redo, restore, candidate save/accept/promote/stage, naming, cleanup, restart; invariants after every step (observed versions load with equal hash except removed; graph check with content clean)
- [X] T003 [US1] Self-test of the invariant checker: a deliberately deleted observed version (via a planted removal outside cleanup) is detected (red phase evidence)
- [X] T004 [US1] tests/workspace_qt/test_history_integration.cpp: deterministic SQLite scenario, reopen between steps (heads, undo states, names, history manifest equal), archive export/import equal history, every version decodes

## Phase 3: User Story 2 - stale refused (P1)

- [X] T005 [US2] Stale attempts on manual commit, approval, merge commit, promotion acceptance and restore with outdated tokens/bridges; refusal and unchanged store (sequence, events, decisions, blob stats); stale approval prepared before a restart refused after a later change (SQLite)

## Phase 4: User Story 3 - locks hold (P1)

- [X] T006 [US3] Locked note on main from the first version; bypass attempts by manual edit, assistant candidate (refused at save), merge (lock conflict, commit refused), promotion staging (conflict), restore (targets keep the lock); locked note pitch and lock unchanged after every step

## Phase 5: Docs and verification

- [X] T007 [P] docs/round3/research/mg-391-history-integration.md (gate design and results; sources reused)
- [X] T008 Release build, targeted ctest (the whole phase's suites), core Release build and core ctest; evidence README with per-operation counts

## Phase 6: Convergence

- [X] T009 Exercise a restart between staging and committing (staged promotion still valid when the head is unchanged; stale after a later change) in tests/workspace_qt/test_history_integration.cpp per spec Edge Cases (partial)
