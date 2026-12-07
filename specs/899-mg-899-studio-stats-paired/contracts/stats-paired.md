# Contract: `studio stats paired` (MG-899)

`studio stats paired [--data FILE] [--params JSON] [--test wilcoxon|sign|permutation] [--zero-method M]
[--alternative two-sided|greater|less] [--hl] [--resamples N] [--seed S] [--level L] [--mde-power P] [--alpha A]
[--reps R] [--tost-margin M] [--json]` on midigenesis_ws and midigenesis_studio_core. No song.

Result in the mg.studio.cli/1 envelope (command `stats paired`), fields in data-model.md. Every number equals stats.py:

- test wilcoxon: `stats.wilcoxon_signed_rank(diffs, zero_method)`, method `wilcoxon_signed_rank_exact`
- test sign: `stats.sign_test(diffs, zero_method)`, method `sign_test`
- test permutation: `stats.permutation_test(diffs, seed, PERMUTATION_FLIPS)`, method `permutation_test`
- hl: `stats.hodges_lehmann(diffs or clusters=..., resamples, seed, level)`
- mde: `stats.mde(lambda e: stats.power_wilcoxon(n, e, alpha, reps, POWER_SEED)["power"], mde_power)`
- tost: `stats.tost_paired(diffs, tost_margin)`

Exit codes: 0 ok (including not estimable); 2 `studio.usage.params` (unknown param, bad enum, one-sided permutation,
bad margin, duplicate data key, missing input) or `studio.usage.data` (unreadable or non-object data file); 1
`studio.stats.oracle_error` (stats.py raises, e.g. Pratt above 300 pairs) or internal. Side effect: read.
