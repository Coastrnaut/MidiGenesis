# Contract: E47 result (MG-803)

`analyze(ctx)` returns the runner result dict:

| field | meaning |
|-------|---------|
| outcome | support, null, contrary or not_estimable |
| reason | not_estimable only |
| primary | metric `recall@0.15 minus random-locator expectation (per song)`, estimate (HL shift), interval (95%), interval_method `percentile_bootstrap`, p_raw, test `wilcoxon_signed_rank_exact` or `sign_test`, sided `greater`, n, mde, mde_unit |
| song_differences | per song: song, pairs, mentioned, recall, baseline, difference |
| arms | per arm tally (critic@0.10/0.15/0.25, guard, diagnose, mock) |
| secondaries | `E47.secondary.*` rows with BH-adjusted p where a p exists |
| rt_c05_1 | points_away share, upheld (share > 0.25) |
| mapping_sha256 | the product's mapping hash (equals tests/r6/e47/frozen-mapping.json) |
| coverage | per song: calls, skipped pairs and reasons, exclusions |
| cost_usd | 0 |
