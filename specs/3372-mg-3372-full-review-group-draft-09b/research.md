# Research: MG-3372

## R1 Compare before commit
- Decision: compile to SMF with `mgl::replayPlan` (no commit), compare, then commit through `ws::compilePlan`.
- Rationale: `ws::compilePlan` commits inside the call (MG-3352 research), so a check after it would already have
  replaced the head; a revert would leave a revision in history.
- Alternatives: commit then revert (history noise, a crash between leaves the drifted notes at the head).

## R2 First difference
- Decision: reuse `mgl::firstEventDifference` (MG-2609).
- Rationale: FR-006 asks for the same answer as `studio song replay`.

## R3 Exit code
- Decision: 7 (refused), as `studio.song.exists` and `studio.song.uncertain`.
- Rationale: the run is held for the person's decision; nothing failed.
