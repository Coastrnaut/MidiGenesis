# Research: MG-1211

## R1 Parity strategy
- Decision: a separate implementation using the same core helpers (`validateJsonSchema`, the same clip rule and message
  strings copied from toolloop.cpp), proven equal by a side-by-side test over identical scripted calls.
- Rationale: runToolLoop is turn-oriented (one provider answer, many calls); the bridge delivers one call at a time.
  Refactoring runToolLoop would touch the code path of every recorded API cell.
- Alternatives: extract a shared per-call executor from runToolLoop (cleaner, but changes the API path; possible later).

## R2 Per-turn limit
- Decision: cap = clamp(maxIterations, 1, 32) × maxToolCallsPerTurn calls per loop; `tool.too_many_calls` when passed.
- Rationale: the bridge cannot see turn boundaries; this is the largest number of calls the API loop could ever run.

## R3 Iteration number
- Decision: 1 for all CLI calls (events and journal), until MG-1212 can map calls to stream turns; recorded divergence.

## R4 Real handlers in the test
- Decision: `RoleToolSession("harmony_specialist", snapshot-with-locked-BASS, policy).clientTools()` gives the real song
  tools including `song_propose_change`, which refuses locked material (MG-611 test pattern).
