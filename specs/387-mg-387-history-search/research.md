# Research: MG-387 History search

Source S800 (git-log documentation, commit limiting options) is registered in docs/research/sources.json and
docs/research/source-register.md; Round 3 note: docs/round3/research/mg-387-history-search.md. MG-377 (S652) and
MG-383 sources cover the graph and identity diff this builds on.

## Decision 1: Filters combine as limits on one ordered walk

- **Decision**: Every filter narrows the set (AND); time is an inclusive window; results newest first.
- **Rationale**: git log limits the commit list by author, committer date windows (--since/--until) and paths, all
  combined, and shows newest first by default (S800).
- **Alternatives considered**: OR across filter kinds (surprising; widens rather than narrows).

## Decision 2: "Touched instrument/section" means the change against the first parent

- **Decision**: A version touches the tracks and sections its first-parent identity diff names.
- **Rationale**: git log's path limiting reports a commit when it changed the path relative to its parent; merges are
  simplified (S800). The first parent is the version the change was prepared on (MG-377).
- **Alternatives considered**: Any parent (merges would match everything merged in).

## Decision 3: Derived in-memory index, verified against a scan

- **Decision**: Lookup lists per value built from immutable versions, extended incrementally; equality with a full scan
  is the acceptance oracle.
- **Rationale**: Versions never change, so entries never need invalidation; avoiding a migration keeps one authority.
- **Alternatives considered**: Persisted SQL index tables (migration 0007, duplicate truth, rebuild on damage anyway).

## Decision 4: Stable order key

- **Decision**: Workspace version sequence descending; cursor = last sequence shown.
- **Rationale**: The sequence is unique and never reused (MG-319), unlike times which can tie.
