# Data Model: MG-3928

No stored data changes.

- **Region lock** (MG-443, MG-1559, unchanged): id `rl<n>`, half-open tick range, tracks (empty = all), kinds, aspect
  (all | time | edit), reason. Stored in `metadata["locks.regions"]`.
- **Refusal** (new code only): `pianoroll.region_locked`, message
  `the edit would change locked material: <describeLockViolations>; nothing was changed`.
- **Probe case**: storage (classic .mgproj | song folder) x aspect (all | time | edit) x edit (8 kinds) -> shown changed,
  stored changed, lock named.
