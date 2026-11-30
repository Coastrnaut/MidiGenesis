# Research: MG-275 Metric catalog target

## Existing code inspected

- `metric_registry.cpp`: 39 frozen baseline specs + 12 round-2 families (MG-258..MG-269) = 110 unique ids;
  `MetricSpec` already carries formula, units, direction, target range, scope, confidence, unknown rule, overlap and
  fixture; no source field. `registryJson` / `registryMarkdown` generate the checked docs.
- Overlap declarations: 6 "high-overlap" entries forming 4 groups (scale_alignment/chromaticism,
  cadence_strength/final_resolution, contour_variety/contour_reversal_rate, syncopation/meter_coherence) -> 106
  distinct after deduplication (>= 100).
- Family research (`specs/257..269-*/research.md`) names the sources used per family; register feature map in
  `docs/research/sources.json`.
- Existing count assertions are lower bounds per family (`metricCount() >= ...`); none enforces the round-2 target.

## Decisions

- **Dedup by declared high overlap** (transitive union): uses the catalog's own reviewed overlap analysis rather
  than a statistical correlation that would depend on fixtures. Limitation: overlap declarations are reviewed
  judgements; correlated but undeclared metrics would be counted separately (documented).
- **Family-level sources** stored per metric: one statement per family taken from that family's research (no new
  claims). Baseline: round-1 original formulas audited by MG-257, vocabulary MusPy (S030) and jSymbolic (S031).
  Audio: Timbre Toolbox / onset-detection literature cited in MG-269 research (not in the shared register) plus
  register S028/S029 - stated as such.
- **Additive schema field**, schema id unchanged: existing consumers (`protocol_check.py` reads ids) unaffected.
- **Test-name coverage by text search** of `tests/` (excluding fixtures): cheap, Qt-free and catches untested ids.
- Rejected: correlation-based dedup on reference fixtures (fixture-dependent); adding filler metrics (target
  already met honestly).

## Sources

No new external source: the feature audits existing entries (S030, S031 and the per-family sources already in the
register, see `docs/research/source-register.md`). Register feature map for MG-275 (S019, S022, S029, S030, S031,
S032) unchanged; S032 Yang and Lerch 2020 supports reporting descriptor distributions rather than a single quality
number, consistent with "metric estimates are not claims of quality".
