# Research: MG-730 metric validity surfaces

## R1 Where the card text is built
- Decision: one core function `metricCardText` over the MG-646 card; all surfaces call it.
- Rationale: FR-001 forbids a second copy; Qt-free core serves CLI, MCP and GUI alike.
- Alternatives: format per surface (rejected: drift is the failure the spec must detect); store text in the registry
  export (rejected: changes the committed export bytes and duplicates data).

## R2 Studio command shape
- Decision: `metrics card <id>|--all` as its own studio file (`src/cli/studio_metric_cards.cpp`, the name the successor R6-147 extends) collected by the `studio_*.cpp` glob; songOptional; exit codes
  0/1/2/5 from the R6-061 table (usage 2, validation 5).
- Rationale: clarification Q2; the audit export command is the precedent for song-free commands.
- Alternatives: extend `analyze seeds` (rejected: needs a plan file); a legacy `midigenesis` command (rejected: studio
  family is the agent surface).

## R3 MCP size bound
- Decision: card text unclipped; measured 293..526 bytes per metric; 118 items x about 1.3 KiB < 256 KiB result bound.
- Rationale: edge case "never clipped"; `clip()` would silently cut the failure modes.
- Alternatives: clip at 512 (rejected: text would differ from the registry).

## R4 GUI exposure
- Decision: tooltip first line + `Qt::AccessibleDescriptionRole` on the metric item + status line on
  `currentCellChanged` (keyboard focus). Text only.
- Rationale: clarification Q1; WCAG 2.2 SC 1.4.1 (use of colour) and SC 1.3.1 (info and relationships) — the status
  is text, reachable without hover (WCAG 2.2 SC 1.4.13 content on hover or focus).
- Alternatives: a status icon column (rejected: colour/icon cue, more UI than asked).

## R5 Test reference
- Decision: the CLI test compares against `docs/metrics/metric-registry.json` (kept fresh by `core.metric_baseline`)
  and recomputes the text from its fields; the MCP and GUI tests compare against the in-process registry and
  `metricCardText` plus an independent recomputation of the format.
- Rationale: a surface bug and a text-function bug are both caught (SC-004).
