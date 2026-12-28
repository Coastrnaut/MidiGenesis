# Research: MG-4635

## R1 One function for every command
- Decision: MG-4870's `writeFilesTogether` (prepare all, then rename in order, put back on a failed rename).
- Rationale: already written for MG-4759 and MG-4846; one rule for all six.
- Alternative: per-command ordering with single-file saves (rejected: a full disk on the second file leaves a new first file).

## R2 Order
- Decision: project first, MIDI last; for patch and fill project then plan with a backup; routing last (research's sentences).
- Rationale: the project is the one with a backup today; the routing file is read and must never be left without its MIDI.

## R3 Stopping a command between renames in a test
- Decision: `MG_TEST_STOP_AFTER_RENAMES=N` ends the program with `std::_Exit` after N renames.
- Rationale: a real kill at an exact point is not reproducible from a script; the existing `MG_TEST_NET_ISOLATION` shows the
  pattern. Alternative: the in-process `ReplaceFault` hook (kept for put-back tests; it fails a rename, it does not stop).

## R4 Song create and the paid request
- Decision: all output checks before the first request; the run's log shows no request line and no spend is booked.
