# Tasks: MG-1198 RUN_SERIAL parallel-safe part b (governance, evidence, r6 process, ledger_cpp, repo_check)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test-properties.md, quickstart.md
**Tests**: governance.r8_serial_locks_b (FR-007) and the proof runs of FR-006.

## Phase 1: Setup

- [ ] T001 Build Release in C:/GIT/MidiGenesis-tmp/gate-opt-1198-build through the build token; record the before listing (`ctest --show-only=json-v1`) and serial set/serial wall from CTestCostData in specs/1198-mg-1198-run-serial-parallel-safe-governance-evidence/evidence/serial-before.txt

## Phase 2: Foundational

- [ ] T002 Confirm every converted and kept-serial name of the spec decision table is RUN_SERIAL in the before listing and find its CMake site

## Phase 3: User Story 1 - Governance and evidence tests no longer stop the whole suite (P1)

**Independent test**: before/after property diff shows only the eight converted names changed; 20 repetitions at -j 24 pass.

- [ ] T003 [US1] Multiplicity loop in tests/governance/CMakeLists.txt: RUN_SERIAL ON -> RESOURCE_LOCK mg709-multiplicity-evidence, reason comment (shared evidence file)
- [ ] T004 [US1] governance.r6_premerge_freshness in tests/governance/CMakeLists.txt: remove the RUN_SERIAL line; comment: budget load-scaled by chore C8 (tests/r6/process/planted.cmake), writes only below its own scratch, no lock
- [ ] T005 [P] [US1] tests/ai/multikey/multikey.cmake: governance.r6_multikey_redaction and test_credentials_multikey RUN_SERIAL -> RESOURCE_LOCK windows-credential-store, reason comment
- [ ] T006 [P] [US1] tests/evidence/CMakeLists.txt: evidence.r7_endpoint_poller drops RUN_SERIAL (ephemeral loopback ports, own child pids, no lock)
- [ ] T007 [P] [US1] tests/repo_check/batches/r6-282.cmake: release.offline_pre_acceptance RUN_SERIAL -> RESOURCE_LOCK qt-offscreen, reason comment (real studio offscreen, per-user settings, as MG-1197)
- [ ] T008 [US1] Reconfigure, write the after listing and the property diff (contract items 1-4) to evidence/props-diff.txt and evidence/serial-after.txt
- [ ] T009 [US1] Run the eight converted tests with --repeat until-fail:20 -j 24 through the test pool; failures go back to RUN_SERIAL with the observed reason (FR-009); summary in evidence/proof.md
- [ ] T010 [US1] Run the neighbour set (governance.* and evidence.* default-tier tests without RUN_SERIAL or the three locks) with the converted tests once at -j 24; summary in evidence/proof.md

## Phase 4: User Story 2 - A missing lock is caught (P2)

**Independent test**: the check passes on the real listing and fails on the planted one.

- [ ] T011 [US2] Write tests/governance/r8/serial_locks_b.cmake: table of the eight converted tests and expected locks (none for premerge_freshness and endpoint_poller); read `ctest --show-only=json-v1` of -DBUILD_DIR; pass a test when RUN_SERIAL is true or its lock is present; unregistered tests skipped, none registered fails (FR-011); planted listing in which a multiplicity part holds another lock instead of mg709-multiplicity-evidence must fail, and one back on RUN_SERIAL must pass; print `serial_locks_b: OK (<n> checked, <k> skipped)`
- [ ] T012 [US2] Register governance.r8_serial_locks_b in tests/governance/CMakeLists.txt (label governance, PASS_REGULAR_EXPRESSION "serial_locks_b: OK") and add its row to tests/governance/dispositions.json plus any census/family row the governance checks require (FR-010)

## Phase 5: User Story 3 - Kept-serial tests carry a written reason (P3)

- [ ] T013 [P] [US3] tests/evidence/CMakeLists.txt: extend the comments of evidence.r6_fz01_freeze_tools and evidence.r7_run_entry with "MG-1198 review: kept RUN_SERIAL; its verdict reads git status of the source tree and the tests that may write into it cannot be named as one lock"

## Phase 6: Polish

- [ ] T014 Run `^(governance|docs)\.` through the test pool; record in evidence/proof.md
- [ ] T015 Record serial count and serial wall before -> after in evidence/proof.md; commit and push feat/mg-1198

## Dependencies

T001 -> T002 -> T003..T007 -> T008 -> T009, T010 -> T014 -> T015. T011/T012 after T003..T007; T013 independent.
Parallel: T005, T006, T007, T013 touch different files.

## Implementation Strategy

MVP = US1 (the time saving). US2 guards it; US3 is comments only.
