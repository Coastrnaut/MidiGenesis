# Research: MG-3075

## R1 Where the static-harmony finding comes from

- Decision: assert through `orch::reviewHarmony(snapshot, TheoryOptions)` with `staticBars` set to 1, 2 and 8.
- Rationale: theorist.cpp step 3 groups consecutive chords with the same symbol and reports a span strictly greater
  than `staticBars`. The fixture's closing harmony `IV | IV | V | I` over a 6-bar section gives two 2-bar holds of C
  at bars 9-10 and 13-14; nothing else is held, so limit 1 gives exactly two findings and limits 2 and 8 give none.
- Alternatives: a new fixture file (rejected: fixture hashes stay unchanged, clarification 2).

## R2 Where the commentary limit is enforced

- Decision: plant 600 and 601 ASCII characters through `ai::ScriptedModelProvider`.
- Rationale: `askProvider` (src/orchestration/roles/role.cpp) parses JSON but does not validate the output schema's
  `maxLength`, so theorist.cpp:452 is the only guard; a 601-byte answer falls back offline with the reason
  "invalid commentary". That makes the planted fault (limit removed) observable.
- Alternatives: count UTF-8 characters (rejected: behaviour change, clarification 1).

## R3 Planted faults

- Decision: temporary local edits, reverted: (a) skip the static-harmony loop, (b) drop `s.size() > 600`.
- Rationale: proves the new cases detect each regression (SC-002, SC-003).
