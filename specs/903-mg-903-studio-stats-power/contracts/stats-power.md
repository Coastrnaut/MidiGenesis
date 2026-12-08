# Contract: `studio stats power`

```text
midigenesis_studio_core studio stats power --entry E02 [--experiments FILE] [--params '{"searches": false}'] [--json]
midigenesis_studio_core studio stats power --params '{"units_text": "n = 24 songs, Wilcoxon signed-rank, one-sided alpha 0.05, d 0.6"}'
midigenesis_studio_core studio stats power --params '{"design": {"test": "wilcoxon", "n": 12, "effect": 0.6, "search": true}, "reps": 2000}'
midigenesis_ws studio stats power ...   (same catalog entry)
```

- Side effect read; no song; exit codes 0, 1 (`studio.stats.oracle_error`), 2 (`studio.usage.params`,
  `studio.usage.data`). Envelope mg.studio.cli/1, `result` = PowerResult (data-model.md).
- Assembly: entry/units: `sizing = stats.size_entry(text, reps, seed, searches)`, `freeze_problem =
  stats.freeze_problem(sizing)`; design: `row = stats.<test function>(args)`, `n_for_power` / `mde` as size_entry
  searches; None, NaN and infinities as null.
- Examples: `--params '{"design": {"test": "retrodesign", "true_effect": 0.2, "se": 0.1}}'` exit 0;
  `--params '{"design": {"test": "ttest", "n": 3}}'` exit 2; `--entry E-x` exit 2.
