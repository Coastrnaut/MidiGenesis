# Tasks: Pipeline self-check (MG-790)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/selfcheck.md, quickstart.md
**Tests**: requested (the three named CTest tests are the acceptance).

## Phase 1: Setup

- [x] T001 Create tests/r6/pipeline/selfcheck/selfcheck_common.py (planted root with evidence-build record and bin root via pipeline_plant.py; clean run; helper to run `selfcheck`; planted outbound probe child that listens on 0.0.0.0 and connects to the host's own non-loopback address)

## Phase 2: Foundational

- [x] T002 Add selfcheck.json writing (schema midigenesis.r6.selfcheck.v1, check lines phase/check/status/detail/observed) and selfcheck-probe.json to scripts/experiments/evidence.py

## Phase 3: User Story 1 - Preflight refuses a run that would not be evidence (P1)

- [x] T003 [US1] Write tests/r6/pipeline/selfcheck/test_selfcheck_preflight.py: clean root passes every preflight check with observed values; a run-all whose preflight fails (planted probe) runs no entry and has outcome selfcheck_failed with exit 0
- [x] T004 [US1] Implement entry_hashes, fixture_manifest, evidence_build and outbound_probe (poller with loopback rule; hidden `--test-probe-cmd`) and the `selfcheck` command in scripts/experiments/evidence.py
- [x] T005 [US1] Run preflight in run-all before any entry (failure: every entry not_run "preflight failed", outcome selfcheck_failed)

## Phase 4: User Story 2 - Postflight refuses an incomplete or untidy run (P1)

- [x] T006 [US2] Write tests/r6/pipeline/selfcheck/test_selfcheck_postflight.py: clean run passes every postflight check; a folder without summary.json fails results_complete with exit 0; exit 3 for a missing run folder, 2 for a bad phase
- [x] T007 [US2] Implement results_complete, attempt_logs, deviations_listed and outputs_declared in scripts/experiments/evidence.py and run postflight in run-all's summary stage

## Phase 5: User Story 3 - Every planted defect fails the right check (P1)

- [x] T008 [US3] Write tests/r6/pipeline/selfcheck/test_selfcheck_planted.py: the 8 planted defects each fail exactly the expected check with outcome selfcheck_failed and exit 0, the clean run passes; write tests/r6/pipeline/selfcheck/planted-report.json (schema midigenesis.r6.selfcheck_planted.v1)

## Phase 6: Polish

- [x] T009 Register governance.r6_selfcheck_{preflight,postflight,planted} in tests/r6/experiments.cmake
- [x] T010 [P] Document `selfcheck` in scripts/experiments/README.md and the evidence.py docstring
- [ ] T011 Run the three tests plus the MG-786, MG-789 and MG-791 tests; the run of record stays the only open item

## Dependencies

T001-T002 → US1 → US2 → US3 → T009-T011.

## MVP

User Story 1.
