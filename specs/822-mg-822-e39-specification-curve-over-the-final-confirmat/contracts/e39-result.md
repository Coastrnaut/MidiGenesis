# Contract: E39 result (MG-822)

- Run: `python -I scripts/experiments/run_experiment.py E39 --bin-root <evidence build>` (the analysis runs no binary;
  the runner still records the evidence build in the manifest).
- Files: results/E-39/{manifest.json, attempts.jsonl, deviations.md, result.json, result.md, curves/ENN.json,
  curves/ENN.svg}.
- result.json: see data-model.md; never a `p_raw` on the primary; every registry primary appears in `per` or `not_run`.
- research.r6_e39 prints `r6_e39: OK` after the self-check, the control dry run and (once of record) the result check.
