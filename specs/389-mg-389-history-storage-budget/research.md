# Research: MG-389 History storage budget

Sources S872 (SQLite VACUUM) and S873 (git-gc) are registered in docs/research/sources.json and
docs/research/source-register.md; Round 3 note: docs/round3/research/mg-389-history-storage-budget.md. S652 (Pro Git,
Git Objects; content addressing) informs the deduplication measure.

## Decision 1: Deduplication by content address, measured not rewritten

- **Decision**: Report referenced vs stored bytes; nothing is rewritten.
- **Rationale**: Content-addressed objects are stored once (S652); git gc reduces space by packing and deltas as
  housekeeping, separate from history (S873).
- **Alternatives considered**: Delta compression of scores (format change; deferred).

## Decision 2: Only unreachable, unwanted material may go, and only explicitly

- **Decision**: Cleanup offers only candidates nothing else references, never automatic, person-confirmed.
- **Rationale**: git gc keeps every object reachable from branches, tags, the index and reflogs and protects recent
  unreachable objects with a grace period (S873); our analogue is the reference check plus the person's confirmation.
- **Alternatives considered**: Time-based automatic expiry (section 5 forbids silent deletion of unique history).

## Decision 3: Report freed content, not file size

- **Decision**: Freed bytes are the removed content items; the database file may not shrink until pages are reclaimed.
- **Rationale**: SQLite marks deleted space as free for reuse; only VACUUM rebuilds a minimal file (S872).
- **Alternatives considered**: Running VACUUM after cleanup (long exclusive operation; backups use VACUUM INTO already).
