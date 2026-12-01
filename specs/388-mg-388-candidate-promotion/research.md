# Research: MG-388 Candidate promotion

Source S801 (Pro Git 5.3, Distributed Git - Maintaining a Project) is registered in docs/research/sources.json and
docs/research/source-register.md; Round 3 note: docs/round3/research/mg-388-candidate-promotion.md. S652 (content
addressing) and S656 (branch creation) inform the alternative path.

## Decision 1: Contributed work lives on its own branch until reviewed

- **Decision**: A candidate stays on its draft branch; promotion either names it as an alternative or stages it against
  the target; the target changes only on the person's acceptance.
- **Rationale**: Maintainers try contributed work in a topic branch so it can be adjusted or abandoned without disturbing
  the main line, and merge only after review (S801).
- **Alternatives considered**: Applying candidates straight to main (no review step; violates section 6).

## Decision 2: Review against the common ancestor

- **Decision**: The staged patch is the MG-384 three-way merge from the nearest common ancestor.
- **Rationale**: Comparing a topic with its merge base shows only the topic's own changes; a plain two-way diff misleads
  once histories diverged (S801).
- **Alternatives considered**: Two-way overwrite with the candidate score (would revert later main edits).

## Decision 3: Keep the candidate's identity

- **Decision**: The alternative's head is the very candidate version; an accepted patch keeps the candidate as merge
  parent; records carry the content hash.
- **Rationale**: Content-addressed versions keep identity only when not copied (S652).
