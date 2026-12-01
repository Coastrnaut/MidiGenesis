# Research: MG-474 Task conflict view

Sources: S853 (new, GitHub Docs: About merge conflicts), S812 (registered, GitHub Docs: reviewing proposed changes),
section 5 of the AutoCreator ("no automatic merge of conflicting notes/harmony/plan/locks"; "conflict preview when
overlapping").

## Decision: block, show and let the person choose; never combine automatically
- Rationale: S853 - when competing changes touch the same lines the tool cannot safely choose, the merge stays blocked
  until a person decides which content remains. The view lists each collision with its exact overlap and offers only
  compare, rebase (replay when nothing overlaps) and reject.
- Alternatives: automatic "merge both" (rejected: section 5); last-writer-wins (rejected: silently drops work).

## Decision: overlap from stored footprints and patch note ids
- Rationale: candidates already record their coordinator footprint and exact patch; comparing those is deterministic
  and needs no recomputation.

## Decision: reuse existing actions
- Rationale: compare (MG-454), rebase (MG-365) and the mode decisions already enforce person-only decisions and stale
  checks; one more copy would duplicate authority.
