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

- [ ] T001 Add `virtual void finished(const LoopCandidate& kept) {}` to `CandidateSelector` with a comment (called once
  when a run ends with a staged song) in include/midigenesis/orchestration/autonomy_loop.h
- [ ] T002 In the finish lambda of src/orchestration/autonomy/autonomy_loop.cpp (:598) call `selector.finished(*best)`
  when `best` is set and a selector is given, before the result is built; nothing else in the run changes

## Phase 2: User Story 1 - a run satisfied at once lists its song (P1)

- [ ] T003 [US1] Declare `void finished(const LoopCandidate& kept) override;` in
  include/midigenesis/orchestration/autonomy_select.h and define it in src/orchestration/autonomy/autonomy_select.cpp:
  when no selection ran (a flag set by `select`; `held_` can be empty after a selection whose candidates were all
  rejected by the recurrence guard, so it is not the test) and the settings are valid, `last_ = buildArchive({&kept},
  s_, &prints_, 0, &novelty_)`; `held_` is not changed
- [ ] T004 [US1] Core case in tests/core_standalone/auto_novelty_guard_check.cpp: a fresh `ArchiveSelector(on)` told
  `finished(current)` reports one entry (revision of `current`, novelty a number, `noveltyDecided` false); with the
  guard off the entry has no novelty; after `select` (the existing on case) a later `finished(current)` leaves the two
  selection entries in place (PF-3); a selector that never ran gives an empty report (PF-1 shape)
- [ ] T005 [US1] In tests/cli/auto_novelty_guard.cmake add the offline run: `studio auto run --project <fresh import>
  --provider offline --plan ${FIXTURES}/album/01_ignition.mgl --novelty-guard on --stop {"max_iterations":2} --seed 1
  --clock 2026-01-01T00:00:00Z --json`: outcome `satisfied`, exactly one row, its revision equal to the result's
  `final_revision`, novelty NUMBER, `novelty_decided` false, `selection_decided_by_novelty` false; then with `off`: one
  row, novelty NULL; a second `on` run on a fresh import gives the same rows (edge case: same run, same rows); PF-1 applied to the same output (REMOVE every archive row) must fail the same checks
- [ ] T006 [US1] Update the comment at the archive rows in src/cli/studio/studio_auto.cpp:487 (rows of the last archive,
  or of the kept song when no selection ran)

## Phase 3: User Story 2 - the option changes a decision (P1)

- [ ] T007 [P] [US2] Add tests/fixtures/mg4124/novelty_tie_repair.json (schema mg.auto.mock_script/1, seed 1,
  max_iterations 1, located BASS max_pitch 40 bars 1..4, plan = the regressing_repair plan with KEYS `comp_broken`,
  repair = the same plan with KEYS `comp_block`; no `expect` block), not in tests/r6/autonomy/scripts (five scripts
  expected there)
- [ ] T008 [US2] In tests/cli/auto_novelty_guard.cmake add the tie runs (`-DMG4124=` the fixture folder passed from
  tests/cli/CMakeLists.txt, `--stop {"max_iterations":1}`): on: `selection_decided_by_novelty` true, every row novelty
  NUMBER, the decided row's novelty higher than the other row's, final revision = the decided row; off: decided false and
  a different final revision; PF-2 is shown by the off run itself (the option read but not used gives the off result)
  and the test asserts that the two final revisions differ
- [ ] T009 [US2] Pass `-DTIE=${MG_FIXTURE_DIR}/mg4124/novelty_tie_repair.json` to the `cli.${_mg_auto_check}` tests in
  tests/cli/CMakeLists.txt (:2146 foreach); the other two scripts ignore it

## Phase 4: Polish

- [ ] T010 Record the ctest -N list and the results from the second shared build in research.md (the regex above); the
  test is not run by this agent (writing only)

## Dependencies

T001 -> T002, T003 -> T004, T005. T007 -> T008. T009 with T008. US1 and US2 share tests/cli/auto_novelty_guard.cmake, so
T005 and T008 are done one after the other.
