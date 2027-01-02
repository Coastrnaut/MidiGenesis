# Research: MG-4933

- Decision: name the shared bars from `JobReport::contextBars`. Rationale: the merge already computes them (parallel_roles.cpp).
  Alternative: work them out again from the ranges; it would name bars without notes.
- Decision: test with the real merge and `missingPartOf`, not with a full song. Rationale: the stages of a full song keep harmony and the
  parts that follow it in different batches, and each harmony track in its own (full_song_workflow.cpp `stages`, `stageBatches`), so a
  full song doesn't give this conflict. Alternative: a switch that breaks the order; product code only for a test.
- Other callers of the merge: concurrent_realisation.cpp and role_schedule.cpp report outcomes, no list of missing parts.
