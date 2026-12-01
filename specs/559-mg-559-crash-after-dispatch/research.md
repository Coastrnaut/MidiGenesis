# Research: MG-559 Crash after dispatch

Notes and sources: [docs/round3/research/mg-559-crash-after-dispatch.md](../../docs/round3/research/mg-559-crash-after-dispatch.md).

## R1 Kill inside the receipt transaction

- **Decision**: the SQLite statement hook (MG-337/338, used by MG-351) blocks before the COMMIT statement of the receipt's
  write transaction; the helper prints READY there and the test kills it.
- **Rationale**: the last instant before durability; an uncommitted transaction is rolled back on the next open (S459).
- **Alternatives**: a test-only hook inside the journal (rejected: production change for a test).

## R2 Budget oracle

- **Decision**: accounted total unchanged after reopen and after abandon; ledger record state unchanged. A refund is
  simulated in the sensitivity check by settling the open ledger attempt as failed-unsent through the ledger's own API.

## R3 Person-visible uncertainty

- **Decision**: the journal's fixed explanation ("may already have been charged") and the resume overview's billable
  `unknown` item are the evidence that the request is visible; without provider-side deduplication (S556, S791) a resend
  may charge twice, so only an acknowledged retry sends.
