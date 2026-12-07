# Equivalence evidence: MG-929 `studio lab check-set` and `studio validity levels --summary rho`

Old: scripts/experiments/e43/analysis.py (`control_value`, `stratum_songs`, `signed_rho`, `song_rows`, `verdict`,
`cluster_rows`, `metric_rows`, `level_manifest`, `freeze_check`) with the scripts/experiments/stats.py methods they call
(`mean`, `median`/`quantile7`, `spearman`, `percentile_bootstrap_ci`, `cluster_bootstrap_ci`, `permutation_test`, `bh`,
`auc_mann_whitney`, `cliffs_delta`, `monotonicity`, `known_groups`), and `make_cases()` of scripts/experiments/e06 and
e60 (with Python `random.Random`). New: `mg::analysis::levels` (src/analysis/level_summary.cpp),
`mg::analysis::casesets` (src/analysis/case_sets.cpp), `mg::analysis::pyrandom` (src/analysis/py_random.cpp) behind
`studio lab check-set` and `studio validity levels --summary rho` (src/cli/studio_validity_sets.cpp). Comparison is
mechanical (CTest, per field: identical or within 1e-12) and estimates computed on synthetic inputs appear only in the
test fixtures, never in a summary or report. Input classes follow docs/lab/paper/v2/equivalence-checklist.md 1.3.

## Inputs

| Class | Input | Why it is allowed |
|---|---|---|
| D | `scripts/experiments/e06/cases.json` (990 cases) and `scripts/experiments/e60/cases.json` (120 cases) | the frozen case sets are experiment fixtures, not outcomes |
| I | the 24 main-set songs `tests/fixtures/r6/main/songs` planted in process (levels 0..5, seeds 20261203..20261205, 9 constructs) and the MG-717 manifest `tests/r6/metamorphic/levels/manifest.json` | planted-piece hashes only; no statistic, interval or verdict is computed on them |
| S | synthetic recorded `validity levels` results `tests/r7/validity_sets/fixtures/mg929/recorded*` (5 songs, 3 constructs, seeds of E43; one refused seed, one dropped construct, a constant metric, integer values, missing values) and their synthetic frozen manifest `levels/` | seeds and songs on no registered list |
| P | `recorded_planted` (2 output hashes changed), `planted_control` (a recorded metric named control.constant that rises with the level), planted case-set copies (one case changed, the seed field changed, one case removed), 5 and 216 changed hashes on the v1 entries | planted on D, S or I |
| D | `validity levels` output captured from the real studio on the dev passage `tests/r6/theory/fixtures/dev/cd.dc-chorale-k03min-0199.mgl` (dynamics, density; three seeds) | real-shaped input (checklist 1.9); not a registered input |

Goldens: `tests/r7/validity_sets/fixtures/mg929/goldens.json`, written by a scratch generator (`python -I`) that
imports e43/analysis.py, stats.py, e06 and e60 and runs E43's own `stratum_songs` with a fake context returning the
recorded synthetic envelopes, then `song_rows`, `metric_rows` (min clusters 3 and 12), `level_manifest` and
`freeze_check` (on a temporary root holding the synthetic manifest and frozen record), `make_cases()`, and stats.py and
`random.Random` on unit inputs.

## Results (old vs new)

| Case | Class | Old (Python) | New (C++) | Verdict | Test |
|---|---|---|---|---|---|
| E06 regeneration (sha256 of json.dumps(indent=1, sort_keys)) | D | 87b07cc9...56e2, equal to cases.json | same sha256; committed set matches | identical | core.r7_check_set, cli.r7_check_set |
| E60 regeneration | D | 8149edc2...6243, equal to cases.json | same sha256; committed set matches | identical | core.r7_check_set, cli.r7_check_set |
| planted case change / seed field / removed case | P | `frozen != make_cases()` | differs, 1 entry each (changed id, field seed, extra id) | same verdict | core.r7_check_set, cli.r7_check_set |
| level sets on the merged MG-894 build: in-process regeneration of the 24 songs vs `tests/r6/metamorphic/levels-v2` | I | (MG-717 builder) 216 entries equal | matches, compared 216, differing 0 | identical | core.r7_check_set |
| the same regeneration vs version 1 `tests/r6/metamorphic/levels` (kept byte-identical for pre-MG-894 results; MG-894 changed velocities) | I | level_set_mismatch, as E43 reports stratum M on MG-894 builds | level_set_mismatch, compared 216, differing > 0 | identical outcome | core.r7_check_set |
| v1 entries with 5 planted hashes | P | freeze_check: differing 5 | level_set_mismatch, differing 5 | identical (pinned) | core.r7_check_set_level_mismatch |
| version 2 regeneration (every hash changed) | P | differing 216 | level_set_mismatch, differing 216 | identical (pinned) | core.r7_check_set_level_mismatch |
| synthetic recorded set vs its frozen manifest | S | (True, compared 12, differing 0) | matches, same detail | identical | core.r7_check_set, cli.r7_check_set |
| planted recorded set | P | (False, differing 2: syn-01/density, syn-04/repetition) | level_set_mismatch, same entries | identical | core.r7_check_set, core.r7_check_set_level_mismatch, cli.r7_check_set |
| wrong frozen record | P | (False, reason manifest differs) | manifest_not_frozen, not compared | identical | core.r7_check_set, cli.r7_check_set |
| level_manifest sha256 (json.dumps(indent=1, sort_keys)) | S | goldens manifest_sha256 | same | identical | core.r7_check_set, cli.r7_check_set |
| song rows (status, pairs, value) | S | song_rows | equal per field | see counts below | core.r7_levels_summary, cli.r7_levels_summary |
| metric rows, min clusters 3 (bootstrap branch) and 12 (point branch): 35 rows each | S | metric_rows | equal per field | see counts below | core.r7_levels_summary, cli.r7_levels_summary |
| control verdicts, verdict counts, void | S | E43 summary | equal | identical | core.r7_levels_summary, cli.r7_levels_summary |
| planted control | P | control holds; void "S dynamics/control.constant" | holds; outcome void, same name | identical | core.r7_levels_summary, cli.r7_levels_summary |
| stats units: spearman with ties, permutation p exact (9 values) and seeded (20 values), bh, AUC, Cliff's delta, percentile bootstrap of the median, compensated sum | S | stats.py | equal | identical | core.r7_levels_summary |
| random.Random: str, int (0, 20261203, 2^40 + 7) seeds, control.random, shuffle, randrange(2^31), getrandbits | S | CPython 3.12 | equal | identical | core.r7_levels_summary |
| real-shaped `validity levels` output | D | keys read by stratum_songs | every key present; summary accepted | as required | cli.r7_levels_summary |

Field counts of the summary comparison (printed by core.r7_levels_summary): numbers identical: 1019 of 1019;
within 1e-12 only: 0 (every compared number is bit-identical).

Failure paths: a refused seed ends its song (status refused, no metric row), a dropped construct gives no pair, a
constant metric gives signed rho 0, a manifest that is not frozen is not compared, no regenerated entries never match;
usage errors exit 2, missing files 3, non-JSON 4, a list entry without seed or file 5.

## Proposed path-map rows (research-owned file docs/lab/round6/experiments-path-map.md)

| Old | New | Evidence |
|---|---|---|
| `scripts/experiments/e43/analysis.py` level_manifest, freeze_check | `studio lab check-set --manifest M --recorded LIST` (or `--regenerate-from levels:DIR`) | MG-929; core.r7_check_set, core.r7_check_set_level_mismatch, cli.r7_check_set |
| `scripts/experiments/e06/analysis.py` make_cases + `frozen != make_cases()` | `studio lab check-set --manifest cases.json --regenerate-from e06-cases` | MG-929; core.r7_check_set, cli.r7_check_set |
| `scripts/experiments/e60/analysis.py` make_cases + comparison | `studio lab check-set --manifest cases.json --regenerate-from e60-cases` | MG-929; core.r7_check_set, cli.r7_check_set |
| `scripts/experiments/e43/analysis.py` control_value, stratum_songs (raw table), signed_rho, song_rows, verdict, cluster_rows, metric_rows | `studio validity levels --summary rho --recorded LIST` | MG-929; core.r7_levels_summary, cli.r7_levels_summary |
