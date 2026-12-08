# Implementation Plan: Slim run_experiment.py and studio.py over mg_evidence run and op (MG-963)

**Branch**: `feat/mg-962-965-equiv-removal` | **Date**: 2026-12-07, refined 2026-12-08 | **Spec**: [spec.md](spec.md)

## Summary

run_experiment.py (1,645 lines) keeps its command-line forms, the `analysis-step` loader and the thin `Context`
methods; everything that hashes, validates, renders, writes manifests, polls processes or checks refusals is removed
and reached through `mg_evidence run` and `mg_evidence run step` (MG-950..952). studio.py (2,147 lines) keeps the
client region (lines 1148-1937 today: Client, StudioError, Result, the generated `api` block and `client-api
write|check`) and forwards every `op <verb>` to `mg_evidence op <verb>` (MG-956..959) with `MG_OP_PYTHON` set to its own
interpreter. Removal starts once MG-962's removal gate holds (every entry row, hex path-map commit ed4c34198845,
passing check); recording waits for the report's `complete`. Part 1 runs in two steps: 1a forwards the command forms
(entry, prereg, `deviations`, `deviation-summary` to the existing `mg_evidence run`, `deviations` and
`deviation-summary`), which touches no in-process importer; 1b removes the moved names together with their importers
(about 45 test files, the `evidence.r7_oracle_runner` export for old tests). Two new
tests: `governance.r7_no_duplicate_checks` (cmake -P, no build target) and `research.r7_runner_slim` (cmake -P driver,
registered only where midigenesis_ws and mg_evidence exist). Proposed split (cycle-time rule 7): part 1
run_experiment.py, part 2 studio.py; tasks are ordered so part 1 merges alone.

## Technical Context

**Language/Version**: Python 3.12 (run with `python -I`) for the two slim files; CMake 3.28 script mode for the checks.
**Primary Dependencies**: `mg_evidence run`, `run step` (MG-951), the run finish (MG-952), `run-all` (MG-950), `op plan|run|
studio|status` (MG-956), `op verify` (MG-957), `op replay|report` (MG-958), `op new-experiment|freeze` (MG-959),
`mg_evidence equiv` (MG-907), MG-962's report and path-map commit, MG-961's `governance.r7_thin_wrappers`.
**Storage**: no new data files; run folders and session folders keep their MG-951/956 layout.
**Testing**: `research.r7_runner_slim`, `governance.r7_no_duplicate_checks`, `governance.r7_thin_wrappers` (report mode
here, enforce in MG-965), every `research.r7_equiv_*`, `research.r6_e*` and the tests/r6/operator/** tests unchanged.
**Target Platform**: Windows x64 (record); Linux x64 dev runs through the same scripts.
**Project Type**: Python wrapper slimming plus governance and research tests.
**Performance Goals**: an M1 dev dry run through the slim runner at most 2x the old wall time (SC-006, logged).
**Constraints**: RUNNER_VERSION `r6-runner/1.0.0` unchanged; frozen.json and its pinned files, prereg.lock.json pins and
deviation-log registration rows byte-identical; freeze.py, stats.py, theory_reference/, citations.py untouched; no
`--bin-root` in tests; nothing walks out/ (out/r6-holdout pruned first where any search touches out/); no network.
**Scale/Scope**: about 60 functions leave run_experiment.py and about 70 leave studio.py; about 80 in-process importers
to dispose of (table below).

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: no new build target; checks are CMake scripts |
| II Offline, deterministic | pass: no network; comparisons on dev dry/mock runs and planted copies |
| III Modular, safe integrations | pass: mg_evidence stays Qt-free; secret-like refusal moves with op (MG-908) |
| IV Verified MIDI correctness | pass: songs compared byte for byte in research.r7_runner_slim |
| V Test-first, evidence | pass: planted failing cases for both new tests; OK line only on a full pass |
| VI Honest quality | pass: a function without a passing row stays as a named exemption |
| VII Provenance, license | pass: registration files and hash-pinned Python untouched |

Post-design re-check: pass.

## Command forms kept (row O9 contract, detail in contracts/slim-wrappers.md)

| file | form | forwards to |
|---|---|---|
| run_experiment.py | `Exx [--bin-root DIR\|--dev-bin DIR] [--dry-run] [--mock] [--use-fallback] [--seeds L] [--out DIR] ...` | `mg_evidence run --entry Exx ...` |
| run_experiment.py | `--entry docs/lab/experiments/<name>/prereg.md [--bin DIR]` | `mg_evidence run --entry <prereg> ...` |
| run_experiment.py | `analysis-step --state RUN_OUT/.mg-run/state.json` | kept in Python (loads eNN/analysis.py) |
| run_experiment.py | `deviations <run_dir> [--write]`, `deviation-summary <run_dir>... [--out FILE]` | `mg_evidence deviations` / `mg_evidence deviation-summary` (present on main, tools/evidence/deviations.cpp) |
| studio.py | `op <verb> ...` for the nine verbs | `mg_evidence op <verb> ...` |
| studio.py | `client-api write|check --bin DIR` | kept (client region) |

mg_evidence location: `--evidence-bin DIR`, else `MG_EVIDENCE`, else the `--dev-bin`/`--bin-root`/`--bin` folder, else
the repository build trees in the runner's existing order; absent: exit 3 with
`error: mg_evidence not found (looked in: <list>)`.

## Condition 10 (keys the wrappers read)

| reader | key | class | emitter (cited at implement) | old default kept |
|---|---|---|---|---|
| run_experiment.py entry form | stdout `outcome: ...` line | required | MG-951 run finish | n/a |
| Context methods | step answer `stdout`, `stderr`, `exit` | required | MG-951 `run step` writer | n/a |
| Context.studio(poll=True) | step answer `poll` | optional | MG-951 `run step studio` | `None` (old `last_poll`) |
| Context.recorded | step answer `bytes_path` | optional (absent on a recorded-input refusal) | MG-951 | refusal raised as RecordedRefusal |
| studio.py op | none (stdout passed through unparsed) | n/a | n/a | n/a |

The emitter column is filled with tools/evidence/<file>.cpp:line when implement starts (the C++ lands in
MG-950..959 first); a missing required key fails with exit 5 naming the key and the answer file; in a run of record
that means fix and rerun. The old silent defaults of the removed code (`.get(..., d)`, `(x or {})`) are listed with
their class in docs/lab/engineering/rounds/round7/equivalence/runner-slim.md.

## Condition 5 (raises of the removed code)

| old raise | new record | exit |
|---|---|---|
| `Refusal` (Run preflight) | `outcome: not_run: <reason>` from mg_evidence run | 7 |
| `RecordedRefusal` | step answer with no bytes plus the attempt line; Context raises RecordedRefusal again | 0 (step) |
| `OpError(usage)` / `(validation)` / `(io)` / `(refused)` | mg_evidence op error object, same code string | 2 / 5 / 3 / 7 |
| `ValueError` (not a studio program) | step error.type ValueError | 5 |
| `RuntimeError` (no binaries for configuration X) | step error.type RuntimeError | 5 |
| any other exception | exit 1 internal (listed, not planted) | 1 |

## 5.3 code-identity fields

Declared before merge in the path-map proposal: manifest `scripts_r6_sha256` and `driving_clean` (MG-907),
runner-run.json `command` (MG-952), transcript header `skills[].sha256` (MG-961). This feature adds none; if the
transcript header's `operator_guide` or tool hash fields change because studio.py's bytes change, they are declared in
the proposal before merge, otherwise the comparison fails.

## Importer dispositions (FR-010)

| importer group | names used | disposition |
|---|---|---|
| tests/r6/eNN/test_eNN.py (15 files; e02, e63 and others call `validate`, some read `freeze` through the module) | `validate`, `freeze` | converted to start `mg_evidence run` (dry/mock) or point at the oracle export with a load-path-only diff |
| tests/r6/evidence_build/test_evidence_build_configurations.py | `validate`, `check_evidence_build`, `version_json`, `poll_process`, `bound_rows`, `exe`, `qt_path_env`, poller constants | preflight cases converted to `mg_evidence run`; poller names follow the C16 exemption rule |
| tests/r6/r7/test_helpers.py, test_recording_step.py, planted_e93.py | `Context`, `S`, `paired_test`, `one_sample_test`, `proportion_test`, `one_sided_of`, `shift_of`, `mde_of`, `tost_row_of`, `clean`, `write`, `read_recorded`, `read_listing`, `call_log_difference`, `RECORDED_INDEX`, `deviation_report`, `SECTION_BEGIN/END` | Context helpers kept; `read_recorded` cases moved to `run step recorded` |
| tests/r6/runner/* (plant.py, entry_plant.py, test_deviation.py, test_raw_p_only.py) | `Run`, `deviation_*`, `validate` | converted to the CLI forms; deviation cases follow the deviations decision |
| tests/r6/stats/test_multiplicity.py, test_null_wording.py | `render_md`, `wording_problems` (one import), CLI forms | converted to `mg_evidence run` finish fixtures |
| tests/r6/pipeline/orchestrator/test_pipeline_reuse.py | the runner command line (path constant) | unchanged (forms kept) |
| tests/r6/experiments.cmake, operator scaffold/skills/walkthrough cmake | command lines | unchanged (forms kept) |
| tests/evidence/equiv/refuses.cmake | command lines | unchanged |
| scripts/experiments/eNN/analysis.py (all) | `Context` methods, `S`, stats helpers | unchanged (Context kept) |
| scripts/experiments/evidence.py lines 139-140 | run_experiment import | MG-964 (until then a named exemption) |
| tests/r6/operator/** cmake, tests/evidence/registry/transcript.cmake | studio.py command lines | unchanged (forms kept) |

Any importer of a moved name not converted in the same commit keeps the name as a named exemption in
thin_wrappers_retained.txt; no test is deleted or weakened.

## Project Structure

```text
scripts/experiments/run_experiment.py                 # slimmed (part 1)
scripts/experiments/studio.py                         # forwarding + client region (part 2)
tests/governance/r7/no_duplicate_checks_test.cmake    # new
tests/governance/r7/no_duplicate_checks/moved.txt     # file|name|owner feature|C++ command
tests/governance/r7/no_duplicate_checks/planted_runner.py.txt
tests/governance/r7/thin_wrappers_retained.txt        # named exemptions (MG-961 file, extended)
tests/r6/runner/slim/runner_slim.cmake                # research.r7_runner_slim driver
tests/r6/runner/slim/cases.txt                        # O9 cases: form|argv|exit|error code
tests/r6/runner/slim/old_rev.txt                      # pinned old revision for the export
tests/governance/CMakeLists.txt, tests/r6/experiments.cmake   # registrations
docs/lab/engineering/rounds/round7/equivalence/runner-slim.md   # the equivalence log
```

**Structure Decision**: the moved-name list and the O9 cases are data files beside their drivers, so part 2 only
appends rows.

## Complexity Tracking

| item | why | simpler alternative rejected |
|---|---|---|
| about 5 h estimate | two large files plus importers | one 3-hour slot would leave importers half converted; split proposed |
