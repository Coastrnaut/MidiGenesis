---

description: "Task list for MG-951 mg_evidence run --entry"
---

# Tasks: `mg_evidence run --entry`: the runner Context, run folder, checks and song keeping (MG-951)

**Input**: Design documents from `specs/951-mg-951-mg-evidence-run-entry-context/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/run-entry-cli.md, quickstart.md

**Implement gate (pipelined)**: implementation starts only after these are on main:
- MG-915 and MG-916 (G6: preflight, result check, wording, deviations, poller, build record);
- MG-905 (G7b);
- MG-930..934 (M1).
MG-908 and MG-909 are already on main. Before implement, `git merge main`. MG-952 builds on this feature in the same
branch; the run-folder comparisons (T015, T019) run once MG-952's finish exists.

**Tests**: requested (FR-015, FR-016, SC-001..SC-005). Dry runs on the planted root with synthetic songs, plus
planted faults. Never the R6-004 songs, never registered mode on registered inputs, never out/r6-holdout (prune it
before any find or grep under out/ or the repository root).

## Phase 1: Setup

- [X] T001 Add run.cpp, run_steps.cpp, run_state.cpp, run_prereg.cpp and run_commands.cpp to tools/evidence/CMakeLists.txt (mg_evidence_lib), register `run` and `run step` in tools/evidence/commands.cpp, and keep the mg_assert_qt_free(mg_evidence) guard (FR-014)
- [X] T002 [P] Add docs/cli/schema/evidence-run.schema.json: the run result envelope, the step answer (exit, envelope | answers | stdout | path | bytes_path | last_poll, error {type: RuntimeError | ValueError | TechnicalFailure, message}), the run state and the analysis report of data-model.md

## Phase 2: Foundational

- [X] T003 Add a Python-compatible JSON writer to tools/evidence/canonjson.h and tools/evidence/canonjson.cpp. It must match `json.dumps(obj, sort_keys=True)`: ", " and ": " separators, ensure_ascii escapes, floats in repr form. It must also match `write_json`'s form for result.json and manifest.json. Test it on lines captured from a real dry run (condition 9) (research R2)
- [X] T004 Implement the run state in tools/evidence/run_state.h and tools/evidence/run_state.cpp:
  - the attempts.jsonl append, with seq = existing line count + 1;
  - the recorded listing append, with call = listing count + 1 and the path recorded/call-NNNN.json;
  - the songs index append, with Python's csv dialect (\r\n row ends, minimal quoting) and the header `file, kind, experiment, arm, unit, seed, model, sha256, command`;
  - kept-path tracking from index.csv;
  - the .mg-run/state.json read and write;
  - rel and short (repository-relative, or a bare file name outside the root) (FR-005, research R6)

## Phase 3: User Story 1 - run one entry (P1)

**Goal**: `mg_evidence run --entry Exx` equals run_experiment.py on dry runs. **Independent test**: the wave 1 run
folders on the planted root compare identical.

- [X] T005 [US1] Implement option parsing and `main`'s rules in tools/evidence/run.cpp, using run_experiment.py:1576-1641 texts:
  - Exx form; `--bin-root` excludes `--dev-bin`; `--seeds` integers; mode registered only with `--bin-root` and without `--dry-run` and `--mock`;
  - the entries file read through the MG-908 experiments helpers (unreadable: 3; unknown entry: 2);
  - the git tree state through the proc helper;
  - output folder defaults (registered docs/lab/engineering/rounds/round6/results/E-NN, dry out/r6-dry/E-NN, `--out` overrides);
  - the never-re-run refusal (7);
  - removal of the five run files and of a leftover .mg-run/ (FR-001)
- [X] T006 [US1] Implement Run.__init__'s part in tools/evidence/run.cpp:
  - start time from `--clock` or now;
  - fixture manifest and seeds (a seeds override in registered mode adds the deviation text);
  - bin_dirs per configuration;
  - the songs run folder out/experiments/E-NN/<stamp>[-n], never reused, with run id = its name;
  - attempts.jsonl created empty (FR-002)
- [X] T007 [US1] Wire the seven checks in tools/evidence/run.cpp through the MG-915 preflight library: one `check` attempt line per step, stop at the first refusal with `outcome not_run` and the reason, and carry fallback_active, methods_refused and the fallback deviation into the run state (FR-003)
- [X] T008 [US1] Implement the analysis-step start in tools/evidence/run.cpp:
  - remove a stale raw.json and write .mg-run/state.json;
  - start `python -I scripts/experiments/run_experiment.py analysis-step --state ...` through the proc helper (interpreter `--python`, else MG_EVIDENCE_PYTHON, else `python` on PATH);
  - read .mg-run/analysis.json;
  - append one `stats` attempt line per reported statistics call;
  - when the step dies without a report, record not_run `analysis_error: analysis_step_failed` with the exit status in the deviation text (FR-004, FR-012)
- [X] T009 [US1] Add the `analysis-step` subcommand and ForwardingContext to scripts/experiments/run_experiment.py, leaving the runner path unchanged:
  - ForwardingContext offers every attribute and method of the clarifications list;
  - each method writes .mg-run/call.json and runs `mg_evidence run step <kind>`;
  - error.type RuntimeError or ValueError is raised with its message;
  - the analysis module is loaded as Run.analyze does: sys.path, stats.CALLS and CLUSTER_BOOTSTRAPS cleared, DEVIATIONS sent through `run step declare` before analyze, RAW_TABLE_NOT_REPRESENTABLE read;
  - the result, or the exception {type, last line of format_exception_only}, is written to .mg-run/analysis.json;
  - sys.modules["run_experiment"] is set so analyses import the helpers (FR-004, FR-017)
- [X] T010 [US1] Implement validation and the finish core in tools/evidence/run.cpp, in run_experiment.py:1495-1519 order:
  - analysis_error, recorded as the deviation "analysis raised T: text";
  - the cluster-count gate through MG-915 with the reported counts (only when the method gate was checked);
  - result check through MG-915 (invalid: the stderr lines and exit 5);
  - result.json with finish's added fields;
  - the manifest document of run_experiment.py:1407-1443, every field, the reuse key list and RUNNER_VERSION r6-runner/1.0.0;
  - hand over to the MG-952 finish (FR-010)

## Phase 4: User Story 2 - the same checks and result validation (P1)

**Goal**: row O3. **Independent test**: 7 preflight and 3 result planted faults agree.

- [X] T011 [US2] Write tests/evidence/run/plant_root.py (python -I, test-only):
  - a planted root with the experiments file, frozen.json, the multiplicity registry, validated_methods.json, the wave 1 analyses and their case files;
  - tests/fixtures/r6/main/songs replaced by synthetic MGL songs from non-registered seeds (S);
  - the development fixtures;
  - one switch per planted fault:
    - preflight: changed entry, broken registry, missing analysis, unfrozen rules, wrong build (synthetic evidence-build record), fixture mismatch, dirty tree, unvalidated method;
    - result: stand-in analyses returning an adjusted p in the raw field, an unknown registry key, and a cluster count below the minimum (FR-015, research R5)
- [X] T012 [US2] Add the O3 cases to tests/evidence/run/run_entry.cmake: each planted fault run by run_experiment.py and by mg_evidence, with the check list, refusal code, reason, outcome and exit compared (SC-002)

## Phase 5: User Story 3 - recorded calls, routes and song keeping (P1)

**Goal**: row O10 and the routes. **Independent test**: call logs and recorded files equal; 5 refusals and the
call-log case agree.

- [X] T013 [US3] Implement `run step studio` in tools/evidence/run_steps.cpp, porting run_experiment.py:481-548:
  - program allow-list (ValueError) and configuration folder (RuntimeError);
  - `studio <args> --json`; `--request -` with the sorted-key JSON on stdin;
  - Qt path env plus perturbation env and cwd (record only the label, the variable names and the cwd flag); timeout;
  - envelope parse with the condition 10 classes of the plan census: a JSON envelope without `ok` is a TechnicalFailure (exit 5, attempt line source studio_key, key, path); no document keeps the null fields;
  - the call attempt line; the recording step; song keeping from `--out` (_keep_outputs: model from request model or provider, command with short args);
  - `poll`: `mg_evidence_poll run --timeout T -- <cmd>`, mapped to endpoints, poll, poller_start_attempts and the retry note (FR-006, FR-008, FR-011)
- [X] T014 [US3] Implement the steps setup, mcp, legacy, keep-song, song-path, exclude, note, recorded and declare (deviations.md written as `# Deviations Exx`, a blank line, then `- ` lines of the runner deviations followed by the declared ones not already present, run_experiment.py:1387-1391; only when the list is non-empty) in tools/evidence/run_steps.cpp, porting run_experiment.py:419-458, 567-665 and 764-805:
  - MCP: initialize with clientInfo r6-runner and RUNNER_VERSION, notifications/initialized, tools/call ids from 2, answers by id, isError and protocol errors mapped as in Python, error.message required when `error` is present;
  - recorded: the read_recorded order (no manifest, unlisted, other run, missing, hash mismatch) with the technical-failure line;
  - call_log_difference exposed for the test (FR-005, FR-007, FR-009)
- [X] T015 [US3] Add the O10 and route cases to tests/evidence/run/run_entry.cmake:
  - the wave 1 dry runs on the planted root by both runners with `--clock` fixed, compared with `mg_evidence equiv` (attempts.jsonl, recorded/, songs/ and index.csv, result.json, manifest.json);
  - the 5 recorded-input refusals and an extra or reordered call;
  - a song with an .mgl source and a taken name;
  - a missing `ok` key (declared: exit 5);
  - one planted extra difference that the comparison must report;
  - print `r7_run_entry: OK` only when every comparison is identical and every planted failing verdict failed (SC-001, SC-003, FR-016)
- [X] T016 [P] [US3] Write tests/r6/r7/test_runner_context.py (research.r7_runner_context): ForwardingContext against Context on a planted dry run. Check that it has the same attribute set and values, that RuntimeError and ValueError from a missing configuration and a non-studio program are preserved, that a crash in a stand-in analysis gives `analysis_error: <Type>`, and that an analysis-step crash gives `analysis_step_failed`. Include one planted failing verdict. Print `r7_runner_context: OK` only when everything is ok (FR-012, FR-016)
- [X] T017 [US3] Register evidence.r7_run_entry in tests/evidence/CMakeLists.txt and research.r7_runner_context in tests/r6/experiments.cmake, both inside `if(Python3_EXECUTABLE AND TARGET mg_evidence AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core)` (the core build lacks the studio CLI), with LABELS evidence or research, TIMEOUT 1800, ENVIRONMENT QT_QPA_PLATFORM=offscreen and PASS_REGULAR_EXPRESSION on the OK line (FR-016, SC-005)

## Phase 6: User Story 4 - research experiment form (P3)

- [X] T018 [US4] Implement `run --entry docs/lab/experiments/<name>/prereg.md` in tools/evidence/run_prereg.cpp, porting run_experiment.py:1536-1573:
  - path rule (2), no lock (7 not_frozen), locked hash changed (7 freeze_mismatch), fixture changed (7 fixture_mismatch);
  - run.py through the proc helper with a 3600 s timeout;
  - results/run.json (mg.r6.experiment.run/1); exit 0 or 5 (FR-013)
- [X] T019 [US4] Add the three prereg cases (intact, run.py changed, fixture changed) for both runners to tests/evidence/run/run_entry.cmake (SC-004)

## Phase 7: Polish

- [X] T020 Write specs/951-mg-951-mg-evidence-run-entry-context/equivalence.md: inputs and classes, per-field verdicts, the condition 10 list of old silent defaults with classes, the condition 5 raise map, the planted cases with both verdicts, and the measured step overhead per studio call
  against the 0.3 s goal (FR-011, FR-012, FR-015, plan performance goals)
- [X] T021 Add the runner rows to docs/lab/round6/experiments-path-map.md: Context.studio, _record, _keep_outputs, keep_song, song_path, workspace_import, mcp, legacy, recorded, Run checks, analyze, check_cluster_counts, validate call, manifest and entry_main, each to its `mg_evidence run` or `run step` form, with commit and test names. Declare the 5.3 fields as none or list them. Add the runner part to docs/lab/engineering/rounds/round7/equivalence/orchestration.md (FR-015)
- [X] T022 Run the governance tooling_portable, test_honesty and qt_free checks, then build and run `ctest -R "^(evidence\.r7_run_entry|research\.r7_runner_context)$"` through the build token, below-normal priority, -j 8; then tick the tasks (SC-005)

## Dependencies

- T001-T004 come before every story. US1 (T005-T010) comes before US2 and US3. T015 needs T013 and T014 and the
  MG-952 finish. US4 is independent after T001-T004.
- [P]: T002 alongside T003/T004; T016 alongside T013-T015.

## Implementation Strategy

MVP: US1 with a single stand-in analysis. Then the steps (US3), the planted faults (US2) and the prereg form (US4).
Commit the WIP after every task.

## Implementation notes (MG-951 implement, lead-reversible decisions)

- T001/T004: the run state is tools/evidence/run_state.cpp with declarations in tools/evidence/run.h; the `run` and
  `run step` registrations are in tools/evidence/run.cpp (no run_commands.cpp or run_state.h).
- T003: the Python JSON forms already existed (entries::pyDumpsLine, Form::Pretty) and are reused.
- T011/T012/T015/T016/T019: the planted roots come from tests/r6/runner/plant.py, the routes stand-in is
  tests/r6/r7/run_routes_analysis.py, and one check, tests/r6/r7/run_entry_check.py (evidence.r7_run_entry), covers the
  O3, O10, route, ForwardingContext and prereg cases (no plant_root.py, run_entry.cmake or test_runner_context.py).
- T013: children start through `mg_evidence_poll exec|run --spec FILE` (the process helper has no timeout, environment
  or quoting for JSON arguments); extra step kinds check, evidence and call-log are used by the analyses.
- Missing studio `ok` gives TechnicalFailure, exit 5 (declared); runner.log stdout line ends and stderr are code
  identity (declared).

## Phase 8: Convergence

- [X] T023 Add tests/r6/r7/test_runner_context.py (research.r7_runner_context, registered in tests/r6/experiments.cmake inside the mg_evidence and studio CLI target guard): on a planted dry run, ForwardingContext's public attribute names and values equal Context's (declared extra: state_file), RuntimeError and ValueError from the routes are preserved, and one planted failing verdict is reported; print `r7_runner_context: OK` only when all held per SC-005 (partial)
- [X] T024 Run the prereg run.py through `mg_evidence_poll exec --spec` with a 3600 s timeout instead of the untimed process helper per FR-013 (contradicts)
- T023 (convergence): research.r7_runner_context (tests/r6/r7/test_runner_context.py) is added after all, so SC-005's
  two tests exist; it compares ForwardingContext's public attributes with Context's through a note in deviations.md
  (declared extras state_file and tool), the preserved ValueError/RuntimeError and analysis_error: RuntimeError.
  analysis_step_failed stays in evidence.r7_run_entry.
- T024 (convergence): the prereg run.py starts through `mg_evidence_poll exec` with 3600 s (a bare `python` is looked
  up on PATH first, because the poller's POSIX start does not search PATH); a timeout exits 5 without results/run.json.
- Targeted tests after the final `git merge main` (owner rule 2026-12-07, no full Release ctest): the feature tests, ^governance\., ^docs\., ^evidence\. and ^research\.r7_ through the test token; governance.r7_corpus_single_reader failed on main's merged entry harnesses and is fixed on main by 28f745004 (picked up at the lead's merge); evidence.r7_endpoint_poller's bound-only sweep misses under below-normal load (passes run directly; its self-test path is unchanged).
