# Research

## R1 Reuse
- Decision: call the parts of MG-1239 (`contextFindings`, `placeOnHead`, `semanticFindings`), not `acceptIfDisjoint`.
- Rationale: `acceptIfDisjoint` commits in the same call; the person must see the prepared part first.
- Alternatives: a commit with a confirm question (no report on the real notes).

## R2 Tracks the part creates
- Decision: the part's new tracks are not on the current song. They are added to a copy of it with new numbers, and the
  notes are moved to those numbers before placing.
- Rationale: another edit may have used the same number for its own track; `placeOnHead` would then overwrite that track.
- Alternatives: refuse when a number is taken (refuses the commonest case, a new sketch track).

## R3 Clashes
- Decision: a clash (kind, position, track names) counts only when neither the current song nor the part on its first base
  had it.
- Rationale: a clash the person already had in the part they chose is not a result of moving it.

## R4 Version names in the history
- Decision: the label gives version numbers, "made on version 12, placed on version 14"; without a workspace the number of
  the song's own change counter.
- Rationale: the history list shows the same numbers and cuts a label after 80 characters; two revision ids of 40
  characters do not fit. The stored record keeps its format.
