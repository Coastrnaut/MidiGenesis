# Research: MG-338 Atomic revision commit

Sources: S553 (new, SQLite "How SQLite Is Tested", anomaly testing), S459 (atomic commit, reused), S376 (transactions,
reused), S551/S552 (limits). Notes: docs/round3/research/mg-338-atomic-revision-commit.md.

## Decision 1: One storage transaction per commit, including the decision and proposal status

- Rationale: SQLite makes a transaction atomic across all tables (S459); BEGIN IMMEDIATE takes the write lock up front
  (S376), so the compare-and-commit check and every write share one snapshot.
- Alternatives: writing the decision after the commit (rejected: a crash between leaves an undocumented version);
  events as the only decision record (rejected: the schema has a referentially checked decisions table).

## Decision 2: Statement-level fault injection, before and after execution, swept over every statement

- Rationale: SQLite's own I/O-error tests fail the k-th operation for increasing k until the operation completes and
  then verify integrity (S553 section 3.2). Applying the same sweep at statement level in the adapter covers every
  write of the commit protocol and both "statement not run" and "statement run but reported failed".
- Alternatives: a custom SQLite VFS (rejected: Qt's bundled SQLite does not expose sqlite3_vfs_register to the
  application, ADR R3-0001); random faults (rejected: not exhaustive).

## Decision 3: Independent oracle by content digest

- Rationale: a second SQLite build (Python's) reading the file without project code cannot share the adapter's bugs;
  comparing whole-table digests detects any partial write. Deterministic ids and clock make runs comparable.
- Alternatives: checking through the adapter (rejected: not independent); comparing file bytes (rejected: page layout
  differs for identical content).

## Limits

The crash-testing half of S553 (simulated power loss with reordered unsynced writes) is not reproduced: that needs a
VFS. Process kill is covered by MG-339; power-cut behaviour is not claimed.
