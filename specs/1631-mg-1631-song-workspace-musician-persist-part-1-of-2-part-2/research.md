# Research: time stop of the whole-song compose

## R1 Where to check
- Decision: at the start of each window job (offline and provider), through `SharedBudget::timeUp()`; a refused window
  returns `orch.parallel.budget_time` and ends as `budget_exhausted` (existing outcome mapping), writing nothing.
- Rationale: windows are the parts; the parallel batch already merges the jobs that passed and leaves refused ones out.
- Alternatives: checking only between batches (a batch holds a whole stage's windows of one kind: too coarse, could keep
  nothing); aborting the workflow with an error (loses the record and mixes the remaining work into the error).

## R2 When the clock starts
- Decision: the shared budget is created right after the options are validated, before the plan stage.
- Rationale: clarification "counted from the start of the compose". No other effect: only the start time moves.

## R3 Deterministic test
- Decision: `FullSongOptions::clock` (empty = steady clock) is passed to `SharedBudget`; the check uses a counting clock
  with one worker so the stop falls on a known window.

## R4 Complete sections
- Decision: a section is complete when every window of it ended merged or analysis (a window without notes).
  Remaining windows: those that ended `budget_exhausted` while the limit was reached. Others keep their outcome.

## R5 Review stage and exit code
- Decision: after a time stop the review stage is not run; `critique_stop` = `skipped_time_stop`; the CLI exits 9 (budget,
  shared exit-code table) and still prints the draft branch.

## R6 MCP
- Decision: song.compose_draft unchanged (published schema; a later id may add the limit).
