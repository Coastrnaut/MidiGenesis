# Research: MG-381 Branch creation

Sources S656 (git-branch) and S652 (Pro Git, Git Objects; MG-377) are registered in docs/research/sources.json and
docs/research/source-register.md; Round 3 note: docs/round3/research/mg-381-branch-creation.md.

## Decision 1: Creation only adds a pointer

- **Decision**: A new branch is one record whose head and fork point name an existing version; nothing else changes.
- **Rationale**: Git creates a branch head pointing at a start point (branch, commit or tag) without switching or
  touching other branches; an existing branch is reset only with an explicit force option (S656).
- **Alternatives considered**: Forced reset of an existing branch name (would move a head sideways, MG-377).

## Decision 2: Shared, content-addressed storage

- **Decision**: The alternative shares the source's stored content; no copy.
- **Rationale**: Content-addressed objects are stored once and named by their content (S652).
- **Alternatives considered**: Copying content into new blobs (duplicate storage, no shared identity).

## Decision 3: Verify the source first

- **Decision**: Decode the source version through the verified blob store before creating the branch.
- **Rationale**: An alternative of damaged content would spread damage; refusing keeps intact history usable.
