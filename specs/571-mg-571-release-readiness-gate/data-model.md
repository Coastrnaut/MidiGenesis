# Data model: MG-571 Release readiness gate

## Report (`docs/release/release-readiness.json`, schema `midigenesis.release_readiness` v1)

| Field | Type | Notes |
|---|---|---|
| schema, version | string, int | `midigenesis.release_readiness`, 1 |
| ledger_updated_utc | string | from the ledger; makes `check` detect ledger changes |
| areas | list of Area | 9 entries, fixed order |
| verdict | string | `go`, `pending` or `no-go` (engineering) |
| release | object | `decision` = `HOLD`, `reason` (OD-4 text), `tags` (list, must be empty) |
| owner_decisions | object | `open`, `decided`: lists of {id, text} parsed from the packaging review |
| owner_pending | int | total owner-pending sub-gates |
| errors | list of {rule, id, message} | integrity errors (RR1..RR4) |
| quality_claim | string | no-claim statement |

## Area

| Field | Notes |
|---|---|
| key, title | e.g. `performance`, "Performance (MG-542..MG-551)" |
| status | `go`, `pending`, `hold`, `no-go` |
| features | count; `passed` (verified), `pending` (IDs), `failed` (IDs), `holds` (IDs) |
| findings | list of {source, text, blocking} |
| owner_pending | list of {id, scope, state, note} |
| context | list of strings (CI Qt version and similar facts) |

## Rules

- RR1 area ID missing from the ledger; RR2 fake pass (no checks, no native check, exit code, missing/changed log, no
  revision); RR3 real sub-gate pass without real evidence, missing/changed evidence or mock marker; RR4 tag present or
  MG-135 pass.
