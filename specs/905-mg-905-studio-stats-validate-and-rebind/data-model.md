# Data model: `studio stats validate` (MG-905)

## Options -> params
| option | param | notes |
|---|---|---|
| --reference-dir DIR | reference_dir | default tests/r6/stats/reference |
| --record FILE | record | default tests/r6/stats/cluster_bootstrap_coverage.json |
| --simulate | simulate (bool) | re-run the coverage simulation |
| --record-out FILE | record_out | only with --simulate |
| --out FILE | out | write the document |

## Validated-methods document (mg.stats.validated_methods/1)
- `generated_by`: "studio stats validate (never edited by hand)"
- `methods`: {id: {cases, failures [strings], function (C++), command, oracle (stats.py), reference
  ("tests/r6/stats/reference/<id>.json"), status ("validated"|"failed")}}; cluster_bootstrap_ci adds `min_clusters`
  (int or null) and `coverage_record` ("tests/r6/stats/cluster_bootstrap_coverage.json")
- `deviations`: [{id, date "2026-12-07", reason, old "stats.py:<fn>", new "mg::xstats::<fn>"}] in id order
- `notes`: stats.py notes (wilson_ci_clustered, not_validated) plus `ported`: {stats.py function: test} for the power
  and multiverse functions of MG-903/MG-904
- `schema`: "mg.stats.validated_methods/1"

## Coverage record (mg.stats.cluster_bootstrap_coverage/1)
As stats.py summarise_simulation: seed, replications, resamples, cluster_size, threshold, workers, seed_rule, cells
[{cell, statistic, icc, k, hits, coverage, mc_se, truth}], min_clusters, wilson_d4 {statistic, k, icc, method, hits,
coverage, mc_se, flag}.

## Result (schema mg.stats.validate/1)
`document`, `simulated` (bool), `record` (object when simulated, else null), `written` (file names of the outputs written,
without directories), `validated` (count), `failed` (count).
