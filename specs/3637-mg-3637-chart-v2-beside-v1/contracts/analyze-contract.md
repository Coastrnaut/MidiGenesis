# Contract: chart analyze with an original

- Core: `analyzeChart(source, dialect, options)`; new optional `options.original` (string, MG Chart text, same dialect).
- CLI: `studio chart analyze CHART --dialect D --weights P [--original O_FILE]`. O_FILE is refused under the holdout
  folder like the chart and read with the same 262,144-byte limit.
- MCP: `chart.analyze` input gains `original` (string, 1..262144 characters).
- Output: unchanged without `original`; with it, the extra `chart_v2` object described in [../data-model.md](../data-model.md).
  The output schema lists `chart_v2` as optional, so the schema stays valid for both.
- Errors: a non-string or empty `original` is `chart.analysis.original`; an unreadable O gives the reader's error code.
- The frozen definition is [chart-v2-definition.txt](chart-v2-definition.txt), SHA-256
  `8b6251709f7712c2b5b0f1b419d854a4df7d82fe63391768b85e2323adb88fa7` over its LF bytes.
