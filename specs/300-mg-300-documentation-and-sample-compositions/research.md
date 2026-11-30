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
- presets: no existing command listed the genre profiles, so MG-300 adds `midigenesis presets` (one row per profile accepted by `generate --preset`, last line `N presets`; CTest `cli.presets`, `cli.presets_rejects_arguments`). Rejected: parsing an error message or the committed genre-profiles page (not the product).
- metrics: `metric_tool write-docs <tmp>` then the `Registered metrics: **N**` line of the generated catalog (the tool, not the committed file).
- mgl-constructs: the `N constructs` total printed in the header of `midigenesis mgl coverage` (aliases not counted).
- mcp-tools: `tools/list` over stdio from `midigenesis_mcp` (legacy `initialize` handshake, then `tools/list` with pagination).

## D4 Removed-model context words
- Decision: `removed`, `retired`, `historical`, `legacy`, `round-1`, `round 1`, `no longer`, `archive`; terms imported from `scripts/scope_check.py` (`TERMS`).

## D5 Anchor slugs
- Decision: GitHub rule: lowercase; drop characters other than letters, digits, spaces, hyphens and underscores; spaces to `-`; duplicates get `-1`, `-2`.

## D6 Samples
- Decision: four samples, 8-24 bars: three engine presets via `generate --preset ... --form ... --seed`, one MGL plan compiled with `mgl compile --seed`. Stored under `docs/samples/`.
