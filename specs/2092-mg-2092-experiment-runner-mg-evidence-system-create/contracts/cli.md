# Contract: mg_evidence attempt-ledger (MG-2092)

`mg_evidence attempt-ledger append --run-dir DIR --stage S --cell C --attempt N --status STATUS [--backend B] [--note TEXT] [--now UTC] [--json]`

- DIR must exist (else exit 3). Appends one event (data-model.md). Output: the event and the line number.
- Exit 2 `evidence.usage.argument`: missing or bad option (status, backend, attempt range, note length or line break).
- Exit 5 `evidence.validation.secret_like`: a secret-like argument (general check).
- Exit 7 `evidence.attempt_ledger.damaged` | `.duplicate` | `.order`: nothing written.

`mg_evidence attempt-ledger list --run-dir DIR [--json]`

- Exit 0 with every event in file order (no file: 0 events); exit 7 `evidence.attempt_ledger.damaged`.

## lane-switch announce (usage unchanged)

On success it also appends, to `DIR/attempts-ledger.jsonl`, `{stage: lane, cell, attempt 1, status spend_refusal,
backend api}` unless the ledger already has an attempt-1 line for the cell, then `{attempt 2, status announced, backend
cli}`, both with `utc` = `--now` or the clock. A damaged ledger, or one where attempt 2 is already announced for the
cell, refuses with exit 7 before anything is written.
