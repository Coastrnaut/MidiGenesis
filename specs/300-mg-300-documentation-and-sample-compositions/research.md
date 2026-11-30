# Research: MG-300

No external research claims are made; no source register entries are added (S180+ reserved, unused).

## D1 Example verification format
- Decision: fenced block info string `console mg-verify`; `$ ` command lines; ordered subsequence match of expected lines with `...` wildcards; `[exit N]`.
- Rationale: renders as a normal console block on GitHub (first info word selects highlighting, the rest is ignored); readable; tolerant of machine-specific values only where the author writes `...`.
- Alternatives: doctest-style exact output (too brittle for paths/timings); separate YAML example files (docs and tests drift apart).

## D2 Count markers
- Decision: `<!--count:KIND-->N` inline HTML comment.
- Rationale: invisible when rendered, unambiguous to parse, does not accidentally match historical round-1 numbers.
- Alternatives: regex over prose like "292 strategies" (false positives on historical numbers).

## D3 Count sources (all real tools)
- strategies: last line of `midigenesis catalog` (`N strategies`).
- presets: `midigenesis strategies` does not list presets, so the checker counts genre profiles by asking the CLI to generate with an unknown preset? Rejected (relies on an error message). Decision: count unique preset ids accepted by `midigenesis generate` from the strategy browser's preset list if present, else from `catalog` output? Final decision after inspecting the build: see data-model.md "count sources" (resolved during implementation, recorded there).
- metrics: `metric_tool write-docs <tmp>` then the `Registered metrics: **N**` line of the generated catalog (the tool, not the committed file).
- mgl-constructs: rows of `midigenesis mgl coverage` table.
- mcp-tools: `tools/list` over stdio from `midigenesis_mcp` (legacy `initialize` handshake, then `tools/list` with pagination).

## D4 Removed-model context words
- Decision: `removed`, `retired`, `historical`, `legacy`, `round-1`, `round 1`, `no longer`, `archive`; terms imported from `scripts/scope_check.py` (`TERMS`).

## D5 Anchor slugs
- Decision: GitHub rule: lowercase; drop characters other than letters, digits, spaces, hyphens and underscores; spaces to `-`; duplicates get `-1`, `-2`.

## D6 Samples
- Decision: four samples, 8-24 bars: three engine presets via `generate --preset ... --form ... --seed`, one MGL plan compiled with `mgl compile --seed`. Stored under `docs/samples/`.
