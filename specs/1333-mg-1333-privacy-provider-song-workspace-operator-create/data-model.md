# Data Model: Paid block end check (MG-1333)

Inputs are existing files of a factory run folder (read only). The only new data is the report.

## Inputs (existing, unchanged)

| File | Schema | Fields read |
|---|---|---|
| `run.json` | `mg.factory.run/1` | `label`, `arm.route`, `arm.model`, `arm.mock`, `pilot`, `cells[].number`, `cells[].seed`, `cells[].request_sha256` |
| `cells/<c>/attempt-<k>/record.json` | `mg.factory.attempt/1` | `label`, `route_assigned`, `route_match`, `mock`, `cell`, `seed`, `attempt`, `state`, `request_sha256`, `route_identity`, `reply_sha256`, `joined.resolved`, `joined.sha256`, `model_served`, `model_pinned` |
| `cells/<c>/attempt-<k>/recovery.json` | `mg.factory.recovery/1` | `state`, `code` (used when the record still says `sending`) |
| `cells/<c>/attempt-<k>/reply.txt`, `joined.txt` | bytes | sha256 only |
| `status.tsv` | runner table | `cell`, `state`, `attempts` columns |
| `events.log` | tab lines | `kind` (`start`, `end`, `uncertain`), `cell`, `attempt` |
| `envelope.json` | `mg.arm.envelope/1` | flags sha256 (when present) |
| `release.json` | - | presence only (pilot released) |
| `runner.lock` | - | read through `runnerAlive` only |

Missing optional fields take the old route: no `model_pinned` -> `arm.model`; no `joined` -> reply only; no
`envelope.json` -> flags compared across attempts only.

## Report `mg.factory.endcheck/1` (new)

| Field | Type | Meaning |
|---|---|---|
| `schema` | string | `mg.factory.endcheck/1` |
| `checker` | string | `factory-endcheck/1 (MG-1333)` |
| `label` | string | the run's label |
| `plan_sha256` | string | `planSha256(run.json)` |
| `route` | string | `mock`, `api` or `cli` (a mock block is stated as such) |
| `checks` | object | `options`, `attempts`, `model_pin`, `artifacts`: each `{pass: bool, failures: [Failure]}` |
| `tally` | object | `cells`, `replied`, `held`, `refused`, `failed`, `uncertain`, `not_run`, `not_run_pilot` |
| `pass` | bool | all four checks pass |

**Failure**: `{cell: int, attempt: int (0 = no attempt), code: string, field: string}`. Codes:
`options.request_hash`, `options.label`, `options.route`, `options.seed`, `options.flags`, `attempts.open`,
`attempts.missing`, `attempts.unreadable`, `attempts.summary_differs`, `attempts.event_unmatched`, `model.mismatch`,
`model.mock_in_real_arm`, `artifacts.missing_file`, `artifacts.no_recorded_hash`, `artifacts.hash_mismatch`,
`artifacts.path_refused`.

Rules: every planned cell appears in the tally exactly once (`cells` = sum of the other counts); the report never holds
a brief, prompt, reply or song byte; paths, when named, are relative to the block.
