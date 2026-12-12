# Research: MG-1240

## Decision 1: base version source
- Decision: `service.snapshotAt(staged.merge.baseRevision)` after `stageMerge` succeeds.
- Rationale: MG-384 already computed the nearest common ancestor; reading it again is one verified read.
- Alternatives: carrying the base envelope in StagedMerge (rejected: widens a shared struct used by many callers).

## Decision 2: chord comparison unit
- Decision: per bar, the ordered list of chord symbols whose [start, start+duration) intersects the bar's tick range
  (`TimeMap::barToTick(bar-1)..barToTick(bar)`, 0-based bars internally, 1-based in output).
- Rationale: matches how a part "sounds against" chords; works with meter changes.
- Alternatives: chord-tone clash test (rejected: AC-1's C bass against Am is a chord tone, yet it must be flagged).

## Decision 3: advisory, not enforced
- Decision: no refusal at commit. Rationale: spec FR-006; existing promote flows (CLI, MCP, GUI) keep working.
