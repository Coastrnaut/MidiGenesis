# Contract: claims text (MG-755)

1. Top-level `midigenesis_ws` usage, album line: `midigenesis_ws album <verbs> DIR ...` where `<verbs>` is the
   `|`-joined set of verbs of `midigenesis_ws album` usage (today: show|set|add-track|sequence|check|metrics|history|export).
2. Header `include/midigenesis/analysis/analysis.h`, `metricCatalog()` declaration comment: one integer equal to
   `metricCatalog().size()` and the words `metric registry`.
Test outputs: `r6_ws_album_usage_verbs_check: OK`, `r6_metric_catalog_comment_check: OK`; on failure `FAIL <reason>`.
