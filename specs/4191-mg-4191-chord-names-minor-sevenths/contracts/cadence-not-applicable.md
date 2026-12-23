# Contract: cadence not-applicable entry (studio theory check, cad.type)

Unchanged form: `{"reason": ..., "rule_id": "cad.type", "tick": N}` plus `"detail": "..."` only when the detail is not
empty.

New: for reason `unknown_chord`, `detail` is one of `vi7`, `I7`, `IV7` (major key) or `i7` (minor key) when the
penultimate or the final chord at that phrase end is that chord (the penultimate first); in both the chord-map and the
played-notes reading. Any other unknown chord: no `detail` key, as today (a key in another mode keeps its detail `unsupported_mode`).

Also: in the played-notes (realised) report's `spans` list, a span of one of the four reads `vi7`, `I7`, `IV7` or `i7`
instead of `unknown`; span starts and ends are unchanged.

Unchanged: the reason, which phrase ends are judged, every judged cadence and its evidence, rule outcomes, the
`checker_version` text.
