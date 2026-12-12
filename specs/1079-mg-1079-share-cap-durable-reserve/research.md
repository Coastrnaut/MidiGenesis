# Research: MG-1079

## R1 Cumulative cap confusion
- Decision: keep `--cap` cumulative (frozen meaning) and add `--allowance-usd` (incremental).
- Rationale: the operator contract and the frozen runs use the cumulative meaning; changing it would break replay of
  their commands. The master plan asks to model both explicitly, not change live rules.
- Alternatives: redefine `--cap` (rejected: silent meaning change).

## R2 Where the reservation lives
- Decision: keep today's durable reservations (dispatch line under `SpendLock`; key-ring `reservedMicros`; MG-485 store
  transaction) and add tests and the allowance check.
- Rationale: they already write before the send; the gap is tests and integer arithmetic.

## R3 Deadlines
- Decision: a pure function in `budget.cpp` with the request timeout and the campaign end; the hard stop stays the
  default end.
- Alternatives: abort in flight at the end time (rejected: a cancel after dispatch makes the request uncertain; refusing
  before send is safer).

## R4 Truncation
- Decision: check the stop reason before parsing; refuse with stage-specific codes.
- Rationale: a cut reply can still contain a complete inner JSON object (W07).

## R5 Profile format and ledger
- Decision: strict JSON `mg.budget_profile/1`; owner-only share opened only by an append-only `mg.share_opening/1` line
  in the profile ledger; the profile SHA-256 identifies it on dispatch lines.
- Alternatives: a flag to open the reserve (rejected by the owner rule since C15).
