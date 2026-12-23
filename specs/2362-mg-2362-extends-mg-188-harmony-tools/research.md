# Research: MG-2362

- Decision: ensemble reading = MG-1985 `sectionCadences`. Rationale: it already reads all pitched parts together in the
  key in force; the frozen MG-753 checkers stay untouched. Alternative: a new ensemble reduction (new method, would need
  research calibration).
- Decision: planned reading = chord-event roman numerals with the MG-188 `classifyCadence`. Rationale: the same rule
  `harmony.cadence` reports as `formed`, so the two tools agree.
- Decision: preview runs the transaction on a copy. Rationale: validates exactly as apply does with no workspace write;
  respects the candidate limit.
- Decision: "diagnose output" = the tool result. Rationale: no CLI diagnose command exists (src/cli/main.cpp command
  table); MCP clients (Claude Code) read the result.
