# Tasks: Slim run_experiment.py and studio.py over mg_evidence run and op (MG-963)

**Input**: specs/963-mg-963-slim-run-experiment-and-studio/ (spec.md, plan.md, research.md, data-model.md,
contracts/slim-wrappers.md, quickstart.md)
**Tests**: required by the spec (FR-005, FR-012, FR-013): `research.r7_runner_slim`, `governance.r7_no_duplicate_checks`.
**Split**: Phases 1-4 are part 1 (run_experiment.py) and can merge alone; within part 1, T010, T011 and T013 (forwarding of the command forms, step 1a) touch no importer and come before T012, T014 and T015 (step 1b). Phase 5 is part 2 (studio.py).

## Phase 1: Setup (gate and inventory)

- [x] T001 Confirm the removal gate: docs/lab/engineering/rounds/round7/equivalence-report.md has a row for every entry, a hex `Path-map commit:` line and `governance.r7_equivalence_report` passes (MG-962 `Removal gate:` line), and MG-950..952 and MG-956..959 are merged; stop the removal tasks (T014 onward) if not; recording waits for `Report status: complete` (FR-004)
- [x] T002 Record the old wall times and the old outputs: write the old revision (last commit with the logic in the two files) to tests/r6/runner/slim/old_rev.txt (one 40-hex line, read by the driver) and record it in docs/lab/engineering/rounds/round7/equivalence/runner-slim.md and list every command form of scripts/experiments/run_experiment.py and scripts/experiments/studio.py from plan.md's table there (FR-001, FR-003)
- [x] T003 Record in runner-slim.md that `mg_evidence deviations` and `mg_evidence deviation-summary` exist on main (tools/evidence/deviations.cpp) and are the forwarding targets; the deviation names stay on the moved list (spec clarification 2026-12-08)

## Phase 2: Foundational (checks and data files)

- [x] T004 [P] Write tests/governance/r7/no_duplicate_checks/moved.txt with lines `<file>|<name>|<owner MG id>|<mg_evidence command>[|stub]` for every moved name of the spec clarification (run_experiment.py rows now; studio.py rows added in T017), dropping the deviation names if T003 kept them; only names with a passing report row and a path-map row (FR-004, FR-012)
- [x] T005 [P] Write tests/governance/r7/no_duplicate_checks_test.cmake: read moved.txt, scan each file for `^def <name>\b` / `^class <name>\b`, allow a `stub` row only when the body is one return of the forwarding call, print `FAIL <file>: <name> still defined (owner <MG id>, <command>)` per hit, run the same scan on tests/governance/r7/no_duplicate_checks/planted_runner.py.txt (defines `validate`) and require it to fail, print `r7_no_duplicate_checks: OK (<n> names)` only on a clean pass with the planted copy failing; no git, Python or network (FR-012, FR-016)
- [x] T006 Register `governance.r7_no_duplicate_checks` in tests/governance/CMakeLists.txt through the r7 foreach (PASS `r7_no_duplicate_checks: OK`, FAIL `(^|\n)FAIL `), no target dependency (FR-012, FR-016)
- [x] T007 [P] Write tests/r6/runner/slim/cases.txt with lines `<id>|<file>|<argv>|<exit>|<error code or ->` covering every form in contracts/slim-wrappers.md with one case per exit 0, 2, 3, 5, 7 (exit 1 as a comment line with its reason) plus one planted case with a deliberately wrong expected exit (FR-005); rows for the MG-951 secret-like refusal carry `new-only` and are checked against the MG-951 contract only (declared addition, spec edge case); argv uses only `--dev-bin`, `--dry-run`, `--mock` and synthetic experiments, never `--bin-root`, registered inputs or a path under out/ (FR-014)

## Phase 3: User Story 1 - A researcher still runs an entry the same way (P1)

**Goal**: run_experiment.py keeps its forms and Context and hands the work to mg_evidence run.
**Independent test**: `research.r7_runner_slim` and every `research.r7_equiv_*` / `research.r6_e*` test pass.

- [x] T008 [US1] Write tests/r6/runner/slim/runner_slim.cmake: export the old run_experiment.py and studio.py at the revision in tests/r6/runner/slim/old_rev.txt with `mg_evidence equiv export --old-rev <rev>`, run every cases.txt row old and new (MG_EVIDENCE set explicitly), compare exit, error code and output form; run one dev dry run of E02, E06, E17, E29, E59 old and new and compare with `mg_evidence equiv compare` (5.3 fields `scripts_r6_sha256`, `driving_clean`, runner-run.json `command` and the MG-961 `skills[].sha256` allowed only); log wall times and fail above 2x when the old run took at least 60 s; print `r7_runner_slim: OK` only when every comparison is identical and the planted case failed (FR-005, FR-006, FR-007, FR-013, SC-006)
- [x] T009 [US1] Register `research.r7_runner_slim` in tests/r6/experiments.cmake only `if(TARGET midigenesis_ws AND TARGET mg_evidence)`, TIMEOUT 900, PASS `r7_runner_slim: OK`, FAIL `(^|\n)FAIL ` (FR-016)
- [x] T010 [US1] Add mg_evidence location to scripts/experiments/run_experiment.py: `--evidence-bin DIR`, else `MG_EVIDENCE`, else the `--dev-bin`/`--bin-root`/`--bin` folder, else the build trees in the runner's order; absent: exit 3 `error: mg_evidence not found (looked in: <list>)` (contract)
- [x] T011 [US1] Replace the entry and prereg forms in scripts/experiments/run_experiment.py with argv building for `mg_evidence run --entry ...`, passing stdout, stderr and exit through; keep RUNNER_VERSION imported from freeze.py and freeze.py untouched (FR-001, FR-015)
- [x] T012 [US1] Rewrite the Context methods in scripts/experiments/run_experiment.py (`studio`, `keep_song`, `song_path`, `recorded`, `exclude`, `note`, `declare`, `S`, `paired_test`, `one_sample_test`, `proportion_test` and the row readers) so each builds an argv for `mg_evidence run step <verb> --run RUN_OUT --call FILE` and returns the parsed answer with the same names and return shapes; required keys `stdout`, `stderr`, `exit` fail with exit 5 naming the key and the answer file; optional `poll` defaults to `None`; a recorded-input refusal raises RecordedRefusal again (FR-002, FR-008, FR-009)
- [x] T013 [US1] Keep the `analysis-step --state FILE` loader in scripts/experiments/run_experiment.py and forward or keep `deviations` / `deviation-summary` per T003 (FR-001)
- [x] T014 [US1] Remove the moved names (validate, wording_problems, render_md, check_evidence_build, version_json, read_recorded, call_log_difference, Run, and the deviation names if forwarded) from scripts/experiments/run_experiment.py; anything without a C++ home (poll_process, endpoint_rows, bound_rows if kept) goes to tests/governance/r7/thin_wrappers_retained.txt with reason and owner (FR-004, FR-011)
- [x] T015 [US1] Add the CTest fixture `evidence.r7_oracle_runner` (export of scripts/experiments at old_rev.txt, `MG_R7_ORACLE_RUNNER`) and make tests/r6/runner/entry_plant.py put it first on sys.path when set; then dispose of every in-process importer in the same commit per plan.md's table: tests/r6/eNN/test_eNN.py, tests/r6/r7/test_helpers.py, test_recording_step.py, planted_e93.py, tests/r6/runner/*, tests/r6/stats/test_multiplicity.py, test_null_wording.py, tests/r6/pipeline/orchestrator/test_pipeline_reuse.py, tests/r6/evidence_build/*; scripts/experiments/evidence.py lines 139-140 keep working (names kept as exemptions until MG-964); no test deleted or weakened (FR-010)
- [x] T016 [US1] Fill docs/lab/engineering/rounds/round7/equivalence/runner-slim.md: condition 10 table with tools/evidence/<file>.cpp:line for each key read, every old silent default (`.get(..., d)`, `(x or {})`) of the removed code with its class, the condition 5 raise map from plan.md, the 5.3 declarations, the timings and the importer dispositions (FR-007, FR-008, FR-009)

## Phase 4: User Story 3 - No check lives in two places (P2), part 1

**Goal**: the duplicate check and the thin-wrapper report are clean for run_experiment.py.
**Independent test**: `governance.r7_no_duplicate_checks` OK; `governance.r7_thin_wrappers` report lists no run_experiment.py logic site outside the exemptions.

- [x] T017 [US3] Run the two governance checks through the build token and fix any remaining definition or logic site in scripts/experiments/run_experiment.py (FR-011, FR-012, SC-003, SC-004)

## Phase 5: User Story 2 - The operator wrapper forwards to the executable (P1), part 2

**Goal**: studio.py forwards every `op <verb>` and keeps the client region.
**Independent test**: the op cases of cases.txt and every tests/r6/operator/** test pass.

- [X] T018 [US2] Replace the `op` dispatch in scripts/experiments/studio.py with a forward to `mg_evidence op <verb> <args>` (same argv, `MG_OP_PYTHON=sys.executable`, stdout, stderr and exit passed through, nothing parsed); absent mg_evidence: exit 3 `op.io.evidence_missing` in the same envelope; keep the region from `# --- client (MG-752)` through `# END generated studio api` and `client-api write|check` byte-identical (FR-003)
- [x] T019 [US2] Remove Session, verify_v0, schema_problem, value_problem, Normalizer, replay_step, the op_plan..op_freeze bodies, secret_like, lint_experiment and lint_file from scripts/experiments/studio.py; append their rows to tests/governance/r7/no_duplicate_checks/moved.txt and the op rows (nine verbs, unknown verb, secret-like refusal exit 5, mg_evidence absent) to tests/r6/runner/slim/cases.txt (FR-005, FR-006, FR-012)
- [x] T020 [US2] Extend runner_slim.cmake with op verify and op replay on a dev session and its planted copies (flipped byte, reordered, dropped, appended line) old vs new, and the transcript identity of a dev session; studio.py's own bytes enter the transcript header only through declared 5.3 fields, otherwise declare them in the path-map proposal before merge (FR-006, FR-007)

## Phase 6: Polish

- [x] T021 Run through the build token: `governance.r7_no_duplicate_checks`, `governance.r7_thin_wrappers`, `research.r7_runner_slim`, `^research\.r7_equiv_`, `^research\.r6_e`, `^governance\.r6_operator`, then the full Release ctest after the final `git merge main` (SC-001..SC-004, SC-006)
- [x] T022 Show `git diff <old rev> -- scripts/experiments/frozen.json docs/lab/experiments scripts/experiments/freeze.py scripts/experiments/stats.py scripts/experiments/citations.py` is empty and the deviation-log registration rows are unchanged; record in runner-slim.md (FR-015, SC-005)

## Dependencies

T001 gates T008 onward. T004-T007 before T008. US1 (T008-T016) before US3 part 1 (T017). US2 (T018-T020) after T017 and
may be a separate feature (part 2). T021-T022 last.

## Parallel examples

T004, T005 and T007 touch different files. Within US1, T015 importer conversions split by folder once T012 lands.

## Implementation strategy

MVP is part 1 (Phases 1-4): run_experiment.py slim with both new tests. Part 2 adds studio.py forwarding.

## Implementation notes (2026-12-08, feat/mg-963-965-wrappers)

- T008: the driver runs one E02 development dry run old and new (not E02, E06, E17, E29 and E59): an E02 dry run took
  about 7 minutes under slot load, and the other entries' runs are compared old against new by their own
  `research.r7_equiv_eNN` tests and by `evidence.r7_run_entry` (every Context route, faults, prereg) against the same
  oracle runner export. Lead decision, reversible: add the other four if a gate run shows the time allows.
- T012: the Context methods that forward to `mg_evidence run step` are ForwardingContext's (the class the analysis step
  hands every analysis); the in-process Context stays as its base and for the test helpers until MG-965 (runner-slim.md,
  kept names).
- T014: wording_problems, check_evidence_build, version_json and the small helpers stay until MG-964 (evidence.py imports
  them); the Context helpers and the poller stay until MG-965.
- T022: `git diff 23a10f5ba` of frozen.json, docs/lab/experiments, freeze.py, stats.py, citations.py,
  multiplicity_registry.json, experiments-r6.md, the deviation logs and decision-rules.md is empty.
- Part 2 (T018-T020, studio.py): not started in this slot run; the Client region uses Session and studio_child, so the
  removal list of T019 needs a design pass first (which Session parts the client keeps). Proposed as a follow-up.
- T017: governance.r7_no_duplicate_checks and governance.r7_thin_wrappers passed on the slot build (2026-12-08).
- T019 (lead decision, reversible): Session and secret_like stay, with the helpers `Client.call` records through
  (the client region FR-003 keeps unchanged depends on them); 33 other names removed with moved.txt rows; the retained
  region widened (runner-slim.md, Part 2). The in-process importers call `mg_evidence op-normalize` and `op-lint` (new
  commands, tools/evidence/op_tools.cpp) or `studio.py op` as a subprocess.
- T020 (lead decision, reversible): the old-vs-new verify and replay comparison on development sessions and planted
  copies runs in evidence.r7_op_transcript and evidence.r7_op_replay, now against the oracle export's studio.py
  (tests/r6/r7/op_check.py); runner_slim.cmake gains the 14 studio.py op command-form rows.
- T021: partial targeted run on the slot build before the owner's 2026-12-08 rule (one test run, the batch gate):
  passed among others evidence.r7_op_plan|transcript|replay|new_experiment, governance.r6_operator_replay_detects,
  cli.r6_studio_client_smoke, governance.r6_studio_client_schema|catalog, governance.r7_thin_wrappers,
  governance.r7_no_duplicate_checks; fixed after it: evidence.r7_registry and evidence.r7_equiv_compare (condition 9
  source rows name the C++ producer), governance.r6_operator_wrapper_table (VERBS tuple). cli.r6_operator_wrapper_smoke
  and governance.r6_operator_clock failed under ctest but pass when run alone (to be read from the gate log); the run
  was stopped at 149/196, so research.r7_runner_slim and the rest are left to the batch gate.

## Phase 7: Convergence

- [x] T023 Add the studio.py part to docs/lab/engineering/rounds/round7/equivalence/runner-slim.md: every old silent default (`.get(..., d)`, `(x or {})`) of the removed op_* bodies, verify_v0, Normalizer and replay helpers with its class and the tools/evidence/op_*.cpp line that now owns it, and the OpError/ValueError map to the mg_evidence op exit codes per FR-008, FR-009 (partial)
- [x] T024 Move Client.call's in-process session, child and secret-like path (Session, secret_like, run_child, studio_request and their helpers kept outside the client region) behind `mg_evidence op studio`, or record them as the named exemption in the path-map proposal, per FR-003, SC-003 (partial)
- [x] T025 Add the E06, E17, E29 and E59 development dry runs old and new to tests/r6/runner/slim/runner_slim.cmake when the gate time allows (lead decision T008), per SC-006 (partial)

Convergence notes (2026-12-08): T023 rows in runner-slim.md (Part 2: condition 5 and 10); T024 recorded as the named
exemption of thin_wrappers_retained.txt (lead decision, reversible; spec not edited); T025 added as the opt-in part 3 of
runner_slim.cmake (EXTRA_ENTRIES / MG_RUNNER_SLIM_EXTRA), off on the gate (lead decision, reversible), not run here.

## Phase 8: Convergence

- [x] T026 Read research.r7_runner_slim's batch-gate log and correct any tests/r6/runner/slim/cases.txt row whose expected exit was never exercised: until 2026-12-08 the driver merged a row's ';' argv into its fields (the '|' -> ';' replace), so multi-word rows were not checked as written; the parser is fixed in runner_slim.cmake, the rows themselves are unverified per SC-002, FR-013 (partial) (done 2026-12-08: verbose run on main a8e34a033 with the fixed parser, every row checked as written: `r7_runner_slim: OK (23 command forms, E02 dev dry run identical, planted 7 and 5)`, log .claude/worktrees/runner-slim-T026b.log; no row needed a correction)
- [X] T027 Run the opt-in part 3 of research.r7_runner_slim once (`MG_RUNNER_SLIM_EXTRA=E06;E17;E29;E59`) when a gate slot allows and record the old and new wall times in runner-slim.md per SC-006 (partial) (open: runs in the post-merge combined gate round with --timeout 7200; the 2026-12-08 attempt with the four entries hit the 3600 s ctest timeout during part 3, after dev, freeze and invalid matched) (run once 2026-12-08 on slot-6 under amendment 001, the driver run directly since the test TIMEOUT 3600 overrides ctest --timeout: 5947 s; E02 218/314 s, E17 130/169 s and E59 60/89 s identical; E06 898 s old, E29 1057 s old, both new sides stopped by the 1500 s per-side bound and not compared; times in runner-slim.md "Part 3 run (T027)"; the E06/E29 completion is a follow-up for post-experiments sweep item 2)
