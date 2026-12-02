# Tasks: MG-571 Release readiness gate

**Input**: Design documents from `specs/571-mg-571-release-readiness-gate/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

Tests are requested (constitution V, test-first): the negative self-test is written and run red before the tool.

## Phase 1: Setup

- [X] T001 Create the evidence folder `.autonomy/evidence/MG-571/` and record the source revision in `source-revision.txt`

## Phase 2: Foundational (tests first)

- [X] T002 Write the synthetic-repository fixture builder (ledger with area features, logs with digests, performance manifest, CI gate evidence report, workflow file, packaging review, git init) in `tests/scripts/test_release_readiness.py`
- [X] T003 Run the test file against a stub `scripts/release_readiness.py` that reports every area go and nothing else; save the failing output as `.autonomy/evidence/MG-571/red-phase.log`

## Phase 3: User Story 1 - status per area (P1)

**Goal**: one honest status per area. **Independent test**: all-pass fixture go; pending feature pending; failed feature no-go.

- [X] T004 [US1] Tests: all-pass go; pending -> pending with the ID; failed/blocked -> no-go; performance manifest blocker -> no-go; CI verdict refused -> no-go; no CI verdict -> pending; precedence no-go > pending (FR-002..FR-004, FR-008) in `tests/scripts/test_release_readiness.py`
- [X] T005 [US1] Implement the `AREAS` table, feature evaluation (RR2: checks, native-windows, exit 0, log digest, source revision), findings (manifest `blockers`, newest `midigenesis.gate-evidence` report by `run_id`, workflow Qt versions as context) and status precedence in `scripts/release_readiness.py`
- [X] T006 [US1] Tests and implementation for RR1 (area ID absent from the ledger) and input errors exit 2 (missing ledger, unreadable manifest) in `scripts/release_readiness.py`

## Phase 4: User Story 2 - owner-pending never passed (P1)

- [X] T007 [US2] Tests: pending sub-gate listed as owner-pending with note and counted; pass with a non-real kind, missing file, changed digest or mock marker -> RR3 (FR-005, FR-006)
- [X] T008 [US2] Implement owner sub-gate evaluation reusing `ledger.NON_MOCK_KINDS` and `final_reconcile.mock_marker` in `scripts/release_readiness.py`

## Phase 5: User Story 3 - release hold explicit (P1)

- [X] T009 [US3] Tests: all-go fixture still prints `release: HOLD (OD-4)`; tag present -> RR4; MG-135 pass -> RR4; MG-135 blocked -> licensing area hold; OD bullets parsed from the packaging review (FR-007, FR-008)
- [X] T010 [US3] Implement the constant release decision, tag scan, MG-135 rule and packaging-review OD parsing in `scripts/release_readiness.py`

## Phase 6: User Story 4 - committed report (P2)

- [X] T011 [US4] Tests: write then check OK; ledger change -> check STALE; missing report -> STALE (FR-009)
- [X] T012 [US4] Implement `write` (`docs/release/release-readiness.json`, `.md`) and `check` in `scripts/release_readiness.py`

## Phase 7: Polish and cross-cutting

- [X] T013 Test: tool source never imports network modules and has no tag/release/push command; report carries the no-quality-claim statement (FR-001, FR-010)
- [X] T014 Register `governance.release_readiness` (live verify, PASS_REGULAR_EXPRESSION `release readiness: (go|pending|no-go); release: HOLD`) and `governance.release_readiness_negative` in `tests/CMakeLists.txt`
- [X] T015 [P] Write the gate document `docs/release/release-readiness-gate.md` (areas, rules, statuses, holds, lead procedure)
- [X] T016 [P] Research note `docs/round3/research/mg-571-release-readiness-gate.md` and feature-map rationale for MG-571 in `docs/research/sources.json`; run `python -I scripts/research_check.py`
- [X] T017 Run the self-test, the live verify, and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`; save logs and README in `.autonomy/evidence/MG-571/`

## Optional real validation (owner, separate)

- Owner release approvals and real validation (clean Windows VM, distribution rights, Narrator, speakers, devices) stay owner-pending; this feature records none of them.

## Dependencies

T001 -> T002 -> T003 -> US1 (T004..T006) -> US2 -> US3 -> US4 -> polish. T015 and T016 are parallel with US phases.

## Implementation strategy

MVP is US1 + US3 (status per area plus explicit hold); US2 and US4 complete the acceptance.

## Phase 8: Convergence

- [X] T018 Add a self-test case for owner-decision bullets that wrap onto indented continuation lines (the live packaging review wraps OD-3) in tests/scripts/test_release_readiness.py per FR-007 (partial)
