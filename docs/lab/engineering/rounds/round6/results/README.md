# Round 6 results

One folder per recorded experiment, `E-NN/`, written by `python -I scripts/experiments/run_experiment.py ENN` on the
evidence build (manifest.json, attempts.jsonl, deviations.md, result.json, result.md). A recorded outcome is never
re-run.

The registry (MG-679, R6-058) lists every entry of docs/lab/round6/experiments-r6.md, run or not, with its evidence
weight, claim family, claims and reasons, status (`not_run`, `not_estimable`, `run`), outcome and the recorded primary
values (estimate, interval, raw p, MDE) and file hashes. Null, contrary and not-estimable results are listed like
supporting ones; nothing is selected and no value is typed by hand.

| File | What it is |
|---|---|
| `registry.json` | `mg.r6.results_registry/1`, built from the result files only |
| `registry.md` | the paper table rendered from the registry (the research lead copies from it; the paper is edited only by the research lead) |
| `corpus-census.json` | the recorded-plan corpus census of MG-664 (not an experiment result; not read by the registry) |

After every recorded run: `python -I scripts/experiments/evidence.py results write` and commit both files.
`python -I scripts/experiments/evidence.py results check` (CTest `governance.r6_results_registry`) fails when an entry is
missing, an outcome differs from its result file, a result file names another entry hash, weight or family, a result
lacks its manifest, or a folder belongs to no entry.
