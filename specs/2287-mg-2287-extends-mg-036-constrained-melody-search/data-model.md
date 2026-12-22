# Data model: MG-2287

- SearchConstraints (MG-036) + `repeatOf` (vector<int>, empty = none; entries -1 or 0..k-1; size <= positions) +
  `tieRepeats` (bool, default false).
- MelodyConflictReport {status feasible|infeasible|undecided, conflict [names in fixed order], nodes}.
