---
description: "Task list for MG-1333 paid block end check"
---

# Tasks: Paid block end check (MG-1333)

**Targeted test regex**: `^(backlog\.cap_0047\.ac01_automate_paid_block_end_check|cli\.factory_endcheck|core\.factory_run|core\.factory_watch|governance\.(interface_index|r6_test_honesty))$`
(plus the CLI suite, `^cli\.`, because src/cli changes; cycle-time rule 2).

**Planted faults** (each in a copy of a clean synthetic mock block; each must be caught by its own check while the other
three pass): F1 two cells' `reply.txt` swapped, reply count preserved -> `artifacts.hash_mismatch` (cells 1 and 2);
F2 one record's `request_sha256` changed -> `options.request_hash`; F3 one record's `model_served` changed ->
`model.mismatch`; F4 one last attempt's record rewritten to `sending` with no recovery -> `attempts.open`; F5 one
`status.tsv` row's state changed -> `attempts.summary_differs`. Negative control N1: reply files of arbitrary bytes
with matching recorded hashes -> all pass (hash-only, contents not interpreted).

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/endcheck.md, quickstart.md in this folder.
**Tests**: requested by the spec (SC-001..SC-003) and the ledger acceptance; written before the implementation.
**Operator boundary**: no task runs a paid block, a live model or a provider; synthetic blocks use `makeMockRoute` only.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Merge main into the group branch, re-run `cmake --preset windows-msvc-ninja` after adding the new source file (src/CMakeLists.txt globs src/ai) and confirm `src/ai/factory/factory_endcheck.cpp` is picked up by mg_core

## Phase 2: Foundational

- [X] T002 Declare in include/midigenesis/ai/factory.h: `inline constexpr const char* kEndCheckSchema = "mg.factory.endcheck/1";` and `Result<Json> blockEndCheck(const std::filesystem::path& runDir, std::int64_t now = 0, const Liveness& live = {});` and the path guard `bool endCheckPathAllowed(const std::filesystem::path& runDir, const std::filesystem::path& p);` (false outside `runDir` after normalising, or when the path contains "holdout" in any case), with the comment block of contracts/endcheck.md (errors `factory.run`, `factory.runner_busy`; a failing check is a report with `pass` false)
- [X] T003 Create src/ai/factory/factory_endcheck.cpp with the report skeleton of data-model.md (`schema`, `checker` "factory-endcheck/1 (MG-1333)", `label`, `plan_sha256` via `planSha256`, `route`, `checks` in the order options, attempts, model_pin, artifacts, `tally`, `pass`), the refusal `factory.run` when `run.json` is missing or not `mg.factory.run/1`, and the refusal `factory.runner_busy` when `runnerAlive(runDir, now, live)` is true (lock read only, never removed)

## Phase 3: User Story 1 - One command says whether a finished block is clean (P1)

**Goal**: one read-only command returns the four checks and the tally. **Independent test**: a clean 3-cell mock block
passes 4/4 and its file list and hashes are identical before and after.

- [X] T004 [US1] Write tests/core_standalone/factory_endcheck_check.cpp case `clean`: build a 3-cell block with `runFactory` over `makeMockRoute` (as tests/core_standalone/factory_run_check.cpp:495), snapshot every file's sha256, call `blockEndCheck`, require `pass` true, tally `cells` 3 `replied` 3 and every other count 0, route `mock`, and an identical snapshot after; case `not_a_run` requires `factory.run`; case `runner_busy` (a live `runner.lock` via a `Liveness` stub) requires `factory.runner_busy` and an unchanged lock file; print `factory_endcheck_check: OK`
- [X] T005 [US1] Register the program in tests/privacy_provider.cmake: `mg_test_program(mg_core_tests factory_endcheck_check core_standalone/factory_endcheck_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.cap_0047.ac01_automate_paid_block_end_check COMMAND mg_core_tests factory_endcheck_check)` with PASS_REGULAR_EXPRESSION "factory_endcheck_check: OK" and TIMEOUT 300
- [X] T006 [US1] Implement the tally in src/ai/factory/factory_endcheck.cpp: each planned cell of `run.json` counted once by its last attempt (`lastAttempt`; state from `record.json`, from `recovery.json` when the record says `sending`), states replied, held, refused, failed, uncertain, not_run, not_run_pilot (cells at index >= `pilot` while `release.json` is absent); `cells` equals the sum
- [X] T007 [US1] Add the CLI row in src/cli/factory_batch_cli.cpp: `factory endcheck --run DIR [--out FILE]` (add "endcheck" to `isFactoryBatchCommand`, line 449, and to `kUsage`); print the report as one JSON line; with `--out` refuse a FILE inside DIR with `factory.endcheck_out` before writing, else `platform::saveAtomic`; exit 0 pass, 5 fail (after printing), 2 with the code for `cli.usage`, `factory.run`, `factory.runner_busy`, `factory.endcheck_out`
- [X] T008 [US1] Write tests/cli/factory_endcheck.cmake (starts with `cmake_minimum_required(VERSION 3.25)`, pattern of tests/cli/factory_cells.cmake): no `--run` -> 2 `cli.usage`; a plain folder -> 2 `factory.run`; `--out` inside the block -> 2 `factory.endcheck_out` and no file; register `cli.factory_endcheck` in tests/cli/CMakeLists.txt after `cli.factory_cells` with PASS_REGULAR_EXPRESSION "cli.factory_endcheck: OK"

## Phase 4: User Story 2 - The checks compare independently, from the files (P1)

**Goal**: each check reads its own inputs; the runner's summary is compared, never trusted. **Independent test**: planted
faults F1..F5 each caught by exactly their own check.

- [X] T009 [US2] Add cases `f1_swapped_replies`, `f2_request_hash`, `f3_served_model`, `f4_left_sending`, `f5_status_table` to tests/core_standalone/factory_endcheck_check.cpp: each copies the clean block, plants its fault (see the top of this file), requires the named failure code for the named cells and `pass` true for the three other checks; also cases `missing_attempt` (one cell's attempt folder removed -> `attempts.missing`), `recovered_uncertain` (record `sending` plus a `recovery.json` state uncertain -> `attempts.open`, tally uncertain 1), `mock_in_real_arm` (copy's pin `arm.route` set to `api` -> `model.mock_in_real_arm`, and `options.route` for the same cells) and `old_record` (`model_pinned` removed from every record -> `model_pin` compares with `arm.model` and passes)
- [X] T010 [US2] Implement `options` in src/ai/factory/factory_endcheck.cpp per research.md R2: for every attempt folder of every cell compare `label`, `route_assigned` (= `arm.route`), `route_match` true, `seed` and `request_sha256` with the pin row; `route_identity` identical for every attempt, and equal to `envelope.json`'s flags when that file exists; codes `options.label|route|seed|request_hash|flags`
- [X] T011 [US2] Implement `attempts` per research.md R3: fail cells whose last attempt is `sending` without recovery or `uncertain` (`attempts.open`), cells with no attempt outside the unreleased pilot (`attempts.missing`), unreadable records (`attempts.unreadable`); compare the tally with `status.tsv` rows (state and attempts columns) and require every `start` line of `events.log` to have an `end` or `uncertain` line for the same cell and attempt (`attempts.summary_differs`, `attempts.event_unmatched`)
- [X] T012 [US2] Implement `model_pin` per research.md R4: for each ended attempt that names `model_served`, compare with `model_pinned`, or with `arm.model` when the record has no pin (old route); `mock` true in an arm whose route is not mock fails with `model.mock_in_real_arm`; mismatch `model.mismatch`

## Phase 5: User Story 3 - Hash-only: song contents are never opened (P2)

**Goal**: files are read only to hash them; the report holds no content. **Independent test**: N1 passes and the report
contains no reply byte.

- [X] T013 [US3] Add case `n1_arbitrary_bytes` to tests/core_standalone/factory_endcheck_check.cpp: replace each `reply.txt` with random bytes and set the record's `reply_sha256` to their hash (and `status.tsv` unchanged); require `pass` true and that the dumped report contains none of the reply byte strings; add case `path_refused`: the path guard used before every hash (all paths are built from `runDir` with `attemptDir`, never taken from record text) refuses a planted path outside the block and a planted path containing "Holdout", each with `artifacts.path_refused` and no hash; add case `no_recorded_hash` (`reply_sha256` removed from a replied record -> `artifacts.no_recorded_hash`) and case `joined_reply` (a mock turns script as in tests/core_standalone/factory_run_check.cpp:490 gives a joined reply; the clean block passes, and a changed `joined.txt` fails with `artifacts.hash_mismatch`)
- [X] T014 [US3] Implement `artifacts` per research.md R5 in src/ai/factory/factory_endcheck.cpp: for each ended attempt hash `reply.txt` with `sha256File` and compare with `reply_sha256`; when `joined.resolved` is true also hash `joined.txt` against `joined.sha256`; codes `artifacts.missing_file`, `artifacts.no_recorded_hash` (a replied attempt without `reply_sha256`), `artifacts.hash_mismatch`, `artifacts.path_refused` (resolved path outside `runDir` or containing "holdout" in any case); never parse or copy file bytes into the report

## Phase 6: Polish & Cross-Cutting

- [X] T015 Regenerate tests/resources/generated/reference/interfaces/interface-index.json with `-DMODE=write` (new CLI command `factory endcheck`, new schema literal `mg.factory.endcheck/1`), then `-DMODE=check` must print "0 defects"
- [X] T016 If the gate's core filter drops `cli.factory_endcheck`, add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv, kept sorted; check tests/r6/end_user_paths/honesty-reasons.json needs no entry (`mg_repo_check test-honesty` must print "test honesty: OK")
- [X] T017 Build `mg_core_tests midigenesis` through the build token and run the targeted test regex above plus `^cli\.`; record pass/fail per test in the hand-back, and the time of one `factory endcheck` on a 300-cell mock block (plan goal under 10 s; reported, not gated)

## Dependencies

- T001 -> T002 -> T003 -> US1 (T004..T008) -> US2 (T009..T012) and US3 (T013..T014) -> Polish (T015..T017).
- US2 and US3 both edit src/ai/factory/factory_endcheck.cpp and the same test file, so they run in sequence in one slot.
- Shared with MG-1373: include/midigenesis/ai/factory.h, src/cli/factory_batch_cli.cpp (different functions and rows).

## Parallel Example

- T005 (tests/privacy_provider.cmake) and T008 (tests/cli/factory_endcheck.cmake) touch different files and can be written
  side by side once T004 and T007 are drafted.

## Implementation Strategy

- MVP: Phases 1-3 (one command, clean block, refusals). Then US2's planted faults, then US3's hash-only proof, then the
  interface index and the targeted run.

## Phase 7: Convergence

- [x] T018 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: factory_endcheck.cpp:67-76, 118, 231-243, 267-268, 296-298; factory_endcheck_check.cpp:281-449; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0047.ac01 no. 6264, cli.factory_endcheck no. 3965 Passed) Compare the served model of a recovered reply, from `reply-receipt.json` (src/ai/factory/factory_endcheck.cpp), per FR-004 (partial)
- [x] T019 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: factory_endcheck.cpp:67-76, 118, 231-243, 267-268, 296-298; factory_endcheck_check.cpp:281-449; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6264, 3965 Passed) For an alias arm, compare each answer with the run's resolved model and its accepted changes (`model-resolved.json`), per FR-004 (partial)
- [x] T020 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: factory_endcheck.cpp:67-76, 118, 231-243, 267-268, 296-298; factory_endcheck_check.cpp:281-449; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6264, 3965 Passed) Fail `attempts` when `events.log` is missing or unreadable while attempts exist, and fail an earlier attempt left sending without needing the log, per FR-003 (partial)
- [x] T021 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: factory_endcheck.cpp:67-76, 118, 231-243, 267-268, 296-298; factory_endcheck_check.cpp:281-449; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6264, 3965 Passed) Apply the path guard before anything in the block is hashed, per FR-006 (partial)
- [x] T022 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: factory_endcheck.cpp:67-76, 118, 231-243, 267-268, 296-298; factory_endcheck_check.cpp:281-449; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6264, 3965 Passed) Hash `joined.txt` of a recovered reply against the receipt's `joined_sha256`, per FR-005 (partial)
- [x] T023 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: factory_endcheck.cpp:67-76, 118, 231-243, 267-268, 296-298; factory_endcheck_check.cpp:281-449; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 6264, 3965 Passed) Compare `route_actual` with the arm's route, and test options.label, options.seed, options.flags, attempts.unreadable, attempts.event_unmatched, artifacts.missing_file and the pilot tally, per FR-002 and SC-002 (partial)
