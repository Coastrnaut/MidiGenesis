# Data model: MG-560 Crash after candidate commit

Test-only; reuses the MG-558 crash fingerprint.

| Path | Kill point | Expected after studio reopen |
|---|---|---|
| provider result | receipt-committed (after COMMIT ran) | 1 available proposal, candidate envelope hash = received; attempt completed; 0 pending decisions; transport 1; 1 charged request |
| provider result | receipt-returned | same |
| role candidate | before COMMIT of transaction t | candidate absent or (earlier transaction committed) present once; rest unchanged |
| role candidate | after COMMIT of transaction t | present at most once; exactly once after the last transaction |
| role candidate | returned | present once with the reported record hash; inbox shows it once the task waits approval; no request exists |

Helper output: `ACK <json>` (acknowledged fingerprint; receipt points add `proposedEnvelopeHash`), `READY <point> <json>`,
`TX <transaction> <statement>` and `DONE <json>` in the candidate helper's dry run.
