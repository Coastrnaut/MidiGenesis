# Contract: evolve.search / evolve.rank / evolve.refine additions

Inputs (all three, optional): `guards` boolean (default true), `require_gate` boolean (default false).

Output `guards` block (all three):
`{"version":"mg.melody_guards.v1","enabled":bool,"require_gate":bool,"bands":[{"id","measure","limit":"floor|ceiling","bound","level":"reject|alarm","source"}],"objectives":[{"metric","low","high","source"}],"note"}`
(bands/objectives listed also when disabled, so the caller sees what was switched off).

evolve.search: rejected individuals may carry `evolve.guard.interval_entropy`, `evolve.guard.range_semitones` or a gate
code (e.g. `gate.range`); accepted individuals may carry `guard_alarms` (array of codes); each `stored` entry has
`gate_passed`. `mcp.evolve.no_candidate` message lists every code with its count.

evolve.rank: each `ranked` entry adds `eligible` (bool), `guard_findings` (array of codes), `gate_passed` (bool).
Eligible entries come first; `rank` is the final position.

evolve.refine: adds `best_guard_findings` (codes), `best_gate_passed`; error `mcp.evolve.gate_failed` when
`require_gate` and the start fails the gate (message lists gate codes).
