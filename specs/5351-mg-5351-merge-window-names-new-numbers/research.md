# Research: MG-5351

- Decision: read `StagedMerge::renumbered`. Rationale: it holds the pairs of everything that is in the prepared song; the answers make it anew
  (`resolveConflicts`), with the copies of whole tracks. So the text after the merge must come from the resolved merge, which only the document has.
  Alternatives considered: only the text after Prepare (it misses the copies); a second resolve in the window (the same work twice, and it could differ).
- Decision: names and bars from the prepared song. Rationale: the new numbers exist only there.
  Alternatives considered: names from the incoming version (they are the same, but a second source).
- Decision: five pairs a track. Rationale: MG-4263 took numbers of notes out of this window because lists of them were unreadable. MG-3559 FR-003 asks for both
  numbers. Alternatives considered: all pairs (unreadable for a long track); no pairs (FR-003 stays open); a list to unfold (more window for a rare case).
