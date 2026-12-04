# Contract: run_experiment.py

```text
python -I scripts/r6/run_experiment.py Exx [--bin-root DIR | --dev-bin DIR] [--dry-run] [--mock] [--use-fallback]
       [--seeds 1,2,3] [--out DIR] [--evidence-dir DIR] [--root DIR] [--clock 2026-01-01T00:00:00Z]
```

| Exit | Key (R6-061) | When |
|---|---|---|
| 0 | ok | analysis ran; outcome support, null, contrary or not_estimable |
| 2 | usage | unknown option or entry id, --dev-bin with a registered run; nothing written |
| 3 | io | output folder not writable, entry file unreadable |
| 5 | validation | the analysis returned an invalid result (result records not_run: invalid_result) |
| 7 | refused | any not_run (freeze_mismatch, analysis_missing, rules_not_frozen, wrong_build, fixture_mismatch, dirty_tree, method_not_validated, or not_run from the analysis); a recorded result exists (nothing written) |

Stdout: one line `outcome: <word>[: <reason>]`. Stderr: diagnostics. Files: manifest.json, attempts.jsonl,
deviations.md, result.json, result.md (+ runner-run.json in --evidence-dir).
