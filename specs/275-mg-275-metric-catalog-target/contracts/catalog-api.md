# Contract: `midigenesis/analysis/metric_catalog.h` and `metric_tool catalog-check`

```cpp
inline constexpr std::size_t kMetricCatalogTarget = 100;
MetricCatalogSummary metricCatalogSummary();                              // over metricRegistry()
MetricCatalogSummary summarizeCatalog(const std::vector<MetricSpec>& specs);  // any spec list (negative tests)
```

`metric_tool catalog-check <repo root>`: prints
`metric_tool catalog-check: <registered> registered, <unique> unique, <distinct> distinct after dedup (target 100), <gaps> field gaps, <untested> ids not named in tests/ (<n> covered only by the frozen baseline oracle)`, preceded by `merged:` and `frozen-baseline-only: <id>` lines (baseline ids named only by `tests/fixtures/metrics/baseline_v1.txt`, the `core.metric_baseline` oracle, count as named and are listed)
and one line per problem; exit 0 only when distinct >= 100, 0 field gaps and 0 untested ids
(PASS_REGULAR_EXPRESSION "distinct after dedup \\(target 100\\), 0 field gaps, 0 ids not named").

Registry JSON: each metric gains `"source": "<statement>"`; top level gains `"distinct_after_dedup"`.
Generated catalog: new `source` column and a "Catalog target" section.
