# Equivalence report: `mg_evidence run --entry` against run_experiment.py (MG-951)

Old code: `scripts/experiments/run_experiment.py` main, Run (init, checks, analyze, check_cluster_counts, validate call,
manifest), Context (studio, _record, _keep_outputs, keep_song, song_path, workspace_import, mcp, legacy, evidence,
recorded, check, exclude, log) and entry_main. New code: `tools/evidence/run.cpp`, `run_state.cpp`, `run_steps.cpp`,
`run_prereg.cpp` (with the MG-952 finish in `run_render.cpp`) and the `analysis-step` subcommand with its
ForwardingContext in run_experiment.py (the runner path itself is unchanged and stays the oracle).

## Inputs and classes

Only D, S and P inputs (no registered input, no R6-004 song, no provider, never out/r6-holdout):

- P: planted roots of `tests/r6/runner/plant.py` (fixture entries E90..E97, frozen in the temporary root) with the dev
  binaries through `--dev-bin`, `--dry-run`, `--clock 2026-12-01T00:00:00Z`.
- S: the stand-in analysis `tests/r6/r7/run_routes_analysis.py` (planted as E93's analysis) driving every Context
  route over `tests/fixtures/mgl/valid/reference_plan.json` and the dev song `tests/fixtures/r6/main/songs/main-01.mgl`.
- D: the dev studio, workspace, MCP host and legacy binaries of the slot build.

Both runners run one after the other on the same planted root (the first run's `out/` is moved aside), so run ids,
song folders and paths are identical. The test is `evidence.r7_run_entry` (`tests/r6/r7/run_entry_check.py`).

Declared volatile in the comparison (not a runner difference): the `setup` attempt line's envelope_sha256 and the
MCP `song.read` answer_sha256, because `midigenesis_ws import` prints fresh workspace and revision ids (uuid v7) on
every call; the MCP error answer of the same batch keeps its hash compared, so the hashing itself is checked. A broken
frozen.json is a traceback (exit 1) in the oracle and exit 5 naming the file in the new runner (condition 5).

## Per-field verdicts

Every file under `out/` compares byte for byte: attempts.jsonl (every `check`, `studio`, `setup`, `mcp`, `legacy`,
`exclusion`, `stats` and `technical_failure` line, seq included), recorded/call-NNNN.json and recorded/index.jsonl,
songs/<arm>/... and songs/index.csv (CRLF rows, minimal quoting), result.json, result.md, deviations.md and
manifest.json; `mg_evidence equiv compare` on each run folder reports identical. Exit codes and the outcome line agree.

## Planted cases (both runners, same verdict)

| Case | Expected |
|---|---|
| routes (E93 stand-in) | exit 0; all attempt kinds; recorded refusals no_manifest, unlisted, other_run, missing, hash_mismatch; taken song name `_2`; env/cwd perturbation label |
| E90 null, E91 not_estimable, E94 support | exit 0 |
| E92 unvalidated method / with `--use-fallback` | exit 7 / exit 0 with the fallback deviation |
| E95 Holm p in the raw field, E97 missing MDE, unknown registry key | exit 5, invalid_result |
| E96 missing analysis | exit 7 |
| cluster bootstrap below the minimum | not_run, cluster_count check |
| analysis exception | exit 7, `analysis_error: ValueError` |
| changed entry, no claim-table rules, no validated methods | refusal at the same check |
| registered without an evidence-build record, dirty tree, fixture mismatch | refusal at the same check |
| prereg not frozen, intact, fixture changed, run.py changed | 7, 0, 7, 7; results/run.json identical |
| planted extra byte in result.json | reported by the byte comparison and by `mg_evidence equiv compare` |

New-runner-only cases: the analysis step killed without a report (`os._exit`) gives not_run
`analysis_error: analysis_step_failed` with exit 7; a studio envelope without `ok` (the MG-915 stand-in CLI with a
planted studio.json) gives not_run `technical_failure: missing_key ok in recorded/call-0001.json`, exit 5, and a
`studio_key` technical_failure attempt line; `run step call-log` equals `call_log_difference` on the exact, extra,
reordered and missing call lists.

## Condition 10: old silent defaults

| Old default | New class |
|---|---|
| studio envelope `env.get("ok")` (missing key read as false) | required: missing gives TechnicalFailure, exit 5 (declared) |
| a studio stdout that is not a JSON object | required: TechnicalFailure (declared); no stdout keeps the null envelope |
| MCP `result.get("isError")` | required when `result` is present |
| MCP `error.get("message")` | required when `error` is present |
| `ctx.evidence` result keys exclusions, technical_failures, cluster_bootstraps | required (code 5 missing_key / key_type gives the technical_failure line, as before) |
| request `model` / `provider` for kept songs | optional (absent means empty) |

## Condition 5: raise map

| Old raise | New |
|---|---|
| ValueError (program not a studio CLI) | step error type ValueError, re-raised by the forwarding context with the same text |
| RuntimeError (no binaries for a configuration) | step error type RuntimeError, same text |
| FileNotFoundError (missing executable) | step error type FileNotFoundError |
| TechnicalFailure (new, BaseException) | the analysis step reports it; the run ends not_run, exit 5 |
| an exception in the analysis | analysis.json carries {type, message}; not_run `analysis_error: <Type>`, exit 7 |

## Declared differences (5.3)

- runner-run.json `command` reads `mg_evidence run --entry ...` (MG-952).
- runner.log (written by run-all, MG-950) differs only in stderr text when an analysis prints to stderr.
- The prereg form runs run.py through `mg_evidence_poll exec` with the same 3600 s timeout; a timeout exits 5 naming it and
  writes no results/run.json (Python raised TimeoutExpired, a traceback).
- A missing `ok` or a non-object studio envelope stops the run (condition 10); Python read it as false.

## Step overhead

Each Context call costs one `mg_evidence run step` process start (state read and write, one JSON line). The measured
overhead is logged by `evidence.r7_run_entry` per run (both runners' wall time); the plan goal is under 0.3 s per
studio call.
