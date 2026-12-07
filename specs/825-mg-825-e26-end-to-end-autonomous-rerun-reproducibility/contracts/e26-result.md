# Contract: E26 result (MG-825)

- Run: `python -I scripts/experiments/run_experiment.py E26 --bin-root <evidence build>` from a clean tree after every
  other registered entry has a result.
- Files: results/E-26/{manifest.json, attempts.jsonl, deviations.md, result.json, result.md, census.json}.
- Outcome rules: support iff content_root(A) == content_root(B) == content_root(A') and the control is the only
  difference of its pair; contrary on any content mismatch A-B or A-A' (not_run lists included, as content);
  not_estimable with reason on a failed arm (arm, step, exit code), an invalid bundle, a missed or impure control, or a
  control file in an arm's bundle.
- result.json never holds a p-value; every mismatch appears in census.json.
- research.r6_e26 prints `r6_e26: OK` after the planted comparisons and the runner dry run.
