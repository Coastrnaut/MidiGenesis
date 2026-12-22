# Research: MG-3080

## R1 Where the ceiling comes from
- Decision: the person passes ceilings per call sequence number (`reservations: [{seq, usd_ceiling}]`).
- Rationale: the audit records no reservation; the budget journal books worst cases by the caller's own request name,
  which the audit does not carry, and opening the journal takes its write lock and may quarantine lines (a side effect a
  read-only export must not have).
- Alternatives: the preflight estimate (rejected: recorded calls exceeded it by up to about 20 %, budget.h); the
  declared max output tokens (rejected: input side still unbounded); reading the journal (rejected above).

## R2 Where the block goes
- Decision: the command result only (`result.cost`); the JSON-lines file keeps its bytes.
- Rationale: MG-677's golden and every reader of the file stay unchanged (spec FR-008).

## R3 Approvals
- Decision: 1 when the audit has an accepted score hash, else 0.
- Rationale: that is the only accepted-output record in the audit format.

## R4 Known cost
- Decision: mock and replay calls 0 USD; other calls known only when `estimateCost` with the person's prices gives a
  value for reported usage. Same rule as the exported `usd` per call, so the two never disagree.
