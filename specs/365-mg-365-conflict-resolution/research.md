# Research: MG-365 Conflict resolution

## Decision 1: Rebase disjoint proposals, stop on conflicts

- **Decision**: A proposal with no conflict reason is replayed on the current version and rechecked; a conflicting one is stopped and staged for the person.
- **Rationale**: git rebase replays each commit onto the new base and stops at the first conflicting commit for the user to resolve, continue, skip or abort (S634). Optimistic offline locking refuses stale writes (S520). autocreator section 5 forbids automatic merging of conflicting notes, harmony, plan or locks.
- **Alternatives**: three-way note merge (rejected: forbidden by the plan); discard every stale proposal (rejected: loses disjoint work).

## Decision 2: Extend the existing footprint merge

- **Decision**: Reuse `overlapCells` for writes and add stable-id, read-dependency (MG-364), lock, constraint, plan and track checks.
- **Rationale**: one footprint definition; the coordinator merge semantics (first wins, conflict deferred) stay.
