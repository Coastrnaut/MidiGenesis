# Tasks: Fault map and reliability tests (MG-1092)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/reliability-tests.md, quickstart.md
**Tests**: the feature is tests; each story's cases are its own verification.

## Phase 1: Setup

- [ ] T001 Create `tests/reliability/CMakeLists.txt`: `mg_test_program(mg_core_tests reliability_check ...)` over the
  rel_*.cpp sources, link `mg_core` and `mg_test_harness`, `mg_apply_flags`, and one `mg_param_tests(FAMILY reliability
  NAME core.r8_reliability_@CASE@ ...)` with the 13 cases of contracts/reliability-tests.md, pass pattern
  `reliability_check @CASE@: OK`, TIMEOUT 600; the fault_map cases get `<tsv or planted dir> ${CMAKE_CTEST_COMMAND}
  ${CMAKE_BINARY_DIR}` arguments; mark crash_* and process_* RUN_SERIAL
- [ ] T002 Include `tests/reliability/CMakeLists.txt` from `tests/CMakeLists.txt` (after the MG-1034 helper is loaded)

## Phase 2: Foundational

- [ ] T003 Write `tests/reliability/rel_support.h`: `expect()` with failure counter, `workRoot()` (TEMP/work, created
  fresh), `readFile`/`writeFile`, `leftovers(target)` (`.<name>.*.tmp`), steady-clock timing, `printCount(name, value)`,
  `cleanupOnSuccess()`
- [ ] T004 Write the dispatcher `tests/reliability/reliability_check.cpp` (`MG_TEST_MAIN_ARGS(reliability_check, ...)`):
  case modes print `reliability_check <case>: OK` only with 0 failures and no skip; child modes `crash_child`,
  `spawn_tree`, `hold_lock`, `exit_with`; usage error 2

## Phase 3: US1 Fault map (P1)

**Goal**: one map; a check proves every named test is registered and every required id is covered.
**Independent test**: core.r8_reliability_fault_map and core.r8_reliability_fault_map_planted.

- [ ] T005 [US1] Write `tests/reliability/fault-map.tsv` (columns: id, fault, component, acceptance, tests, status,
  reason, review; "reason required (non-empty) unless status is `covered`"; review `pending` for every row) with rows for
  this feature's cases and the existing tests of research.md R1
- [ ] T006 [US1] Implement `fault_map` and `fault_map_planted` in `tests/reliability/rel_fault_map.cpp`: run `<ctest>
  -N` in the build dir with `platform::runCommand`, parse `Test #N: name`, validate header/8 columns/unique ids/vocab/
  reason rule/required ids {R8F40-AC01, R8F40-AC02, R8F40-AC03, R8F40-MAL, R8F40-PROC}, print counts by status and review
- [ ] T007 [P] [US1] Write 4 planted maps in `tests/reliability/planted/` (unregistered test, uncovered required id,
  malformed row, non-covered row without reason) each with the expected refused row id in its file name

## Phase 4: US2 Crash save (P1)

**Independent test**: core.r8_reliability_crash_loop, core.r8_reliability_crash_paused.

- [ ] T008 [US2] Implement `crash_child loop|paused` and the revision song builder (rev k encoded in note pitch/velocity)
  in `tests/reliability/rel_crash.cpp`; loop: `saveProject` then `ACK <k> <sha256(projectText)>`
- [ ] T009 [US2] Implement `crash_loop` (20 seeded rounds, kill 20-400 ms after the first ACK, file hash in the set of
  revisions >= last ACK, `loadProject` ok, >= 15 rounds reach a file, temp leftovers never equal the target, final save
  succeeds) in `tests/reliability/rel_crash.cpp`
- [ ] T010 [US2] Implement `crash_paused` (rev 1 by the parent, child holds before replace of rev 2, kill, file == rev 1,
  one leftover, next save gives rev 2) in `tests/reliability/rel_crash.cpp`

## Phase 5: US3 Concurrent accepts (P1)

**Independent test**: core.r8_reliability_race_service, core.r8_reliability_race_queue.

- [ ] T011 [US3] Implement `race_service` (200 rounds, two `WorkspaceService::open` on one `MemoryWorkspaceStore`, latch,
  one ok + one `ws.service.stale`, busy retried with the same token, history +1, head == winner, odd rounds user vs
  system) in `tests/reliability/rel_race.cpp`
- [ ] T012 [US3] Implement `race_queue` (200 rounds through `WriterQueue::start`, two submitter threads, same checks,
  no retry or rebase by the queue) in `tests/reliability/rel_race.cpp`

## Phase 6: US4 Write failure (P2)

**Independent test**: core.r8_reliability_write_faults, core.r8_reliability_write_real.

- [ ] T013 [P] [US4] Implement `write_faults` (each `SaveStep` with keepBackup for Backup; code per step create
  `io.open`, write/flush `io.write`, backup `io.backup`, replace `io.rename`; path in message; old bytes; no leftover; no
  record; good save writes the record) in `tests/reliability/rel_write.cpp`
- [ ] T014 [US4] Implement `write_real` (`saveProject` and `midi::writeFileAtomic` to `<file>/x` and to an existing
  folder: typed code, path in message, unchanged file/folder, no record) in `tests/reliability/rel_write.cpp`

## Phase 7: US5 Malformed corpus (P2)

**Independent test**: core.r8_reliability_malformed_smf|mgl|json.

- [ ] T015 [P] [US5] Implement `malformed_smf` (truncations, 256 seeded bit flips, hand cases incl. 0xFFFFFFFF track
  length) through `readSmf` and `smfToComposition`, 2 s per input, counts, in `tests/reliability/rel_malformed.cpp`
- [ ] T016 [US5] Implement `malformed_mgl` (sample song text, truncations, flips, hand cases) through `mgl::parseText`
  in `tests/reliability/rel_malformed.cpp`
- [ ] T017 [US5] Implement `malformed_json` (project text and small object, truncations, flips, hand cases incl. depth
  100,000) through `Json::parse(projectJsonLimits())` and `loadProject` on every 16th truncation, in
  `tests/reliability/rel_malformed.cpp`

## Phase 8: US6 Process cleanup (P2)

**Independent test**: core.r8_reliability_process_tree, core.r8_reliability_process_temp.

- [ ] T018 [P] [US6] Implement `spawn_tree`, `hold_lock` and `process_tree` (lock free within 10 s after the kill;
  `SKIPPED:` when the lock cannot be created) in `tests/reliability/rel_process.cpp`
- [ ] T019 [US6] Implement `exit_with` and `process_temp` (20 `runCommand` runs with stdin text and discarded stderr,
  exit codes 0/1/7, TEMP listing unchanged) in `tests/reliability/rel_process.cpp`

## Phase 9: Polish and evidence

- [ ] T020 Configure and build `agent-ninja-release` through the build token; fix compile errors
- [ ] T021 Run `ctest -R ^core\.r8_reliability_` through the test token; record counts in
  `specs/1092-mg-1092-fault-map-reliability-tests/evidence/targeted-tests.md`
- [ ] T022 Run `^(governance|docs)\.` and `^core\.util_` through the test token; record results (known integ failures
  listed separately) in the same evidence file
- [ ] T023 Record any product defect found as a finding (row marked `gap`) in the evidence file and the map (FR-011)

## Dependencies

Setup (T001-T002) -> Foundational (T003-T004) -> stories US1..US6 (independent of each other; US1's map names the
other stories' tests, so T005 is final only after their case names are fixed) -> Polish.

## Parallel opportunities

T007, T013, T015, T018 touch different files and can be written alongside the other stories.

## Implementation strategy

MVP: Setup + Foundational + US1 + US2. Then US3, US4, US5, US6; one build and one targeted test run at the end.
