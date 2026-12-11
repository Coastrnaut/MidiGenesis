# Tasks: Helpers and recording step family D Python tests converted (MG-1083c4)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/harness-cli.md, quickstart.md
**Tests**: the feature is a test conversion; the CTests themselves are the deliverable.

## Phase 1: Setup

- [X] T001 Record the old run: research.r7_recording_step and research.r7_helpers through the test token on the current
  build, log to specs/1083c4-mg-1083c4-helpers-recording-family-d-tests-converted/evidence/old-run.txt

## Phase 2: Foundational

- [X] T002 Write the assertion map draft (old line -> RS-nnn compiled or RR-nnn residual, expected-value source) in
  specs/1083c4-mg-1083c4-helpers-recording-family-d-tests-converted/evidence/test_recording_step.assertion-map.md

## Phase 3: User Story 1 - Recording step checked by a compiled program (P1)

**Independent test**: the new program passes on the real tree and fails with the old test on every runner mutant.

- [X] T003 [US1] Write tests/r6/r7/recording_harness.cpp: options per contracts/harness-cli.md, planted root through
  tests/harness/plant_root.h (bins on), planted_e93.py copied over e93/analysis.py and `freeze.py --write`, the E93 dry
  run (seed 7, clock 2000-01-01T00:00:00+00:00), part a checks RS-0nn with hand expected values
- [X] T004 [US1] Add part d to tests/r6/r7/recording_harness.cpp: `mg_evidence equiv run --entry E35 --old-rev
  3b357b5b33b52809d97ad59ada783eecf16258c0 --inputs dev --seeds 7`, chore C37 single-difference rule, call lines without
  seq, new side recorded every call; pass line byte-equal to the old one
- [X] T005 [US1] Add a `--run DIR` mode to tests/r6/r7/test_recording_step.py (parts b and c only, `FAIL RR-nnn` lines,
  `recording_residual: OK (...)`) beside the old full mode, so the old test still runs unchanged for the proof
- [X] T006 [US1] Register r7_recording_harness with mg_r7_converted_test in tests/r6/experiments.cmake (beside the
  research.r7_recording_step block) and point the add_test command at `mg_core_tests r7_recording_harness` with the old
  options plus --python --git --repo; name, label, 1800 s timeout, environment and pass regex unchanged
- [X] T007 [US1] Reconfigure and build through the build token; run old and new side by side on the real tree, log to
  specs/1083c4-mg-1083c4-helpers-recording-family-d-tests-converted/evidence/new-run.txt
- [X] T008 [US1] Write the mutation runner (scratch clones, one committed literal change of run_experiment.py per tree)
  specs/1083c4-mg-1083c4-helpers-recording-family-d-tests-converted/evidence/mutation-run.cmake, run it through the test
  token, log to evidence/mutation-log.txt; every line agree=yes
- [ ] T009 [US1] Paired expected-value mutants for part d (verdict word, call order) in both sources, rebuild, run,
  restore; log to evidence/mutation-log-paired.txt
- [ ] T010 [US1] Fill the Reach section of the assertion map from the logs
- [ ] T011 [US1] Reduce tests/r6/r7/test_recording_step.py to the residual (`--run DIR` only, parts b and c), update its
  docstring; the compiled program is the only caller

## Phase 4: User Story 2 - Helpers test keeps running until its subject retires (P2)

- [ ] T012 [US2] tests/governance/r8/python_census.tsv: tests/r6/r7/test_helpers.py and test_recording_step.py pending
  MG-1084 (in-process tests of run_experiment.py, retired with it); planted_e93.py and residual_template.py pending
  MG-1085

## Phase 5: User Story 3 - Census and family D map stay accurate (P1)

- [ ] T013 [US3] tests/governance/r8/family_d.tsv: drop the four rows reclassified in T012; plant.py and
  oracle_runner.py rows move to slice extended-after-audit with their importer reasons (no c4 file imports them any more)
- [ ] T014 [US3] tests/governance/r8/family_d_slices.tsv: drop the MG-1083c4 row, add a completion comment;
  tests/governance/r8/mg965_reconciliation.tsv consumers equal to the tree; tests/r6/end_user_paths/honesty-reasons.json
  unchanged unless a name changed
- [ ] T015 [US3] Run governance.r8_python_census, governance.r6_no_python_tooling and governance.r6_test_honesty through
  the test token

## Phase 6: Polish

- [ ] T016 Targeted tests through the test token (-j 4, --timeout 900): `^research\.r7_(recording_step|helpers)$`,
  `^(governance|docs)\.`, `^research\.r7_`; log to evidence/targeted.txt and add a run record to quickstart.md
- [ ] T017 Tick tasks, commit and push

## Dependencies

T001 -> T002 -> T003..T006 -> T007 -> T008, T009 -> T010 -> T011 -> T012 -> T013, T014 -> T015 -> T016 -> T017.
US2 (T012) is independent of US1's code but shares the census edit with US3.

## Parallel opportunities

T003/T004 (C++) and T005 (Python mode) touch different files [can be written together]; T013 and T014 are different
files.

## Implementation strategy

MVP is US1 through T007 (new program passing beside the old one); the old file is reduced only after T008-T010.
