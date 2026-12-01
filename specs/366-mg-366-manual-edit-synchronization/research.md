# Research: MG-366 Manual edit synchronization

## Decision 1: Re-evaluate after every gesture, never overwrite

- **Decision**: Each gesture is the person's compare-and-commit (MG-327); a pass afterwards rebases disjoint candidates and stages the rest. Stale results are refused by the service.
- **Rationale**: Optimistic offline lock: a write prepared against an older version is rejected (S520); git rebase replays work onto the new base and stops on conflicts (S634).
- **Alternatives**: lock the song while agents run (rejected: blocks the person); last writer wins (rejected: loses manual edits).

## Decision 2: A wrapper, not a bridge change

- **Decision**: `SyncedDocument` composes the bridge; the bridge contract (MG-327) is unchanged.
- **Rationale**: keeps one compare-and-commit path; adopters opt in.
