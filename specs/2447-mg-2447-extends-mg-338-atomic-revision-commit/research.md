# Research: MG-2447

## R1 How to prove the intended revision is the stored head

- Decision: compare the stored head's token (sequence + envelope hash) with the intended envelope hash and require the
  head's first parent to have exactly the base token (read through `WorkspaceService::snapshotAt`).
- Rationale: the token already binds the content identity; the parent check rules out a different writer that stored
  the same content from another base. Both reads use verified content (blob hashes checked).
- Alternatives: comparing only the score hash (rejected: plan, locks and constraints could differ); scanning events
  (rejected: events are not the authority for the head).

## R2 Where the "confirmed by read-back" mark lives

- Decision: a boolean in the in-memory `SaveView`, set by a new `SaveTracker::confirmedFromReadBack(token)` and cleared
  by `committed()`.
- Rationale: no schema change; the save status is in-memory by design (MG-337).
- Alternatives: an event row (rejected: the resolver must not write).

## R3 How to check component agreement on reopen without Python

- Decision: reopen each faulted file with `SqliteWorkspaceStore::open` and read it through `StoreReader`: branches,
  revisions (each head walked to its root), decisions, proposals, `revision.committed` events, and
  `summarizeSnapshot` (branch heads, revision ids, blob digest, row counts). Each revision's stored score, plan,
  constraint and lock hashes are compared with the components decoded from its envelope.
- Rationale: MG-338's Python oracle compares raw rows with another SQLite build; this check adds the product-level
  relational view the full review found missing, in C++ (owner rule: tooling is C++).
- Alternatives: extending the Python oracle (rejected: no new Python outside the experiment pipeline).

## R4 Fixture

- Decision: copy MG-338's fault fixture setup (deterministic ids and clock, one edit, a pending proposal, one approval
  with an attached MGL plan) into the new program; the fixture program itself is not changed.
- Rationale: test programs in a runner cannot share objects; keeping MG-338's fixture untouched keeps its oracle stable.
