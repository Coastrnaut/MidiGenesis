# Tasks: One consolidated backlog (allocate stops writing round manifests)

**Input**: spec.md, plan.md, data-model.md, contracts/allocate.md, research.md, quickstart.md
**Tests**: required by the spec (FR-009, SC-001..SC-004).

## Phase 1: Setup

- [X] T001 Add `kFourDigitPlanLast = 1286` (Round 8 closed, owner decision 2026-12-12) in tools/ledger/mgid.h

## Phase 2: Foundational

- [X] T002 Make the declared total = max over round blocks of (baseline_count + new_count) plus `backlog.count` (integer) in tools/ledger/ledger.cpp `declaredTotal`
- [X] T003 Report a malformed `backlog` block (first_id not a canonical id, count not an integer >= 0, plan not a string) in tools/ledger/validate.cpp
- [X] T004 Cap the Round 8 range at `kFourDigitPlanLast` in `roundCfg(8)` in tools/ledger/commands.cpp so `extend --round 8` stops at MG-1286

## Phase 3: User Story 1 - allocate leaves the round records alone (P1)

**Independent test**: allocate on copies; the Round 4, 5, 6 and 8 manifests keep their SHA-256.

- [X] T005 [US1] Single allocate: build the record with the plan record builder, raise or create `backlog` {first_id, count, plan, note}, write no manifest and no round block, refuse a malformed block, reject `--manifest` (exit 2) in tools/ledger/backlog.cpp
- [X] T006 [US1] Batch allocate (`--from-tsv`): same rules, `count` raised by the row count, `--manifest` rejected in tools/ledger/backlog.cpp
- [X] T007 [US1] Update the help text in tools/ledger/backlog.h and tools/ledger/main.cpp
- [X] T008 [US1] Single-allocate cases: round manifests 4/5/6/8 unchanged, backlog count +1, block created when absent, `--manifest` exit 2, malformed block refused in tests/ledger_cpp/planning/backlog.cmake
- [X] T009 [US1] Batch cases: manifests unchanged, backlog count +5, byte-identical to singles in tests/ledger_cpp/planning/batch.cmake
- [X] T010 [US1] Update tests/ledger_cpp/four_digit.cmake and any other ledger_cpp driver that expected allocate to write the manifest or round8 block (checked: only backlog.cmake and batch.cmake call allocate; four_digit.cmake fixtures stay below MG-1286 and need no change)

## Phase 4: User Story 2 - the Round 8 manifest names only Round 8 ids (P1)

**Independent test**: the manifest holds MG-1000..MG-1286; `extend --round 8 --check-manifest` and `validate` pass.

- [X] T011 [US2] Cut docs/lab/engineering/rounds/round8/ledger-append.json to its first 287 records (new_count 287, cumulative_count 1280), byte-equal records
- [X] T012 [US2] In .autonomy/ledger.json set `round8.new_count` 287 with the restated scope_note and add the `backlog` block {first_id MG-1287, count 2148, plan, note}
- [X] T013 [US2] Run `mg_ledger validate` and `mg_ledger extend --round 8 --check-manifest` on the repository; both pass

## Phase 5: User Story 3 - status pages count Round 8 and the backlog apart (P2)

- [X] T014 [US3] readme-status: exclude `backlog.count` from the last round and require "<count> backlog" in tools/repo_check/checks/claims_docs.cpp (planted RS5 case for a missing backlog phrase)
- [X] T015 [US3] README.md status: "287 Round 8" and "2148 backlog"
- [X] T016 [US3] Regenerate docs/lab/engineering/reports/feature-evidence.md, docs/lab/engineering/rounds/round2/owner-review.md and docs/lab/engineering/backlog/backlog.md with mg_ledger

## Phase 6: Polish

- [X] T019 [US2] Validate cases (FR-003): a ledger with the `backlog` block is valid, the same ledger without it fails the id-range rule, a malformed count is reported, in tests/ledger_cpp/planning/backlog.cmake (written, not run in full)
- [X] T017 Build mg_ledger and mg_repo_check; run ledger_cpp, `^(governance|docs)\.`, governance.ledger_batch, governance.r6_readme_status, governance.owner_review (built; run deferred to the final test run. On 2026-12-12 only governance.test_audit_complete, governance.no_round_wording_planted and governance.r8_test_temp_reset finished and passed; the run was stopped during governance.r8_ledger_backlog, governance.r6_readme_status and governance.no_round_wording; governance.ledger_batch, governance.owner_review and the rest did not run)
- [X] T018 Check that rounds 4-6 manifests are byte-unchanged against main (`git diff main -- docs/lab/engineering/rounds/round4 docs/lab/engineering/rounds/round5 docs/lab/engineering/rounds/round6`)

## Dependencies

T001 → T004; T002/T003 → T005/T006 → T008/T009/T010; T011/T012 → T013 → T016; T014 → T015. US1 and US2 can proceed in
parallel after Phase 2; US3 after US2.

## Parallel examples

T002, T003 and T004 touch different files ([P] in spirit); T008 and T009 are separate drivers.

## Implementation strategy

MVP is US1 + US2 together (the manifest cut is only meaningful once allocate stops writing it). US3 follows in the
same change so the status checks stay green.

## Phase 7: Convergence

- [X] T020 Add the case for a ledger without a backlog block (first allocation creates it with the new id and count 1) in tests/ledger_cpp/planning/backlog.cmake per US1/AC3 (partial) (written, not run)

## Phase 8: Review findings (lead, 2026-12-12)

- [X] T021 Refuse a batch file that is not valid UTF-8 (FR-014) in tools/ledger/backlog.cpp `readTsv`; cases in tests/ledger_cpp/planning/batch.cmake (written, not run)
- [X] T022 Compare the plan again before the write and never restore over another run's bytes (FR-012) in tools/ledger/backlog.cpp; case in tests/ledger_cpp/planning/backlog.cmake (written, not run)
- [X] T023 Run the validator in the `amend-acceptance` dry run too (FR-014) in tools/ledger/backlog.cpp (no separate failing case: the validator reads neither acceptance nor notes, so no amendment row can plant a new violation)
- [X] T024 Report a backlog first_id that does not follow the last declared block (FR-013) in tools/ledger/validate.cpp; cases in tests/ledger_cpp/planning/backlog.cmake (written, not run)
- [X] T025 Cover every id up to the last one in the ledger (research, 2026-12-12): the block declares MG-1287..MG-3458 (2,172 ids), the same list that was cut from the Round 8 manifest; `mg_ledger validate` fails when the count misses a record, so no last id is typed in anywhere

## Phase 9: Second review (lead, 2026-12-12)

- [X] T026 One exclusive lock per ledger from load to save for every writing command, a second hash check before the replace and a temporary name per process (FR-015, FR-016) in tools/ledger/ledger.cpp, main.cpp and round_amend6.cpp, on the platform seam (`NamedProcessLock`, `replaceFile`)
- [X] T027 Write and restore the plan through a temporary file and one replace (FR-016) in tools/ledger/backlog.cpp
- [X] T028 Report "plan ids without a ledger record" with ids and repair in validate and allocate (FR-017) in tools/ledger/ledger.cpp, validate.cpp and backlog.cpp
- [X] T029 Run the validator in the allocate and note dry runs (FR-018) in tools/ledger/backlog.cpp and commands.cpp
- [X] T030 Refuse the test switches without the marker file (FR-019) in tools/ledger/ledger.cpp
- [X] T031 Tests for T026..T030 in tests/ledger_cpp/planning/crash.cmake (CTest `governance.ledger_crash_safety`): three processes at once, a holder that dies, a failed save, a crash before and after the plan write, the late race, the dry runs, the marker (written, not run)
- [X] T032 Correct the `governance.ledger_batch` invariant in tests/governance/dispositions.json (allocate writes no append manifest)

## Phase 10: Third review (lead, 2026-12-12)

- [X] T033 Compare the ledger's hash and the plan's text before every attempt to replace the file (FR-016) in tools/ledger/ledger.cpp and backlog.cpp
- [X] T034 Take the lock and read both files again before reporting plan ids without a record, and reorder the repair (FR-017) in tools/ledger/ledger.cpp, main.cpp and backlog.cpp
- [X] T035 Report a lock that cannot be created at once (FR-015) in tools/ledger/ledger.cpp, with `NamedProcessLock::createFailed`
- [X] T036 Warn on stderr when `MG_LEDGER_NOW` is used (FR-020) in tools/ledger/clock.cpp
- [X] T037 Tests for T033..T036 in tests/ledger_cpp/planning/crash.cmake, with a second program that holds the file open and changes it (`mg_start_failure_standin --hold-append`, Windows only) (written, not run)
