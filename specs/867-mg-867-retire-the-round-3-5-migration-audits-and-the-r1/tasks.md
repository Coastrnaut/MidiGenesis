# Tasks: Retire the round 3-5 migration audits and the R1/R2 frozen-history checks

**Input**: Design documents from `specs/867-mg-867-retire-the-round-3-5-migration-audits-and-the-r1/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required (preamble S5): governance.r6_retired_checks_recorded, governance.round6_migration,
governance.r6_repo_check_batch_parity; each guarded behaviour gets a planted negative that fails before the code.

## Phase 1: Setup

- [X] T001 Configure and build windows-msvc-release on the base commit (main merged) and record `ctest --preset windows-msvc-release -N` names to .autonomy/evidence/MG-867/ctest-names-before.txt

## Phase 2: Foundational

- [X] T002 Add the mg_ledger_lib facade (round6Scope, round6RenderAmended, round6AmendedIdMap) in tools/ledger/round.h and tools/ledger/round.cpp and link mg_ledger_lib into mg_repo_check in tools/repo_check/CMakeLists.txt

## Phase 3: User Story 1 - last verdicts kept as evidence (P1)

**Independent test**: governance.r6_retired_checks_recorded passes on the record page and the stored outputs and fails on each planted defect.

- [X] T003 [US1] Run each of the 17 retired CTest commands once on the base commit (commands from `ctest --show-only=json-v1`), store redacted outputs in .autonomy/evidence/MG-867/retired/<name>.log, keep the recorder as .autonomy/evidence/MG-867/record_retired.py
- [X] T004 [US1] Write docs/lab/engineering/rounds/round6/retired-checks.md: one row per name with script, verdict (`pass` or `fail`), exit, output sha256 (64 hex), output path (under `.autonomy/evidence/MG-867/retired/`), commit (40 hex), script blob (40 hex)
- [X] T005 [US1] Write the planted self-test first (missing row, hash mismatch, malformed field, retired script present, live reference, reference only under docs/lab/specs/.autonomy accepted) in tools/repo_check/checks/retired_checks.cpp, then the check (record parse, sha256, expected-set digest, reference scan); observe the red planted run before the check body exists (log .autonomy/evidence/MG-867/red-retired-checks.log)
- [X] T006 [US1] Register governance.r6_retired_checks_recorded in tests/repo_check/batches/r6-291.cmake (PASS `retired checks: 17 records, 7 scripts, 0 defects`)

## Phase 4: User Story 3 - Round 6 migration audit in C++ (P1)

**Independent test**: governance.round6_migration prints `round6 migration: OK (amended)` and all self-test cases pass; parity with the Python audit recorded.

- [X] T007 [US3] Port the audit to tools/repo_check/checks/round6_migration.cpp (archive, plans, id map, manifests, ledger states with historical allowance rules, path rules, validators in process, CLI options per contracts/cli.md, job protocol for git through r6_277_jobs.h)
- [X] T008 [US3] Port every AuditTest and CliTest case of tests/scripts/test_round6_migration.py into the `--self-test` of round6-migration (live audit first), and the `--parity DIR` dump; record the red planted run before the audit body is complete (.autonomy/evidence/MG-867/red-round6-migration.log)
- [X] T009 [US3] Register governance.round6_migration through tests/repo_check/drivers/r6-277-jobs.cmake in tests/repo_check/batches/r6-291.cmake (TIMEOUT 600, PASS `round6 migration selftest: all [0-9]+ cases passed`) and remove the Python registration in tests/governance/CMakeLists.txt and the PROCESSORS entry in tests/CMakeLists.txt
- [X] T010 [US3] Parity: run the Python audit (scratch harness applying the same mutations) and the C++ dump on the current tree and every planted case; write .autonomy/evidence/MG-867/parity.md and tests/repo_check/parity/r6-291.json
- [X] T011 [US3] Switch tests/scripts/test_round6_amend_sequence.py to `mg_repo_check round6-migration` (MG_REPO_CHECK_EXE on governance.round6_amend_sequence) and drop the deleted modules from its helper list

## Phase 5: User Story 2 - retired checks and references gone (P1)

**Independent test**: the reference scan of governance.r6_retired_checks_recorded passes; ctest -N diff = 17 removed, 1 added.

- [X] T012 [US2] In one commit delete the seven scripts, the ten retired harnesses, scripts/round6_migration_check.py and tests/scripts/test_round6_migration.py, and remove the registrations in tests/governance/CMakeLists.txt, tests/catalog/CMakeLists.txt, tests/regression/CMakeLists.txt, tests/round5_handoff.cmake, tests/CMakeLists.txt (pointer comments kept)
- [X] T013 [US2] Keep callers working: scripts/release_readiness.py (copied constants and mock_marker), tests/scripts/test_ledger_extend.py, test_ledger_extend_round5.py, test_ledger_extend_round6.py (reconciliation cases removed), tests/scripts/test_reconcile_no_side_effects.py, scripts/quality_gate.py, scripts/release_regression.ps1, tools/repo_check/checks/handoff.cpp, round5_handoff.cpp, tests/r6/process/test-names-before-split.txt
- [X] T014 [US2] Round audit hint text in scripts/ledger.py, scripts/round6_bootstrap.py, tools/ledger/commands.cpp, tools/ledger/round.cpp, tools/ledger/round_amend6.cpp (byte-identical between ledger.py and mg_ledger)
- [X] T015 [US2] Record ctest-names-after.txt and ctest-names.diff in .autonomy/evidence/MG-867/ (17 removed, governance.r6_retired_checks_recorded added) run the reference grep of quickstart.md (no output) and `git diff --stat <base> -- .autonomy/ledger.json specs/ docs/lab/` showing only this feature's spec folder and retired-checks.md (FR-008, historical-records-unchanged.txt)

## Phase 6: Polish and evidence

- [ ] T016 Test-count check `ctest --preset windows-msvc-release -N -R "^(governance\.r6_retired_checks_recorded|governance\.round6_migration|governance\.r6_repo_check_batch_parity)"` = 3 (.autonomy/evidence/MG-867/count-check.txt)
- [ ] T017 Run the named tests (named-tests.log) and the touched suites (governance.round6_bootstrap, governance.ledger_extend*, governance.reconcile_no_side_effects, governance.release_readiness*, governance.handoff*, docs.round5_handoff*, governance.round6_amend_sequence, governance.r6_test_lists_per_area)
- [ ] T018 Core-release build and tests: skipped (B6, gate covers)
- [ ] T019 Merge main, Release build, full Release ctest (full-release-ctest.log; rerun load timeouts alone), write .autonomy/evidence/MG-867/summary.md (command, exit code, log sha256, revision)
- [ ] T020 Checklist count 0 for every file in checklists/; final P9 report

## Dependencies

T001 -> T002 -> (T003..T006 US1) and (T007..T011 US3) -> T012..T015 (US2, needs the port and parity done) -> T016..T020.
US1 and US3 touch disjoint files. MVP: US1 + US3 (record and port) before the deletion commit.

## Parallel examples

- T005 (retired_checks.cpp) and T007 (round6_migration.cpp) are disjoint files [could run in parallel].
