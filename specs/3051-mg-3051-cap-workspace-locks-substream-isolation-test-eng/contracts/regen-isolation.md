# Contract: regeneration stream isolation (MG-3051)

Program `regen_isolation_check` modes: `rename`, `reseed`, `planted`; each prints `regen_isolation_check: OK <mode>` on success.

Product contract asserted (no new API): for `edit::regenerateRegion(c, spec)`, the fresh notes of track T depend only on
(spec.seed, T's id, T's notes and role and engine, the bars, the song's chords, key and meter), never on track or section names,
and in the basic arm not on which other tracks are in `spec.tracks`.
