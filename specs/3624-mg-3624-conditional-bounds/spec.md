# MG-3624 · Conditional bounds (F17)

## Scenarios

A reviewer prunes a title only with a proven ceiling for the declared job. `midigenesis suggest` attaches the inputs of its fixed-timing ceiling as a proof, and `--proof SAVED` checks a saved report or proof against the current inputs before it is reused.

Given unchanged inputs, When the saved proof is checked, Then it is valid and pruning is allowed.
Given a changed assumption (goal, lead, parent pair, locks, onsets, timing, meter, velocity spread, coverage, known terms, profile or reader), When the saved proof is checked, Then it is invalidated, names each changed input and never allows pruning.
Given a saved proof missing an input, When it is checked, Then the status is unknown and pruning is refused.

## Requirements

- FR-1. `fixed_timing.proof` (schema mg.suggest.bound/1) holds proof_sha256, inputs, validity and invalidated_by. Inputs: parent source and credited-MIDI hashes, scope, lead, dialect, profile, require_above, locks hash, lead onsets, forced non-steps, timing (assumption "fixed starts" plus meter coherence, syncopation and microtiming values), meter list, velocity P5, P95, span and allowed range, coverage, known terms and the reader's executable hash.
- FR-2. Decision 128 allows timing nudges, so fixed starts are an explicit input. A moved onset changes the timing values or the onset count and invalidates the proof. A nudged-timing bound is a separate mode (MG-3606b), never this proof.
- FR-3. `--proof FILE` accepts a whole suggest report or a bare proof. `proof_check` reports status valid, invalidated or unknown, the changed and missing inputs, the saved proof hash and prune_allowed (true only when valid and the ceiling is conditional).
- FR-4. Each conditional `suggest --batch` row (MG-3606) carries the same proof as single-title suggest for the same pair and goal.
- FR-5. Current spread (P5..P95) and the maximum span (126) stay separate fields; the ceiling at each is reported apart.

## Success criteria

SC-1. On the synthetic fixture: unchanged inputs are valid; a changed goal names exactly require_above; a changed lead is invalidated; a proof without timing is unknown; batch and single proof hashes match.
SC-2. Private replay (reported, never committed): installed V2 058 at span 126 gives 89.911498 points with no strict span at most 126, and 124 at its current span matches the reference table to 1e-9. The 14-title study and the 193-title observation stay separate: the batch reports per id, and study membership comes from the private tables.
