# Research: MG-202 Composition state

## Decision 1: immutable snapshots via shared pointers to const

- **Decision**: `std::shared_ptr<const Snapshot>`; the state swaps its `current_` pointer under a mutex. Readers copy the pointer and never see mutation.
- **Rationale**: copy-on-write publication gives every role the same view at O(1) cost and makes "the snapshot never changes" true by construction.
- **Alternatives**: reader/writer locks around one mutable project (readers would see changes mid-task); deep copies per reader (costly, copies could diverge).

## Decision 2: optimistic concurrency on sequence + content revision

- **Decision**: each request carries the sequence and MG-159 content revision it was built on; stage and approve require the base to be current, otherwise `orch.state.stale`.
- **Rationale**: consistent with the MG-159 optimistic revision check (`mgl.tx.stale_revision`); refusing instead of merging is the safe default until MG-218 defines merge rules.
- **Alternatives**: last-writer-wins (lost updates; violates the acceptance); automatic rebase (needs merge semantics not yet specified).

## Decision 3: two-phase stage/approve for every author

- **Decision**: staging validates and computes the result on a private copy; only `approve` with a user approval publishes it.
- **Rationale**: round-2 scope requires user approvals and transactional changes; one path for every author keeps the rule auditable.
- **Alternatives**: auto-apply user changes (two paths, harder to audit).

## Decision 4: independent lock invariant

- **Decision**: after the MGL layer's own lock rules, compare every locked track (by name), note (by id), chord (exact event) and section (by label) of the current score with the staged result.
- **Rationale**: defence in depth: plan revisions and reverts do not pass through transaction lock checks; the invariant is linear and catches any path.

## Decision 5: bounded retention

- **Decision**: retain the initial, the current and the 32 most recent snapshots; history records are small and kept up to 100,000.
- **Rationale**: bounded memory for long sessions; a revert target that was evicted is refused, never approximated.

## Sources

No external source needed: composition state is an internal immutable data model over the existing canonical score (register rationale for MG-202 in `docs/research/sources.json`).
