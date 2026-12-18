# Research: MG-3523

## R1. Where shares live
- Decision: in `SharedBudget` of the parallel role batch, opt-in.
- Rationale: it already reserves worst case before every send and is the one budget all workers share; the share check
  sits under the same mutex, so the total and the shares can never disagree.
- Alternatives: a separate wrapper budget per job (rejected: job functions receive `SharedBudget&` and build their own
  providers; a second class would need every job changed); the sequential coordinator's fair share (rejected: it already
  recomputes from what remains and has no concurrent roles).

## R2. How a reservation knows its job
- Decision: a per-thread holder set by `ShareHolderScope`; `runParallelBatch` opens it around each job's work.
- Rationale: job functions and their providers need no change; a worker runs one job at a time.
- Alternatives: an explicit holder parameter on every reserve and provider (rejected: changes every caller).
- Safety: with shares on, a reservation without a holder (for example from a thread a job started itself) is refused
  (`budget.role_share`, "no role"); conservative on a spend path.

## R3. The move rule
- Decision: rest = max(0, share - used - open); split evenly among the jobs not ended (rounded down), the remainder one
  each in plan order. Jobs not yet started count as not ended.
- Rationale: integer, deterministic for a given end order, written down in the report; matches the ledger AC-1.
- Alternatives: proportional to need (rejected: needs a forecast); to the next job only (rejected: starves later jobs).

## R4. Calls versus tokens
- Decision: a call is used when granted; tokens are used when settled, open reservations count against the share.
- Rationale: matches the existing total accounting (calls = grants; tokens + reservedTokens).

## R5. Report and digest
- Decision: an optional `role_shares` JSON on the BatchReport; not part of the digest.
- Rationale: SC-004 (off: byte-identical digest); the block is numbers that depend on thread timing when workers > 1.
