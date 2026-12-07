# Contract: `studio stats adjust`

```text
midigenesis_studio_core studio stats adjust --registry R --p-file P.json [--json]
midigenesis_studio_core studio stats adjust --params '{"correction": "holm", "p": [...]}' [--json]
midigenesis_ws studio stats adjust ...   (same catalog entry)
```

- Side effect read; no song; the registry and p files are read, never written. Exit codes 0 (result), 1
  (`studio.stats.oracle_error`), 2 (`studio.usage.params`, `studio.usage.data`). Envelope mg.studio.cli/1, `result` =
  AdjustResult (data-model.md).
- Assembly: registry form `families` = stats.adjust_families(reg, raw); list form `rows` = stats.holm(cells, alpha)
  or stats.bh(cells, q), cells = list(zip(ids or range(n), p)).
- Examples (executed by the catalog check): `--params '{"correction": "holm", "p": [0.01, 0.04, 0.03]}'` exit 0;
  `--params '{"correction": "bonferroni", "p": [0.1]}'` exit 2.
