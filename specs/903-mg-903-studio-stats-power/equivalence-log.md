# Equivalence log: `studio stats power` (MG-903, FR-013)

Each stats.py function ported in MG-903 (C++ in src/analysis/experiment_stats_power.cpp, Qt-free mg_core), the
`studio stats power` form that exposes it, and the tests that prove equality. stats.py and freeze.py are unchanged
(`git diff main -- scripts/experiments/stats.py scripts/experiments/freeze.py` is empty); stats.py stays the parity
oracle. Inputs: tests/r6/stats/power_reference.json, synthetic designs, the make_pins.py POWER_CALLS and the two
hand-built entries of tests/r6/stats/r7/data/power-entries.md (dev, synthetic and planted inputs only).

| stats.py function | C++ (mg::xstats::) | `studio stats power` form | proving tests |
|---|---|---|---|
| `_wilcoxon_critical` (stats.py:861) | wilcoxonCritical | design wilcoxon (inside) | core.r7_stats_power (pins), governance.r6_stats_parity |
| `power_wilcoxon` (882) | powerWilcoxon | design `wilcoxon` | core.r7_stats_power, governance.r6_stats_parity, cli.r7_stats_power |
| `power_sign` (903) | powerSign | design `sign` | same |
| `power_mcnemar` (918) | powerMcnemar | design `mcnemar` | same (n_max 2000 search: OverflowError -> exit 1 `studio.stats.oracle_error`, as stats.py raises) |
| `wilson_halfwidth` (934) | wilsonHalfwidth | design `wilson_halfwidth` | same |
| `newcombe_halfwidth` (940) | newcombeHalfwidth | design `newcombe_halfwidth` | same |
| `spearman_halfwidth` (949) | spearmanHalfwidth | design `spearman_halfwidth` | same |
| `power_tost` (959) | powerTost | design `tost` | same |
| `retrodesign` (968) | retrodesign | design `retrodesign` | same |
| `power_binomial_less` (984) | powerBinomialLess | design `binomial_less` | same |
| `n_for_power` (992) | nForPower | design `search: true` (n_for_power) | same |
| `binomial_mde` (1020) | binomialMde | design `binomial_mde` | same |
| `design_effect` (847), `effective_n` (852) | designEffect, effectiveN | designs `design_effect`, `effective_n` | same |
| `size_entry` (1036) | sizeEntry | `units_text`, `entry` | core.r7_stats_power (16 size_entry pins incl. Unicode and whitespace texts), governance.r6_stats_parity (every entry of experiments-r6.md, searches off), cli.r7_stats_power |
| `freeze_problem` (1103) | freezeProblem | `units_text`, `entry` (`freeze_problem` key) | same |
| freeze.py `entry_texts` / FIELD | entryField, normalizeEntryId | `entry` (+ `experiments`) | core.r7_stats_power (entry-id and field checks), cli.r7_stats_power |

Proposed experiments-path-map rows for research (condition (a)): `stats.py size_entry` -> `studio stats power
--entry Exx`; `stats.py power_* / *_halfwidth / retrodesign / binomial_mde` -> `studio stats power --params
'{"design": {...}}'`.

Results: see the group's final report (slot-5, feat/mg-903-905-stats-parity-2) and the gate ctest logs.
