# Research: MG-560 Crash after candidate commit

Notes and sources: [docs/round3/research/mg-560-crash-after-candidate-commit.md](../../docs/round3/research/mg-560-crash-after-candidate-commit.md).

## R1 "Immediately after the durable write"

- **Decision**: block in the statement hook's After phase of the COMMIT statement (the commit has run; the storing call
  has not returned and nothing was shown), and separately after the storing call returned.
- **Rationale**: the earliest instant at which the write is durable at process level (S459), and the instant the studio
  would refresh its views.
- **Alternatives**: kill only after return (misses the in-call boundary).

## R2 Role candidate transactions

- **Decision**: a dry run counts the write transactions of storeIngestedCandidate and their COMMIT statements; the test
  kills before and after each COMMIT. Oracle: at most one candidate; exactly one after the last COMMIT; the rest of the
  canonical state unchanged.
- **Rationale**: robust to how many transactions the store uses without coupling the test to its internals.

## R3 Visibility in the inbox

- **Decision**: the MG-454 inbox lists candidates of tasks waiting approval; a candidate stored while the task still runs
  is shown in the candidate store and appears in the inbox after the task's next move. The test makes that move after the
  reopen and requires the stored candidate (same record hash) without any request.
