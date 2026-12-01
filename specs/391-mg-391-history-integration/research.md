# Research: MG-391 History integration

No new source: the gate exercises decisions already sourced in MG-377..MG-390 (S650..S657, S730..S734, S800..S804).
Round 3 note: docs/round3/research/mg-391-history-integration.md.

## Decision 1: Seeded random operations with invariants after every step

- **Decision**: 200 deterministic seeds x 30 steps; invariants checked after each step.
- **Rationale**: Combinations of operations (merge after undo, restore after restart) are where integration defects hide;
  per-step invariants localize a failure to its seed and step.
- **Alternatives considered**: A handful of scripted scenarios only (misses combinations).

## Decision 2: Real files for restart and archive

- **Decision**: A deterministic SQLite scenario closes and reopens the database and roundtrips an archive.
- **Rationale**: Restart and archive behaviour depends on the adapter and the container, which the memory store does not
  have.
