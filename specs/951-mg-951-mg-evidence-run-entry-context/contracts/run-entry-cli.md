# Contract: `mg_evidence run` and `mg_evidence run step` (MG-951)

```text
mg_evidence run --entry Exx [--bin-root DIR | --dev-bin DIR] [--dry-run] [--mock] [--use-fallback] [--seeds LIST]
                [--out DIR] [--evidence-dir DIR] [--root DIR] [--clock T] [--python EXE]
mg_evidence run --entry docs/lab/experiments/<name>/prereg.md [--bin DIR] [--root DIR]
mg_evidence run step <studio|setup|mcp|legacy|keep-song|song-path|exclude|note|recorded|declare> --run RUN_OUT --call FILE
python -I scripts/experiments/run_experiment.py analysis-step --state RUN_OUT/.mg-run/state.json   (started by run)
```

| case | output | exit |
|---|---|---|
| recorded outcome (support, null, contrary, not_estimable) | `outcome: <o>[: reason]` | 0 |
| a preflight refusal, analysis_error, cluster gate, or not_run from the analysis | `outcome: not_run: <reason>` | 7 |
| invalid analysis result | `error: invalid analysis result: <p>` on stderr, then the outcome line | 5 |
| a missing required studio key (condition 10) | `outcome: not_run: technical_failure: missing_key <key> in <recorded file>` | 5 |
| registered result exists | `error: a recorded result exists in <dir>; a recorded outcome is never re-run` | 7 |
| bad entry id, `--bin-root` with `--dev-bin`, bad `--seeds`, unknown entry | `error: ...` (run_experiment.py texts) | 2 |
| entries file unreadable, output folder not writable | `error: ...` | 3 |
| prereg form: path rule 2; no lock 7 not_frozen; changed 7 freeze_mismatch; fixture 7 fixture_mismatch; run.py exit 0 → 0, else 5 | run_experiment.py texts | as listed |

Step exits: 0 answered (the studio exit is in the answer), 2 usage, 3 run folder or call file unreadable, 5 with
error.type RuntimeError (no binaries for configuration X), ValueError (program P is not a studio CLI program) or
TechnicalFailure (a missing required key; a recorded-input refusal is an answer with no bytes, exit 0, plus the attempt
line).

Run files: manifest.json, attempts.jsonl, deviations.md, result.json, result.md (rendering: MG-952), recorded/ and the
songs run folder. Keys read from studio output: plan.md census. Secret-like refusal (MG-908) on every argv.
Verdict tests print `r7_run_entry: OK` / `r7_runner_context: OK` only when every comparison is identical and each
planted failing verdict failed as expected.
