# Contract: sources, citations and rates

## `studio critique check ... [--sources] [--tool-results FILE]`

`--sources` adds `sources` (`mg.critique.sources/1`: `{schema, entries}`). `--tool-results FILE` adds `citations`
(`mg.critique.citations/1`). FILE is a JSON list of ids, or of objects with a string `id`. Without the options no byte changes.
Exit 2 `studio.usage.critique_check` for a bad id list; exit 3 `studio.io.tool_results`; exit 4 `studio.parse.tool_results`.

## `studio critique rates --labelled FILE.jsonl --facts FACTS.json`

Reads one labelled statement per line and a facts file with a `songs` list (the MG-701 shapes). Result `mg.critique.rates/1`, exit 0.
Exit 2 `studio.usage.critique_rates`; exit 3 `studio.io.labelled` or `studio.io.facts`; exit 4 `studio.parse.labelled` (with the line
number) or `studio.parse.facts`. Read-only, no song needed.

## `evaluate.critique_support`

New optional inputs `sources` (true or false) and `tool_results` (list of ids); new outputs `sources` and `citations`, same content as the
command. The tool stays read-only. Error `mcp.critique.bad_tool_results`.

## Findings screen

The details box starts with `Source: METRIC measured V, typical T, bars A-B (SECTION).` A finding without values reads
`Source: no measured value was recorded; bars A-B.` The caveats follow unchanged.
