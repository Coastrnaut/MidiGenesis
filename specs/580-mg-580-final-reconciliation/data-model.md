# Data model: MG-580 Final reconciliation

Report `docs/release/final-reconciliation.json` (schema `midigenesis.final_reconciliation`, version 1). Fields of MG-301
are unchanged. Added only when the ledger declares the Round 3 extension:

| Field | Type | Notes |
|---|---|---|
| scope | object | `first` MG-001, `last` MG-581, `declared_by` "ledger round3 (301 + 280)" |
| rounds | list | per round: `round`, `ids`, `plan`, `states` (counts), `source_revisions` (distinct), `passed` |
| evidence_index | object | `path`, `ids_listed`, `missing` (IDs), `fresh` (true/false/null) |
| owner_review | object | `path`, `fresh` (true/false/null) |
| readiness | object | `available`, `verdict`, `release`, `areas` {key: status}, `errors`, or `reason` when unavailable |

Rules added: R11 evidence index missing or lacking an ID; R12 release readiness integrity errors.
