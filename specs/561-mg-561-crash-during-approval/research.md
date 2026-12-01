# Research: MG-561 Crash during approval

Notes and sources: [docs/round3/research/mg-561-crash-during-approval.md](../../docs/round3/research/mg-561-crash-during-approval.md).

## R1 Every statement, both phases

- **Decision**: enumerate the approval's write transactions and statements in a dry run (the statement hook reports
  index 1 of each transaction and every statement), then kill before and after each one.
- **Rationale**: all-or-nothing is a property of every instant inside the transaction (S913); MG-351 used the same
  statement-level method for plain saves.
- **Alternatives**: only before/after the commit call (misses partial states).

## R2 Whole-state oracle across runs

- **Decision**: ids differ between helper runs, so the oracle compares content hashes (head envelope hash vs the
  candidate's hash), counts (versions, decisions), sorted task statuses and the inbox's patch item, against the
  acknowledged state (old) and the state after a completed approval in the dry run (new).
- **Rationale**: detects a head moved without its decision or task move (half-applied), and the reverse.

## R3 No acknowledged lost commit

- **Decision**: the ack kill must be new; the ordered outcomes must be monotonic (once new, never old again).
