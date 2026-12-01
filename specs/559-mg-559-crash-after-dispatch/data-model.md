# Data model: MG-559 Crash after dispatch

Test-only; reuses the MG-558 crash fingerprint (specs/558-mg-558-crash-before-dispatch/data-model.md).

| Point | Transport at kill | Journal attempt at kill | Ledger attempt at kill | After studio reopen |
|---|---|---|---|---|
| in-call | 1 | dispatched | dispatched (open, charged at reservation) | uncertain; ledger dispatched |
| response-before-receipt | 1 | dispatched | completed (reported cost) | uncertain; ledger completed |
| receipt-in-transaction | 1 | dispatched (receipt rolled back) | completed | uncertain; no candidate or proposal |

READY payload: crash fingerprint plus attempt, reservation, session, task and transportAttempts; for
`receipt-in-transaction` an `ACK` line before the receipt carries the same plus `proposedEnvelopeHash`.
