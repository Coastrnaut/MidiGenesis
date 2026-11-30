# Tasks: MG-301 Final reconciliation

**Input**: Design documents from `specs/301-mg-301-final-reconciliation/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/final-reconcile-cli.md

Test-first: the negative suite (T002..T006) is written and run red before the tool exists.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-301/` and the synthetic-repository fixture builder (301 plan headings, round-2 table rows, ledger, spec directories, logs, a git history) in tests/scripts/test_final_reconcile.py

## Phase 2: Tests first (red phase)

- [X] T002 [P] [US1] Negative cases: missing plan heading, duplicated table row, ledger ID missing/duplicated/out of order, ledger name mismatch, round-2 spec directory missing or duplicated (FR-001, FR-002) in tests/scripts/test_final_reconcile.py
- [X] T003 [P] [US2] Negative cases: pass with no checks, no native check, non-zero exit, missing log, changed log, unknown source revision (FR-003) in tests/scripts/test_final_reconcile.py
- [X] T004 [P] [US2] Negative cases: real pass with mock/build kind, mock-marked path or JSON field, missing real evidence file, real not_applicable without a note; pending/blocked sub-gate is an owner action not an error (FR-004, FR-005) in tests/scripts/test_final_reconcile.py
- [X] T005 [P] [US3] Cases: release hold text and blocked list present; MG-135 pass rejected; pending features listed as next actions; `--require-complete` fails while incomplete; stale report detected by `check`; committing the report keeps `check` OK (FR-006, FR-008, FR-012) in tests/scripts/test_final_reconcile.py
- [X] T006 [P] [US4] Cases: attribution trailer and forbidden wording in a commit message rejected with the abbreviated commit id; report free of music-quality claims (FR-007, FR-010) in tests/scripts/test_final_reconcile.py
- [X] T007 Run the suite before the tool exists and save the failing output to .autonomy/evidence/MG-301/red-phase.log

## Phase 3: User Story 1 - Complete and unique feature inventory (P1)

- [X] T008 [US1] Implement plan/ledger/spec-directory inventory rules R1..R3 with `--root` support in scripts/final_reconcile.py

## Phase 4: User Story 2 - No fake or stale evidence (P1)

- [X] T009 [US2] Implement pass evidence rule R4 (round-1 existence, round-2 ancestry of the pinned revision) in scripts/final_reconcile.py
- [X] T010 [US2] Implement real-validation rules R5..R7 reusing `NON_MOCK_KINDS`/`REAL_GATES` from scripts/ledger.py in scripts/final_reconcile.py

## Phase 5: User Story 3 - Release hold and next action (P1)

- [X] T011 [US3] Implement blocked list, release-hold statement, next actions, result and the `verify`/`write`/`check` commands per contracts/final-reconcile-cli.md in scripts/final_reconcile.py

## Phase 6: User Story 4 - Commit history summary (P2)

- [X] T012 [US4] Implement history summary and message scan (terms from scripts/quality_gate.py fragments) pinned to a revision, plus post-revision scan in `check`, in scripts/final_reconcile.py

## Phase 7: Polish and integration

- [X] T013 Register `governance.final_reconcile_negative` and `governance.final_reconcile` (live verify) in tests/CMakeLists.txt
- [X] T014 Generate docs/release/final-reconciliation.json and docs/release/final-reconciliation.md on current main and record the run in .autonomy/evidence/MG-301/
- [X] T015 Build Debug and Release presets, run `ctest --preset windows-msvc-release -R "governance\.(final_reconcile|ledger_validator|quality_gate$)"`, the Qt-free core build and core tests; save logs in .autonomy/evidence/MG-301/

## Dependencies

T001 -> T002..T006 (parallel) -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014 -> T015.
All implementation tasks touch scripts/final_reconcile.py, so they are sequential.

## Implementation strategy

MVP = US1 (inventory). Then US2 and US3 complete the acceptance; US4 adds history hygiene.

## Requirement map

| FR | Tasks |
|---|---|
| FR-001 | T002, T008 |
| FR-002 | T002, T008 |
| FR-003 | T003, T009 |
| FR-004 | T004, T010 |
| FR-005 | T004, T010 |
| FR-006 | T005, T011 |
| FR-007 | T006, T012 |
| FR-008 | T005, T011, T014 |
| FR-009 | T011, T015 (no network, no tags; reviewed in code) |
| FR-010 | T006, T014 |
| FR-011 | T002..T007, T013 |
| FR-012 | T005, T011 |

## Phase 8: Convergence

- [X] T016 Document the out_of_scope, tags and spec_dirs report fields in specs/301-mg-301-final-reconciliation/data-model.md per plan: data model (partial)
- [X] T017 Record the live verify and check output with elapsed time in .autonomy/evidence/MG-301/live-run.log per SC-005 (partial)
