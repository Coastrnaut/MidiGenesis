# Contract: MCP usability (MG-627)

All changes are additive; default outputs keep every existing field with its meaning. Each row has a contract test
in `tests/core_standalone/mcp_usability_check.cpp` (test function in the last column).

| id | tool | input change | output change | errors | test |
|---|---|---|---|---|---|
| C-1 | score.summary | - | track `index`, `id`, `active_sections[]` | - | `checkActivityMap` |
| C-2 | score.sections | - | item `active_tracks[]` | - | `checkActivityMap` |
| C-3 | score.harmony | - | `roman` derived when stored is empty; `roman_source` | - | `checkRoman` |
| C-4 | metrics.styles (new) | `{}` | `styles[]` {name, calibrated, calibrated_metrics, degenerate_bands, degenerate_metric_ids, advisory_metrics}, `schema_version`, `note` | - | `checkStyles` |
| C-5 | evaluate.metrics | `track`, `section`, `from_bar`, `to_bar`, `compact` | `scope`, `compact`; item `band_degenerate`; only `id`, `confidence`, `unknown` required (descriptors and prose omitted in compact) | `mcp.evaluate.unknown_track` (`/track`), `mcp.evaluate.unknown_section` (`/section`), `mcp.evaluate.scope` (empty pointer: section with bars, or reversed bars); `mcp.evaluate.unknown_style` (`/style`) message names `metrics.styles` | `checkScope`, `checkCompact`, `checkDegenerate`, `checkStyles` |
| C-6 | evaluate.diagnose | - | flagged `track_name` | - | `checkDiagnoseTrack` |
| C-7 | evaluate.compare | - | objective `a_score`, `b_score`, `a_value`, `b_value` | - | `checkScoreLabels` |
| C-8 | evolve.rank | - | `values[]` `score`, `metric_value` | - | `checkScoreLabels` |
| C-9 | evolve.search | `compact` | objectives `score`/`metric_value`; genome region; `rejected_gene`; `compact`, `individuals_omitted` | `mcp.evolve.no_candidate` names gene, track, region | `checkSearchGene`, `checkCompact`, `checkScoreLabels` |
| C-10 | journey | - | ≤ 8 calls, named metric below/above → within (calibrated, non-degenerate), gate passes | - | `checkJourney` |

Compact rule: `evaluate.metrics` with `compact:true` keeps `id`, `value`, `confidence`, `unknown` and the style fit (advisory range only without a style) and omits `family`, `kind`, `version`, `raw`, `units`, `explanation`, `direction`; `evolve.search`
with `compact:true` returns `individuals: []` and `individuals_omitted = evaluations`. Size: compact full-page
metrics ≤ 50% of the default bytes.

Degenerate rule: `band_high - band_low <= 2 × 0.02 + 1e-9` → `band_degenerate: true`, `fit_source: advisory`, fit
from the advisory range.
