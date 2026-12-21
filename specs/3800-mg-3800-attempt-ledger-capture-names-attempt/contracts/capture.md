# Contract: capture checks of `attempt-ledger append` (MG-3800)

`mg_evidence attempt-ledger append --run-dir DIR --stage S --cell C --attempt N --status STATUS --network none --egress-capture FILE`

Checked in this order; every refusal has exit code 7 and writes nothing.

| Capture | Code |
|---|---|
| unreadable, not version 2, a count or a name missing or of the wrong kind | `evidence.attempt_ledger.capture` |
| a count above 0 | `evidence.attempt_ledger.egress_observed` |
| its hash is on a line with another stage, cell or attempt | `evidence.attempt_ledger.capture_used` |
| run folder, stage, cell or attempt differs | `evidence.attempt_ledger.capture_mismatch` |

A capture that passes gives the same ledger line as before. The rules for appends without a capture do not change.
