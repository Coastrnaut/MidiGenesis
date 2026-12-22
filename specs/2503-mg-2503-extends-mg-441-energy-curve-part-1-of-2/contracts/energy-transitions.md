# Contract: section transition report (MG-2503)

Header `midigenesis/arrange/energy_transitions.h`, namespace `mg::arrange`. Read-only, Qt-free, deterministic.

- `Result<EnergyTransitionReport> buildEnergyTransitions(const Composition& song)`; errors pass through from
  `buildEnergyCurve`.
- `kEnergyProxyNote` = "Relative note activity is a proxy for energy, not actual loudness: it counts onsets and velocities
  relative to the busiest bar and does not hear dynamics, mixing, timbre or tempo."
- `text()`: the proxy note; one line per section "`<label>`: shape `<shape>`, target `<t>`, measured mean `<m>`[; average
  hides: ...]"; one line per boundary "`<a>` -> `<b>` at bar `<n>`: planned `<dir>` (`<+d>`), measured `<dir>` (`<+d>`),
  `matches|does not match`[; CONTRADICTION: planned `<dir>`, measured `<dir>`]"; one line per arrival "`<label>` arrives
  on `<outcome>`[ (bar `<n>`, pitch `<p>`[ over `<chord>`])]" (the note's bar and pitch when a melody note arrives;
  analyze fix 2026-12-22: FR-004 names the note's bar).
- Shape names, outcome names and direction names are fixed strings (see data-model.md).
No CLI command, MCP tool, schema literal or registry row is added. The MG-441 curve and note are unchanged.
