# Data model: `studio stats multiverse` (MG-904)

## Params (closed schema)
| key | type | notes |
|---|---|---|
| declaration | object | inline declaration (or `--declaration FILE`, read as JSON) |
| declaration_file | string | `--declaration FILE` |
| raw | string | `--raw FILE` (required) |
| manifest | string | `--manifest FILE` (optional; `raw_tables["raw.json"]` checked) |
| result | string | `--result FILE` (optional result.json) |
| frozen_estimate | number | optional |

Exactly one of declaration / declaration_file.

## Result (schema mg.stats.multiverse/1)
- `curve`: mg.multiverse.curve/1 exactly as stats.specification_curve (schema, entry, primary, frozen_estimate,
  frozen_source, declaration_sha256, raw_sha256, dimensions, n_full, sampled, seed, resamples, specifications, summary,
  note)
- `svg`: string, stats.curve_svg(curve)
- `svg_sha256`: hex string
- `raw_sha256`: hex sha256 of the raw file bytes (checked)
- `overrides`: {resamples: {registered, given}} when the declaration's resamples differ from 1999

## Refusal reasons (exit 2, studio.usage.data)
- "declaration unreadable: ...", "declaration names no raw table", "raw table sha256 differs from the declaration
  (copied from the run's manifest)", "raw table not listed in the source manifest (raw_tables)", "raw table sha256
  <got> differs from the source manifest <want>", "raw table is not JSON: ...", "raw table schema is not
  mg.multiverse.raw/1", validate_multiverse problems joined by "; ", "result.json holds no numeric primary.estimate",
  "frozen_estimate in the declaration differs from result.json", "frozen_estimate param differs from the declaration",
  "no frozen estimate: no result.json and no frozen_estimate in the declaration".
