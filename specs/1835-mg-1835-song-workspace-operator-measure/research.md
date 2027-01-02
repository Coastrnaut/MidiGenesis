# Research: MG-1835

## R1 Where the time comes from
- Decision: a caller clock set on the autosave (`setClock`), as autosave already takes caller milliseconds.
- Rationale: mg_core reads no wall clock in tests; the studio passes its monotonic clock (R4 has the wall clock for the window).
- Alternatives: a `nowMs` argument on `flush`/`finishAsync` (changes many call sites; rejected).

## R2 Audition independence
- Decision: the test drives `transport::TransportState` (claim `candidate_audition`, play) and compares its snapshot
  and event list before and after; autosave never sees the transport.
- Rationale: proves FR-002 without audio.

## R3 Old route
- Decision: without a clock, the new fields stay empty and every existing check passes unchanged.

## R4 The time of day for the window
- Decision: note the wall clock at the moment of the confirmation.
- Alternative: now minus the monotonic time passed since then; rejected, a monotonic clock can stand still while the
  computer sleeps, and the time shown would then be too late: it would claim a save that didn't happen.
- Alternative: the stored version's `createdAt` for every save; rejected for the automatic save, a slow store is
  confirmed later than the version was made.
