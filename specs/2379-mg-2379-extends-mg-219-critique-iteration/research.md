# Research: MG-2379

## R1 Where the round decision lives
- Decision: one pure function `decideIterationRound` taking before/after reports, measures, margin, brief result,
  collateral and policies; the loop calls it.
- Rationale: FR-007 needs planted pairs decided without a loop; one function fixes the reason order (FR-009).
- Alternatives: inline checks in the loop (cannot be tested on planted pairs).

## R2 Finding identity
- Decision: key `metric|track|bar|bars` (clarification 5); severity is the finding's flag confidence.
- Rationale: stable across rounds; severity changes with the patch so it is not part of identity.
- Alternatives: include severity (a softened finding would look new).

## R3 Collateral count
- Decision: compare notes by id between before and after compositions; a note added, removed or changed counts when its
  start bar lies outside [bar, bar+bars) or (track finding) it is on another track (clarification 2).
- Rationale: note ids are stable across MGL transactions; counting by id avoids pitch-matching guesses.
- Alternatives: diff by position (fragile under moves).

## R4 Pareto rule
- Decision: lower is better on the names both candidates carry; no common name means not comparable (clarification 4).
- Alternatives: weighted sum (hides trade-offs).

## R5 Minimal candidate persistence
- Decision: reuse the MGL transaction JSON save/load (`transactionToJson`/`loadTransactionJson`) and re-apply to the
  base song; no new file format.
- Alternatives: a new candidate document (needs a new schema literal and interface index row).

## R6 JSON compatibility
- Decision: write policy fields only when the policy is on (clarification 3), so defaults are byte-identical.

## R7 Existing branch code
- Decision: the header, source and check program already on the branch match R1-R6; tasks verify each against the
  contract, run the plants and fix gaps instead of rewriting.
