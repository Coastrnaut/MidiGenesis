# Research (MG-4967)

## Decisions

- Decision: compare names of sections and the places of the old name. Rationale: sections have no number of their own, and MG-1238 decided that a
  rename is no reason. Alternative: refuse every changed name; rejected, it stops proposals after a rename.
- Decision: without sections, find the old music of a bar in another bar. Rationale: it is the only trace of a move. Alternative (research
  report VV): any changed note of any track; rejected, because MG-1239 and MG-2169 accept edits of other tracks, and their tests check it.
- Decision: compare bar by bar. Rationale: a proposal for the whole song still finds two swapped sections.
- Decision: the existing finding "sections" also carries the words of the move. Rationale: a changed border and a moved section are one matter;
  when no border changed, only the move is named. Alternative: a kind of its own; rejected, one change would count twice.
- Decision: without sections, two neighbouring bars must have moved together. Rationale: a single bar can hold one repeated note.

## Routes that place something on a newer song (FR-008)

| Route | Rule | Before | Now |
|---|---|---|---|
| `studio proposals accept` with the merge option | `checkStaleCandidate` | silent for a new track | refused |
| `studio proposals list` and `show` (state) | `checkProposal`, the same rule | "fits" | "stale" |
| Develop panel, "prepare the same part on the current song" | `prepareReapplication` | silent for a new track | refused |
| Approval inbox, replacement on the newest version | `rebaseCandidate` | made, when the part's bars hold no other change | none, with the reason |
| Conflicts panel of tasks, rebase | `rebaseCandidate` | the same | none, with the reason |
| Approval inbox, approve a candidate of an older version | exact version | refused | refused, unchanged |
| `song.promote`, `studio branch promote`, `midigenesis_ws promote`, `studio proposals accept` on the head | promotion | silent | named |
| Window: Promote draft, Promote candidate, Accept part, Accept in the A/B panel | promotion | silent | named |
| Composer, Register planner, variants, AI panel | exact version | refused | refused, unchanged |
| Merge of branches (`song.merge`, window, commands) | merge report | sections are part of the merge | unchanged |
| `acceptWithContext`, `acceptIfDisjoint`, `SyncedDocument` | shared rule | no caller in the product | the rule holds there too |
