# Research: MG-1551

- Already met? `grep weight_profile src/evolution` is empty; lab rank takes only --objectives and shows no profile;
  critique-loop a1 reports `accepted` but no note count. Not met.
- R1 Profile source: `analysis::weightProfileFor(name)` (authored, catalogued preset and extra profiles); version from
  `profileVersion(profile)`. Alternative (a new profile table) rejected: duplicates the scoring profiles.
- R2 Reversals: strict pairwise comparison of two complete orders of the same candidate ids; O(n^2) at n <= 200 is
  trivial. Ties do not exist in the ranker order (it is a total order); "tie" in the spec means equal position, which
  cannot occur, so only strict swaps are listed.
- R3 Changed notes: `orch::diffNotes(before, after)` (MG-498), counts added/removed/changed; agrees with the studio diff.
- R4 Regenerate offer: next compile seed of the same plan (clarification 2).
