# Tasks: Clean room and run-all family D Python tests converted (MG-1083c5)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/harness-cli.md, quickstart.md
**Tests**: the feature is a test conversion; the CTests themselves are the deliverable.

## Phase 1: Setup

- [X] T001 Record the old run: evidence.r7_cleanroom and evidence.r7_run_all through the test token, check counts in
  specs/1083c5-mg-1083c5-cleanroom-run-all-family-d-tests-converted/evidence/old-run.txt

## Phase 2: Foundational

- [X] T002 Move rewrite() unchanged from tests/r6/pipeline/cleanroom/cleanroom_planted_diff.cpp into
  tests/r6/pipeline/cleanroom/cleanroom_common.h (namespace cleanroom); cleanroom_planted_diff.cpp calls it
- [X] T003 Assertion map drafts (old line -> CR-nnn / RA-nnn, expected-value source) in
  specs/1083c5-mg-1083c5-cleanroom-run-all-family-d-tests-converted/evidence/cleanroom_check.assertion-map.md and
  run_all_check.assertion-map.md

## Phase 3: User Story 1 - Clean-room equivalence (P1)

- [X] T004 [US1] tests/r6/r7/pipeline_harness.cpp case cleanroom: oracle launcher, both() with the declared
  normalizations, compare-mode pairs and usage/input failures, planted report byte, commit mode on hb::PipelineRoot
  {"E81"} with the oracle library copied in, reference run through the oracle, the five planted failures; ids CR-nnn

## Phase 4: User Story 2 - Run-all equivalence (P1)

- [X] T005 [US2] tests/r6/r7/pipeline_harness.cpp case run_all: O1 dry run and usage exits, O2 planted root E81..E87
  (deps E83<-E81,E82; E85<-E84) both tools, statuses, planted difference, journal cases, entry_hash_mismatch, the
  new-only missing-outcome and entry-timeout cases; ids RA-nnn
- [X] T006 [US1] [US2] Register r7_pipeline_harness with mg_r7_converted_test in tests/r6/experiments.cmake (beside
  r7_repro_harness) and point evidence.r7_cleanroom / evidence.r7_run_all in tests/evidence/CMakeLists.txt at
  `mg_core_tests r7_pipeline_harness --case ...` with properties unchanged
- [X] T007 [US1] [US2] Reconfigure and build through the build token; old and new side by side on the real tree, log to
  evidence/new-run.txt (counts equal to old-run.txt)
- [X] T008 [US1] [US2] Mutation runner evidence/mutation-run.cmake (oracle export copies, one literal of evidence.py per
  copy, plus a control), run through the test token, log evidence/mutation-log.txt; all agree
- [X] T009 [US1] [US2] Fill the Reach sections of both maps
- [ ] T010 [US1] [US2] Delete tests/r6/r7/cleanroom_check.py, tests/r6/r7/run_all_check.py,
  tests/r6/pipeline/cleanroom/cleanroom_common.py and tests/r6/pipeline/cleanroom/test_cleanroom_planted_diff.py

## Phase 5: User Story 3 - Census and family D map (P1)

- [ ] T011 [US3] tests/governance/r8/python_census.tsv rows of the deleted files removed; tests/governance/r8/family_d.tsv
  rows removed, pipeline_plant.py and oracle_evidence.py moved to extended-after-audit with their remaining importers
- [ ] T012 [US3] tests/governance/r8/family_d_slices.tsv MG-1083c5 row removed with a completion comment (MG-1083c
  complete); tests/governance/r8/mg965_reconciliation.tsv consumers equal the tree; honesty-reasons.json entries of the
  deleted files removed
- [ ] T013 [US3] governance.r8_python_census, governance.r6_no_python_tooling, governance.r6_test_honesty and
  ^governance\.r6_cleanroom_ through the test token

## Phase 6: Polish

- [ ] T014 Targeted tests (-j 4, --timeout 900): `^evidence\.r7_(cleanroom|run_all)$`, `^(governance|docs)\.`,
  `^evidence\.r7_`, `^governance\.r6_cleanroom_`; evidence/targeted.txt and a quickstart run record
- [ ] T015 Tick tasks, commit and push

## Dependencies

T001 -> T002, T003 -> T004, T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011, T012 -> T013 -> T014 -> T015.

## Parallel opportunities

T004 and T005 are separate cases of one file (written in sequence); T011 and T012 touch different files.

## Implementation strategy

MVP: T004+T006+T007 (clean room beside the old check); deletion only after T008-T009.
