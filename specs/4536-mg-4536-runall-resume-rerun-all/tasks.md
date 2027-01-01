# Tasks: Resume a killed run-all --rerun-all without losing finished entries (MG-4536)

**Input**: specs/4536-mg-4536-runall-resume-rerun-all/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: requested (lead: test first, one planted fault). No build or test run before the lead's word after gate 2.
**Test regex (targeted run)**: `^(evidence\.run_all_(resume_rerun_all|skips_.*|named_sealed_refused|dependent_of_skipped_not_run|skipped_counts_reported|reproduce_nothing_compared)|governance\.r6_pipeline_.*|governance\.(interface_index|r6_test_honesty|cmake_script_policy))$`

## Phase 1: Setup

- [X] T001 (2026-12-24: test #2416 listed and Passed, slot-5 ctest log testA2) Register the program `run_all_resume` on mg_core_tests (sources tests/evidence/run_all_resume/run_all_resume.cpp, links mg_core mg_test_harness hb_test_support, include dir tests/r6/pipeline/resume for journal_common.h) and the ctest `evidence.run_all_resume_rerun_all` (LABELS evidence, TIMEOUT 900, PASS_REGULAR_EXPRESSION `run_all_resume_rerun_all: OK`) in tests/r6/experiments.cmake beside the MG-3811 run_all_skips block
- [X] T002 [P] (2026-12-24: governance.cmake_script_policy Passed, testA2) Add the row `evidence.run_all_resume_rerun_all` to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted, "same test, same sources, runs in test-release", yes)

## Phase 2: User Story 1 - a resumed full rerun keeps finished entries (P1)

**Independent test**: two planted entries E81, E82; reference run lists pause points; a `--rerun-all` run stopped at `done:E82` (after `done:E81` is written); resume.

- [X] T003 [US1] (2026-12-24: RRA-001..006 pass, `run_all_resume_rerun_all` Passed in testA2 and rra1) Write case 1 in tests/evidence/run_all_resume/run_all_resume.cpp: reference `--rerun-all` run with `--test-pause-at 0`, index of `done:E82`; stopped run at that index (journal_common.h killed(), with `--rerun-all` added); sha256 of every file under E81/ before; `run-all --resume`; check exit 0 and outcome complete (RRA-001), E81 in resume.json `reused` and not in `rerun` or `removed` (RRA-002), every E81 file has the same sha256 and no file added or missing (RRA-003), E82 in `rerun` (RRA-004), summary `rerun_all` true (RRA-005), plan.json bytes unchanged (RRA-006)
- [X] T004 [US1] (2026-12-24: RRA-007 passes, testA2) Write case 2 in the same file: an ordinary run (no `--rerun-all`) stopped the same way and resumed: summary `rerun_all` false and E81 reused (RRA-007, FR-007)
- [X] T005 [US1] (2026-12-24: built in build2, RRA-002/003/005 pass, testA2) In tools/evidence/runall.cpp runAll: on `a.resume`, after the preflight and stream lock and before `plan(...)`, read `<run folder>/plan.json`, take `rerun_all` (absent = false) and plan with it; the summary (`summary["rerun_all"]`) reports the value used (FR-001, FR-002, FR-003)

## Phase 3: User Story 2 - a resume that cannot read its plan's choice deletes nothing (P2)

- [X] T006 [US2] (2026-12-24: RRA-008, 009, 011 pass, testA2) Write case 3 in tests/evidence/run_all_resume/run_all_resume.cpp: copies of the stopped run folder with plan.json `rerun_all` set to "yes", plan.json removed, and plan.json not JSON; each resume exits 7 with code `evidence.refused.plan_unreadable` and a message naming plan.json (RRA-008); every file of the copy keeps its sha256 and no file is added or removed, including `.tmp` files and journal.jsonl (RRA-009); and `run-all --resume <folder> --rerun-all` still exits 2 (RRA-011, FR-006)
- [X] T007 [US2] (2026-12-24: RRA-010 passes, testA2) Write case 4 in the same file: a stopped `--rerun-all` copy resumed after a planted registry change: exit 0, resume.json `rerun` holds every stage and `first_rerun` is the plan stage (RRA-010, MG-971 JRS-013 kept, FR-005)
- [X] T008 [US2] (2026-12-24: RRA-008/009/011 pass, testA2) In tools/evidence/runall.cpp: the refusal of T005's read (missing file, not a JSON object, `rerun_all` not a boolean) throws EvidenceError(kExitRefused, "evidence.refused.plan_unreadable", "refused: ... plan.json ...") before the journal is opened (FR-004); `--resume` with `--rerun-all` stays exit 2 (FR-006, unchanged lines)
- [X] T009 [P] [US2] (2026-12-24: patch applied in slot-5, build rc 0, test red, plants/planted-MG-4536-resume-plans-rerun-false.test.log) Write the planted fault C:/GIT/MidiGenesis-tmp/spec-handover/planted-MG-4536-resume-plans-rerun-false.patch (the resume plans with rerun_all false again, today's code), made by diff on a scratch copy, never applied in the repository

## Phase 4: Polish and verification (after the lead's word)

- [X] T010 (2026-12-23: cl /Zs clean for both files) Syntax-check tools/evidence/runall.cpp and the test with `cl /Zs` (allowed before the build)
- [X] T011 (2026-12-24: slot-5 configure rc 0, build2 rc 0, no warnings) Build `mg_evidence mg_core_tests midigenesis midigenesis_studio_core` through the build token (-j 5), after re-configuring (CMake files changed)
- [X] T012 (2026-12-24: 23/23 Passed in testC incl. evidence.run_all_* and governance.r6_pipeline_*; plan Results filled) Run the test regex above through the test pool; fill plan.md Results from the log
- [X] T013 (2026-12-24: applied in slot-5 per the lead, failed RRA-002/003/005 only, reverted, rebuilt) Apply the T009 patch on a scratch copy, rebuild mg_evidence there, run `evidence.run_all_resume_rerun_all`: it fails on RRA-002/003/005 (SC-003)
- [X] T014 (2026-12-24: speckit-converge run, converged, converge.md written) Converge through the Skill tool (entry chain mg_evidence main -> cli.cpp runCli -> commands.cpp builtinCommands -> runall.cpp command `run-all` -> runAll), converge.md record

## Phase 5: Research's sentences of 2026-12-25 (written into the spec on 2026-12-31)

- [ ] T015 [US2] FR-008: today `run-all --resume` takes `only` from the command line alone (tools/evidence/runall.cpp, `a.only`), so a stopped `--only` run that is resumed without it plans the full set. Read it from plan.json before the sealed/paid guard, refuse a different typed value and an unreadable one, and test scenarios 4 and 5 of story 2 in run_all_resume.cpp. It decides which entries the sealed/paid guard looks at and which folders are kept
- [ ] T016 SC-005: name `evidence.run_all_resume_rerun_all` in MG_GATE_JOINED_TESTS of tests/gate_scope.cmake (it took 22 and 60 s in earlier runs) and take `full` out of its row in tests/test-audit.tsv

## Dependencies

T001-T002 first; T003, T004, T006, T007 (tests) before T005 and T008 (code); T009 after T005/T008; T010 any time; T011-T014 only after the lead's word, in order.

## Parallel examples

T002 beside T001; T009 beside T010.

## Implementation strategy

MVP is US1 (T003-T005). US2 adds the refusal and the kept registry behaviour. Nothing is claimed done before T012's log.
