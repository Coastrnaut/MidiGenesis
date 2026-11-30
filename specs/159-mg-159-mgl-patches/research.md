# Research: MG-159 MGL patches

## R-159-1 Optimistic concurrency with content revisions
- **Decision**: revision = SHA-256 over canonical plan JSON + canonical composition JSON; patches carry the base revision.
- **Rationale**: optimistic concurrency control (Kung & Robinson, "On Optimistic Methods for Concurrency Control", ACM TODS 1981)
  validates at commit time instead of locking; HTTP's entity tags with `If-Match` (RFC 9110 §13.1.1) apply the same idea to
  documents. A content hash needs no shared counter and detects any change.
- **Alternatives**: monotonic counters (rejected: a reloaded project would reset them).

## R-159-2 Atomicity by copy-then-swap
- **Decision**: apply all operations to a copy and replace the project only on success; undo = previous snapshot.
- **Rationale**: the composition is a value type; copy-then-swap gives all-or-nothing without per-operation inverse logic,
  and the snapshot makes undo exact (the existing `applyPatches` uses the same pattern, MG-155).

## R-159-3 Regeneration through the compiler
- **Decision**: regenerate/replace by compiling the edited plan and taking the affected cell's notes (source map), never by
  a second generation path.
- **Rationale**: guarantees the same engine inputs and seeding as MG-157.

Provenance: standard techniques; nothing novel claimed; no external code or data.
