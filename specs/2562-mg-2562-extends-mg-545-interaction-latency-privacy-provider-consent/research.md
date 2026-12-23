# Research: MG-2562

- Decision: wheel events, not `panView`. Rationale: the input path a person uses (MG-418 wheel handling, including
  MG-1562 gesture grouping) is what the budget is about; `panView` would skip the event handler. Alternative: key presses
  (Page Up/Down move a whole octave; fewer, larger steps) rejected as less representative of panning.
- Decision: events spaced in timestamp by more than the wheel rest time, so each is its own movement (MG-1562), and
  a fixed angle delta of 120 (one notch).
- Decision: `QWidget::render` into an image ends each sample, as in the MG-545 bench (synchronous on every platform).
- Decision: direction reverses at the song's end or top row so every step moves the view.
- Decision: a standalone test instead of a new case in interaction_latency_bench. Rationale: the bench and its checker
  (`mg_repo_check interaction-latency`) have a fixed report schema owned by MG-545/547; a new interaction there would change
  that schema. The new report sits next to the test with its own small schema (contracts/pan-report.md).
