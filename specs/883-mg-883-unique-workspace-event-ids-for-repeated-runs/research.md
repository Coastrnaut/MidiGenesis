# Research: MG-883

- **R1 Cause.** src/cli/studio_core.cpp builds `IdGenerator(clock = fixed ms, random = SplitMix(seed))`; UUIDv7
  identifiers are timestamp (48 bits) + random (74 bits), so equal seed and clock give equal identifiers. Reproduced:
  `studio branch create` twice on one project, `UNIQUE constraint failed: branches.id`, exit 3.
- **R2 Decision: pinned run ordinal.** Count stored events created at the pinned clock; fold it into the seed only when
  it is not zero. Rationale: first runs (all existing goldens, MG-740 replays of fresh projects) are unchanged; every
  committed write appends events at the run's clock, so the next pinned run at that clock gets a new stream.
  Alternatives: (a) floor the generator at the largest stored identifier - changes first-run identifiers whenever the
  import ran at a later wall-clock time (every golden); (b) salt with a hash of the whole project state - changes
  first runs too; (c) a per-project counter in the store - needs a migration.
- **R3 Scope.** Only `--project` runs with both `--seed` and `--clock`; in-memory songs have no earlier state and
  unpinned runs are random or wall-clock stamped.
- **R4 Uniqueness argument.** Different ordinals give independent 74-bit streams; a collision needs equal 74-bit
  values at the same millisecond (probability about n^2 / 2^75 for n identifiers).
