# Research: Read-only ledger views (MG and RP)

## R1. Reading through git
- Decision: read each ledger's stored content at the built commit with `git show <commit>:<path>`.
- Rationale: nothing opens the working-tree file, so no editor or tool can save it by accident; the commit is exact.
- Alternatives: reading the working tree (may hold uncommitted edits and is not tied to a commit).

## R2. Two views, never merged
- Decision: one MG view and one RP view, each with its own provenance.
- Rationale: decision 3 keeps the ledgers separate; research B21 keeps each ledger the only writer of its status.

## R3. Snapshots
- Decision: snapshots only when named, stored with their commit; stale when the commit differs from the built commit.
- Rationale: gives the planted stale case a real meaning and allows a pinned view for a release without hiding its age.

## R4. Coverage precedence
- Decision: covered > stale > unverified > missing.
- Rationale: a reader sees the best honest claim; stale evidence never counts as covered.

## R5. RP copy
- Decision: read the RP ledger copy in the built commit and show its last-change commit.
- Rationale: the manual is built from one commit; reading another branch would mix sources.
