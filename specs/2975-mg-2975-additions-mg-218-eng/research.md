# Research: what is already there

## Where each rule lives

- Windows: `assignSpecialists` gives one window per role; the session runs each role once in the proposal stage. The MG-614
  check compares windows with each other, not what a proposal touches.
- Invalid: `mergeProposals` decides stale, failed and no-effect proposals. Only a lock violation was tested.
- Limits: `contextFor` hands each role its calls and the tokens left. Only the range of the settings was tested.
- Stop: an atomic flag, read before each role and before the merge.

## How to stop without a race in the test

- Decision: the stand-in signals that its call began and waits until the second thread has asked for the stop.
- Rationale: the stop is then always during the call; no sleep, no timing guess.
- Alternatives considered: a sleep (flaky); a stop from inside the call on the same thread (not concurrent).

## Planted sessions

- Decision: the judges read plain records (window and footprint, decision and reason, calls and tokens per request), so a
  planted record can break one rule at a time.
- Rationale: the product code cannot be made wrong from a test.
