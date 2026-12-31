# Research: MG-3017

## R1 Comparison source
- Decision: compare the two `Composition` values of the resolved snapshots directly, not through `VersionDiff`.
- Rationale: `TrackChange` only counts controller events (controlsBefore/After), so an equal count with a moved event would look identical; FR-001 needs every field.
- Alternatives: extend `VersionDiff` (would change MG-383's contract and every consumer).

## R2 Request semantics
- Decision: the request is an MG-655 `DeclaredScope` (tracks, [begin, end) ticks from the 1-based bar range via the song's time map); inside/outside use `changedNoteIds` and `outOfScopeNoteIds`; controller events of requested tracks inside the range count as inside.
- Rationale: one rule for "in scope" across commit, merge and this report.

## R3 Section locks
- Decision: a locked section of `before` is changed when its own fields differ or `lockedSectionNoteChanges` lists it.
- Rationale: the MG-655 grain.

- Changed 2026-12-30 (research's sentences): `lockedSectionNoteChanges` merges two sections of one name into one entry and compares by id, so this
  report no longer uses it. The commit path keeps it.

## R4 Options
- Decision: `--request-tracks 3,5` (StableId numbers, as `branch merge --track`) and `--request-bars 9-16` parsed by `parseMergeBars`; errors `studio.usage.request` with nothing compared; `validateDeclaredScope` errors map to the same code.
