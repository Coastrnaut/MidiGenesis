# Research: MG-377 Revision graph

Sources are registered as S650-S652 (docs/research/sources.json, docs/research/source-register.md); the Round 3 note
is docs/round3/research/mg-377-revision-graph.md.

## Decision 1: Immutable, content-addressed nodes with ordered parents

- **Decision**: A revision node is immutable; its identity is a typed id, its content is named by the envelope
  content hash (MG-320), its first parent is the version the change was prepared on and further parents are merged
  versions (ordinal order, at most 8).
- **Rationale**: The Git object model (S652) names objects by a hash of their content and commits point to parents,
  so changing content means a new object and history is a chain of parent references.
- **Alternatives considered**: Mutable "current score" with a change log (rejected: rewriting risk, the stale-overwrite
  class ADR R3-0001 removes).

## Decision 2: Nearest common ancestor = highest-sequence common ancestor

- **Decision**: `nearestCommonAncestor(a, b)` returns the common ancestor with the highest sequence; `isAncestor(a, b)`
  is true when a equals b or is reachable from b.
- **Rationale**: Git's merge base (S650) is a best common ancestor; several can exist after criss-cross merges and Git
  leaves the choice unspecified without `--all`. A unique, deterministic choice suffices for diff fixtures; merge
  semantics with several bases are MG-384/MG-385 work.
- **Alternatives considered**: Return all best common ancestors now (deferred; no consumer yet).

## Decision 3: Atomic head updates through the existing single transaction; guard in storage

- **Decision**: Keep revision + parents + head + event in the one write transaction; add a storage-level rule that a
  head only advances to a descendant.
- **Rationale**: SQLite's commit is all-or-nothing under stated assumptions (S651), so one transaction gives atomic head
  updates; the guard makes "no destructive rewrite" independent of the caller.
- **Alternatives considered**: Head moves allowed anywhere with an audit event (rejected: orphans versions).

## Decision 4: No migration

- **Decision**: Enumerate the graph by walking from heads; compare the reachable count with the highest sequence.
- **Rationale**: Nothing is deleted (ON DELETE RESTRICT) and heads only advance, so every version is reachable; the
  concurrent store-port work owns new port methods and migrations.
