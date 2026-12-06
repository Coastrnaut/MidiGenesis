# Data model: MG-682

- **LocatedConstraint**: track (name), fromBar..toBar (MGL bars, 1 <= from <= to), kind max_pitch | min_pitch |
  note_count, bound (pitch kinds, 0..127), lo..hi (note_count, 0 <= lo <= hi). Distance >= 0; satisfied iff 0.
- **ArmOptions**: rounds 1..8, seedBase, stopOnSatisfied, brief (optional), candidateHook (tests only).
- **ArmRound**: index 1..rounds, seed, distance, satisfied, accepted, refusal ("" when none), recheck (JSON or null),
  hashBefore/hashAfter (located repair).
- **ArmRecord**: arm, caseId, budget (= rounds option), roundsRun, evaluations (= roundsRun), unusedRounds,
  initialDistance, finalDistance (best), satisfied, refused, rounds, curve (best distance after each round).
