# Contract: mg.chart.format/1

One JSON object, identical on all three surfaces (FR-010, FR-012); fields in data-model.md order, keys sorted as the
project's JSON writer sorts them.

## Core
`Result<FormatPreview> previewFormat(std::string_view text, Dialect dialect)`; `toJson(const FormatPreview&)`. Never
fails for chart content (refusals are a verdict); errors only for internal faults.

## CLI
`studio chart format <file.mgchart> <industrial|funk>`
- stdout: the object; exit 0 for `identical` and `refused`.
- usage error: `studio.usage.chart`; unreadable file: `studio.io.chart`; holdout path:
  `studio.refused.chart.holdout_path` (existing codes). No `--out`, no write option.

## MCP
Tool `chart.format_preview`, read-only.
- Input: `{ "text": string, "dialect": "industrial"|"funk" }` or `{ "project_id": string }` (the head version's chart
  source and dialect, MG-3573); exactly one form, else the registry's argument error.
- Output: the object. No path argument, no write effect, no provider call.

## Example (abridged)
```json
{"schema":"mg.chart.format/1","rules":"mgchart-format/1","dialect":"funk","verdict":"identical",
 "changes":[{"line":12,"col":10,"end_col":22,"kind":"variant","rule":"funk.n_bracket_chord/1",
   "old":"[E3 A3 C#4]","new":"E3,A3,C#4"}],
 "diff":"--- source\n+++ formatted\n@@ -12 +12 @@\n-N 11:0.4:[E3 A3 C#4]:56\n+N 11:0.4:E3,A3,C#4:56\n", ...}
```
