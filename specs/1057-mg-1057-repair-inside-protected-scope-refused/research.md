# Research: MG-1057

## R1 Lock rule
- **Decision**: `orch::lockViolations(before, after)` with no exempt list; its keys (`track:<name>`, `note:<id>`,
  `chord:<i>`, `section:<label>`, `region:<id>`, `region:malformed`) are returned as the violated locks.
- **Rationale**: the same invariant every versioned change and agent path uses (Studio rules: lock checks before
  every mutation).

## R2 Scope diff
- **Decision**: compare original and copy structurally: all non-track fields of the song (JSON of the song with
  tracks removed) must be equal; per track (by index) all fields except notes equal; notes matched by id: no note
  added or removed; every note other than the finding's ids identical; for finding ids only the fields the preview
  names (`duration` for `set_end`) may differ. First difference reported (`note:<id> start`, `track:<i> name`,
  `song:chords`).
- **Rationale**: catches a planted one-tick edit anywhere; deterministic first-difference report.

## R3 Canonical hash
- **Decision**: `sha256Hex(toJson(c).dump())` (compact dump of the deterministic serialisation).

## R4 Placement
- **Decision**: src/shell (see plan). Alternatives: src/analysis (would add analysis→orchestration include; rejected).
