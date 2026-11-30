# Data model: MG-257

## MetricSpec (registry entry)
| Field | Type | Rule |
|---|---|---|
| id | string | unique; baseline IDs immutable |
| category | MetricCategory | existing enum (6 values) |
| family | string | e.g. `baseline.harmony`, later `pitch`, `interval`, `harmony.ext` |
| version | int | >= 1 |
| baseline | bool | true for the 39 round-1 metrics only |
| kind | enum Descriptor/Conformance | see research R4 |
| formula | string | exact computation in words/math |
| units | string | raw units (baseline: normalized ratio units) |
| direction | string | what a higher value means; never "better" |
| targetLow, targetHigh | double | advisory genre-neutral range within [0,1] |
| scope | string | note/melody-line/track/section/song |
| confidence | string | how confidence is derived |
| unknownWhen | string | conditions producing `unknown` |
| overlap | string | `independent` / `shared-input: ids` / `high-overlap: ids` |
| fixture | string | reference fixture(s) that exercise it |

## MetricValue (all-metrics result)
id, raw (double), units, value (normalized [0,1]), confidence [0,1], unknown (bool), explanation.
Baseline entries: raw = value (normalized), units from spec.

## Baseline snapshot
Header `# mg.metrics baseline snapshot schema=mg.metrics.v1 baseline_metrics=39 fixtures=7`, then per
fixture × baseline metric (catalog order) a line as in research R2. LF line endings.

## State
Registry is static and immutable at runtime; frozen snapshot changes only with a schema bump.
