# Research: MG-1835

## R1 Where the time comes from
- Decision: a caller clock set on the autosave (`setClock`), as autosave already takes caller milliseconds.
- Rationale: mg_core reads no wall clock in tests; the studio passes its monotonic clock (split MG-1835-gui).
- Alternatives: a `nowMs` argument on `flush`/`finishAsync` (changes many call sites; rejected).

## R2 Audition independence
- Decision: the test drives `transport::TransportState` (claim `candidate_audition`, play) and compares its snapshot
  and event list before and after; autosave never sees the transport.
- Rationale: proves FR-002 without audio.

## R3 Old route
- Decision: without a clock, the new fields stay empty and every existing check passes unchanged.
