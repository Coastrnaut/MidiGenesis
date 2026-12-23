# Research: MG-3349

## R1. Melody and accompaniment
- Decision: melody = role Lead; accompaniment = every other role (reversible lead default, for the lead to confirm).
- Rationale: the role is stored on every track, so the split needs no guess per song; Lead is the role the generators give the melody.
- Alternatives: melody = the tracks the task varies (then a bass-only task would show all changes as melody); a pitch-range heuristic (a guess, not a stored fact).

## R2. Values, not field presence
- Decision: compare the candidate's and base's note values by id.
- Rationale: a patch parsed from a provider reply may carry an unchanged value (src/orchestration/result_ingestion.cpp:505); a diff-built patch sets only changed fields (785-791). Comparing values gives the same answer for both.

## R3. Overlap
- Decision: a melody note with both pitch and timing changes counts in both, and the text says so.
- Alternatives: a third "both" group (more numbers for a rare case).
