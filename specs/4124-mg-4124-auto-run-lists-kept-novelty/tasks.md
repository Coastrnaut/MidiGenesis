# Tasks: An offline auto run lists the novelty of every song it kept (MG-4124)

**Input**: spec.md, plan.md, research.md, quickstart.md in this folder.
**Tests**: required (each AC on the person's way, the command, with a planted fault).

Test regex (run `ctest -N -R` first; an empty match is not a pass):

    ^(core\.auto_.*|cli\.auto_.*|core\.r6_auto_.*|cli\.r6_auto_.*|core\.r7_auto_trace|cli\.r7_auto_trace|governance\.r6_auto_dependency_direction|governance\.r6_test_honesty)$

Planted faults (each must make a test fail):

- **PF-1** today's result: the rows come from the selector's selections only (`finished` does nothing). Caught by the
  offline run of US1 (0 rows) in `cli.auto_novelty_guard` and the core case of T004.
- **PF-2** the option's wiring removed (studio_auto.cpp:393, the option read, never given to the selector). Caught by the
  tie script with the option on (the first song stays, `selection_decided_by_novelty` false) in `cli.auto_novelty_guard`.
- **PF-3** `finished` replaces a built archive (rows built even though a selection ran). Caught by the core case of T004
  (after a selection the rows are those of the selection, two entries, the decided one first).

## Phase 1: Foundational

- [X] T001 Add `virtual void finished(const LoopCandidate& kept) {}` to `CandidateSelector` with a comment (called once (done: core.auto_novelty_guard and cli.auto_novelty_guard, among the 35 tests of the quickstart regex, passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
  when a run ends with a staged song) in include/midigenesis/orchestration/autonomy_loop.h
- [X] T002 In the finish lambda of src/orchestration/autonomy/autonomy_loop.cpp (:598) call `selector.finished(*best)` (done: core.auto_novelty_guard and cli.auto_novelty_guard, among the 35 tests of the quickstart regex, passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
  when `best` is set and a selector is given, before the result is built; nothing else in the run changes

## Phase 2: User Story 1 - a run satisfied at once lists its song (P1)

- [X] T003 [US1] Declare `void finished(const LoopCandidate& kept) override;` in (done: core.auto_novelty_guard and cli.auto_novelty_guard, among the 35 tests of the quickstart regex, passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
  include/midigenesis/orchestration/autonomy_select.h and define it in src/orchestration/autonomy/autonomy_select.cpp:
  when no selection ran (a flag set by `select`; `held_` can be empty after a selection whose candidates were all
  rejected by the recurrence guard, so it is not the test) and the settings are valid, `last_ = buildArchive({&kept},
  s_, &prints_, 0, &novelty_)`; `held_` is not changed
- [X] T004 [US1] Core case in tests/core_standalone/auto_novelty_guard_check.cpp: a fresh `ArchiveSelector(on)` told (done: core.auto_novelty_guard and cli.auto_novelty_guard, among the 35 tests of the quickstart regex, passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
  `finished(current)` reports one entry (revision of `current`, novelty a number, `noveltyDecided` false); with the
  guard off the entry has no novelty; after `select` (the existing on case) a later `finished(current)` leaves the two
  selection entries in place (PF-3); a selector that never ran gives an empty report (PF-1 shape)
- [X] T005 [US1] In tests/cli/auto_novelty_guard.cmake add the offline run: `studio auto run --project <fresh import> (done: core.auto_novelty_guard and cli.auto_novelty_guard, among the 35 tests of the quickstart regex, passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
  --provider offline --plan ${FIXTURES}/album/01_ignition.mgl --novelty-guard on --stop {"max_iterations":2} --seed 1
  --clock 2026-01-01T00:00:00Z --json`: outcome `satisfied`, exactly one row, its revision equal to the result's
  `final_revision`, novelty NUMBER, `novelty_decided` false, `selection_decided_by_novelty` false; then with `off`: one
  row, novelty NULL; a second `on` run on a fresh import gives the same rows (edge case: same run, same rows); PF-1 applied to the same output (REMOVE every archive row) must fail the same checks
- [X] T006 [US1] Update the comment at the archive rows in src/cli/studio/studio_auto.cpp:487 (rows of the last archive, (done: core.auto_novelty_guard and cli.auto_novelty_guard, among the 35 tests of the quickstart regex, passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
  or of the kept song when no selection ran)

## Phase 3: User Story 2 - the option changes a decision (P1)

- [X] T007 [P] [US2] Add tests/fixtures/mg4124/novelty_tie_repair.json (schema mg.auto.mock_script/1, seed 1, (done: core.auto_novelty_guard and cli.auto_novelty_guard, among the 35 tests of the quickstart regex, passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
  max_iterations 1, located BASS max_pitch 40 bars 1..4, plan = the regressing_repair plan with KEYS `comp_broken`,
  repair = the same plan with KEYS `comp_block`; no `expect` block), not in tests/r6/autonomy/scripts (five scripts
  expected there)
- [X] T008 [US2] In tests/cli/auto_novelty_guard.cmake add the tie runs (`-DMG4124=` the fixture folder passed from (done: core.auto_novelty_guard and cli.auto_novelty_guard, among the 35 tests of the quickstart regex, passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
  tests/cli/CMakeLists.txt, `--stop {"max_iterations":1}`): on: `selection_decided_by_novelty` true, every row novelty
  NUMBER, the decided row's novelty higher than the other row's, final revision = the decided row; off: decided false and
  a different final revision; PF-2 is shown by the off run itself (the option read but not used gives the off result)
  and the test asserts that the two final revisions differ
- [X] T009 [US2] Pass `-DTIE=${MG_FIXTURE_DIR}/mg4124/novelty_tie_repair.json` to the `cli.${_mg_auto_check}` tests in (done: core.auto_novelty_guard and cli.auto_novelty_guard, among the 35 tests of the quickstart regex, passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
  tests/cli/CMakeLists.txt (:2146 foreach); the other two scripts ignore it

## Phase 4: Polish

- [X] T010 Record the ctest -N list and the results from the second shared build in research.md (the regex above); the (done: the quickstart regex names 35 tests in the full test list; all 35 passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
  test is not run by this agent (writing only)

## Dependencies

T001 -> T002, T003 -> T004, T005. T007 -> T008. T009 with T008. US1 and US2 share tests/cli/auto_novelty_guard.cmake, so
T005 and T008 are done one after the other.

## Phase 5: Convergence

Written only; nothing is built or run yet (the gate is running). Every box stays open until the second shared build's
log shows the tests.

| Item | Where it is met | Test | Gap |
|------|-----------------|------|-----|
| FR-001 kept song as one row | src/orchestration/autonomy/autonomy_loop.cpp:621 (`selector.finished(*best)`), src/orchestration/autonomy/autonomy_select.cpp:248-251, :290 | cli.auto_novelty_guard (tests/cli/auto_novelty_guard.cmake:105-177), core.auto_novelty_guard (tests/core_standalone/auto_novelty_guard_check.cpp:84-105) | not yet run |
| FR-002 log, songs, branch unchanged; other runs as today | finished() only sets the report (autonomy_select.cpp:248-251); the default hook does nothing (include/midigenesis/orchestration/autonomy_loop.h:191); after a selection nothing changes (:249) | core.auto_novelty_guard:100-104 (PF-3); the existing decision-log, loop and novelty-guard tests (SC-003) | no test compares the decision log bytes directly; the code path writes nothing (T011 note) |
| FR-003 same measure, no ranking change | buildArchive with the selector's novelty cache (autonomy_select.cpp:250); select() unchanged except the flag (:290) | core.auto_novelty_guard:94 (value equals songNovelty) | none |
| FR-004 offline test rejects the empty list | tests/cli/auto_novelty_guard.cmake:163-169 | cli.auto_novelty_guard | not yet run |
| FR-005 tie on/off, wiring removed rejected | tests/fixtures/mg4124/novelty_tie_repair.json; tests/cli/auto_novelty_guard.cmake:178-258; tests/cli/CMakeLists.txt:2149 | cli.auto_novelty_guard | not yet run |
| SC-001 1 row, a number | auto_novelty_guard.cmake:157-160 | cli.auto_novelty_guard | not yet run |
| SC-002 decisions differ; planted gives the same | auto_novelty_guard.cmake:240-256 | cli.auto_novelty_guard | not yet run |
| SC-003 existing tests unchanged | no existing assertion edited; the regressing_repair block is untouched | regex of this file | not yet run |
| AC-1 (ledger) | as FR-001, FR-004 | cli.auto_novelty_guard | not yet run |
| AC-2 (ledger) | as FR-005 | cli.auto_novelty_guard | not yet run |
| AC-3 (ledger) | spec.md Background 3; research.md Decisions | none needed | none |
| Edge: same run twice | auto_novelty_guard.cmake:172-176 | cli.auto_novelty_guard | not yet run |
| Edge: recurrence guard rejects the kept song | buildArchive puts it among the rejected (autonomy_select.cpp:119-121) | core.auto_novelty_guard, the block "MG-4124 T011": no kept row, one rejection `orch.auto.select.recurrence`; the twin at the ceiling is listed (planted: finished() without the ceiling, patch planted-4124-kept-song-unchecked.patch of the build folder) | written 2026-12-23, not yet run |
| Edge: greedy arm, no staged song | default hook; `best` unset skips the call (autonomy_loop.cpp:618) | none new | none |

- [X] T011 Add a core case in tests/core_standalone/auto_novelty_guard_check.cpp: an `ArchiveSelector` with a recurrence ceiling the kept song exceeds, told `finished`, lists no kept entry per Edge Cases (recurrence guard) (missing, LOW) (done: core.auto_novelty_guard and cli.auto_novelty_guard, among the 35 tests of the quickstart regex, passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
