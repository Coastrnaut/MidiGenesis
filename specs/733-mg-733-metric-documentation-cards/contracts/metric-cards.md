# Contract: `studio metrics card` with results and pages (MG-733)

```text
midigenesis_ws studio metrics card <id>|--all [--results <file>[,<file>...]] [--markdown <folder> [--overwrite]] [--json]
```

| case | exit | code |
|---|---|---|
| card(s) printed / pages written | 0 | |
| no id and no --all, id with --all, `--markdown` without `--all`, absolute or `..` results path | 2 | studio.usage.metric_id / studio.usage.markdown / studio.usage.results |
| results file unreadable, markdown folder missing | 3 | studio.io.results / studio.io.output |
| result file not JSON, wrong schema, missing or malformed entry_hash, unknown verdict word, unregistered metric or partner, metric repeated in a file, second source for a field, bad interval, unknown id | 5 | studio.validation.results / studio.validation.unknown_metric |
| a page exists and no --overwrite | 7 | studio.output.exists |

On success with `--markdown` the output is `{schema: "midigenesis.r6.metric_cards.v1", count, cards, pages: {folder,
written}}`; without it as MG-730 plus the new card fields. Card fields: [data-model.md](../data-model.md).

## Result file

```json
{"schema": "midigenesis.r6.metric_card_results.v1", "entry": "E41", "entry_hash": "<64 hex>",
 "metrics": [{"metric": "pitch.range", "relations": {"transpose": "holds"},
              "known_groups": {"verdict": "supported", "estimate": 0.81, "interval": [0.7, 0.9]},
              "monotonicity": {"verdict": "undetermined"},
              "redundancy": {"cluster": "c3", "partners": [{"metric": "pitch.span", "rho": 0.91}]}}]}
```

A verdict in a result file is never `untested` (that is the absence of a result).

## Core (Qt-free) entry points

`parseCardResults(files)` -> results or error message; `metricCardFullJson(spec, results)`;
`metricCardMarkdown(spec, results)`; `metricCardsIndexMarkdown(results)`; `qualityReadings(text)`.
Determinism: same inputs, byte-identical JSON and Markdown.
