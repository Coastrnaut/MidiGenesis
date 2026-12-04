# Research: Note-level section locks and declared scope (MG-655)

## R1 Grain of a locked section
- Decision: sounding-interval overlap with the section's bar range on every track (region-lock bounds).
- Rationale: matches MG-443 region locks and the Round 5 commit rule, so commit and merge agree (FR-004).
- Alternatives: note start inside the range (misses notes sounding into the section); whole-section refusal on merge
  (today's behaviour: refuses the whole merge instead of dropping and reporting the clashing notes).

## R2 Where the shared check lives
- Decision: new `src/workspace/scope_check.cpp` with a header in `include/midigenesis/workspace/`, called by the service
  commit path and the selective merge; the lock types stay in `core/region_locks.h`.
- Rationale: one function per rule, both paths call it (clarification Q2).
- Alternatives: duplicating the per-note test in both files (drifts); putting the scope check in orchestration (it is a
  workspace request property).

## R3 Declared scope semantics
- Decision: tracks (empty = all) plus an optional half-open tick range; a note is in scope when its before or after version
  is inside; malformed scopes are refused before comparing music.
- Rationale: identical to `MergeScope`, so a merge scope is a declared scope.
- Alternatives: bars instead of ticks (needs the time map of both versions; ticks are what the merge already uses).

## R4 Backward compatibility
- Decision: the declared scope is optional; absent = whole song. No stored data changes (clarification Q1).
