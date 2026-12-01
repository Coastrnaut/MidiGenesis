# Research: MG-364 Dependency invalidation

## Decision 1: Declared reads decide staleness

- **Decision**: A task is stale only when a change intersects its declared reads (harmony bars, motifs, locks, notes, constraints, plan).
- **Rationale**: GNU make remakes a target only when one of its prerequisites is newer, and rules the goal does not depend on are skipped (S633). Declared prerequisites give "affected scope only".
- **Alternatives**: invalidate every pending task on any change (rejected: discards unrelated work, violates the acceptance); content-hash every input of every task (deferred: read sets are coarser but explainable).

## Decision 2: Labels, not lifecycle moves

- **Decision**: Stale is an append-only label; the MG-357 lifecycle is unchanged.
- **Rationale**: the nine-state lifecycle is fixed by MG-357; retry/resume are later features; labels keep history and explanation.

## Decision 3: Reuse footprints and lock summaries

- **Decision**: chord bars and note cells come from the coordinator footprint, locks from `lockSummaryOf`.
- **Rationale**: one definition of change across ingestion, conflict resolution (MG-365) and invalidation.
