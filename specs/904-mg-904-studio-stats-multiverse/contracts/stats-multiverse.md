# Contract: `studio stats multiverse`

```text
midigenesis_studio_core studio stats multiverse --declaration decl.json --raw raw.json [--manifest manifest.json] [--result result.json] [--params '{"frozen_estimate": 2.75}'] [--json]
midigenesis_ws studio stats multiverse ...   (same catalog entry)
```

- Side effect read (no file written); no song; exit codes 0, 1 (`studio.stats.oracle_error`), 2 (`studio.usage.params`,
  `studio.usage.data`). Envelope mg.studio.cli/1, `result` = MultiverseResult (data-model.md).
- Assembly: checks in multiverse_main order, then `curve = stats.specification_curve(decl, rows, frozen, source)`,
  `svg = stats.curve_svg(curve)`.
- Examples: planted robust table exit 0; raw file changed by one byte exit 2 with the declaration sha reason.
