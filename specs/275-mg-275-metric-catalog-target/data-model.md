# Data model: MG-275

- **MetricSpec.source** (new, trailing): non-empty statement; contains at least one register id (`S###`) or the phrase "original"; assigned per family.
- **MetricCatalogSummary**: registered (entries), uniqueIds, distinctAfterDedup (groups after transitive merge of high-overlap partners), mergedClusters (groups with > 1 id, ids in registry order, groups ordered by first member), perFamily (family -> count), perKind ("descriptor"/"conformance" -> count), baseline (count of baseline entries), incomplete ("<id>: <problem>" entries), meetsTarget (distinctAfterDedup >= 100 and incomplete empty).
- Field audit problems: "missing formula|units|direction|scope|confidence|unknown rule|source|fixture|family", "direction claims better", "bad target range", "duplicate id", "unknown overlap partner <id>", "bad overlap class".

Constant: `kMetricCatalogTarget = 100`.
