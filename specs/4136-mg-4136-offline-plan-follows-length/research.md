# Research: MG-4136

- Decision: seconds and minutes come from the prompt compiler's own duration reading (the forms the composer already follows).
  Rationale: one rule for both routes. Alternative: a second regular expression; rejected (two readings of one text).
- Decision: a length in bars scales the draft's sections (intro 4, verse 8, chorus 8 keep their proportions; the last takes the rest);
  the offline planner then plans that many bars, since it turns the sections' bars into its target. Alternative: turning bars into a
  target in seconds; rejected, the report would name seconds the person did not write.
- Decision: only with the newest reading; a new brief whose text states a length is marked with it. Rationale: stored briefs replay
  unchanged (the lead's rule for this branch).
- Decision: the report's existing seconds row (with its tolerance) stays; a bars row is added and is "kept" when the plan's bars are
  within one bar per plan section of the stated bars.
