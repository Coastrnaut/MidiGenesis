# Data model: MG-1352

## Lines read (format owned by the paid-run client)

| Line | Fields used |
|------|-------------|
| `refused` | (none beyond the event) → one `not_sent` request |
| `dispatch` | opens a request |
| `result` | `ok` (bool), `stop_reason` (string, required), `failure_code`, `failure_kind`, `http_status`, `failed_before_sending` |

## Request class

`content_refusal` | `output_problem` | `provider_failure` | `not_sent` | `uncertain` | `answered` (research R2, R3).

## Song outcome

`stopped_by_refusal` | `repair_route` | `provider_failure` | `uncertain` | `completed` (priority order, research R4).

## Report `mg.evidence.refusal_classes/1`

| Field | Type |
|-------|------|
| `songs` | int |
| `songs_without_answer` | int |
| `refusal_rate` | `{refused, songs}` (two ints; no float rounding) |
| `classes` | object class → count |
| `provider_failure_kinds` | object kind → count |
| `outcomes` | object outcome → count |
| `per_song` | list of `{file, outcome}` (file base name only) |
| `notes` | list of codes (e.g. `refusal_kind_without_stop_reason`, `unknown_stop_reason:<bounded value>`, `replay_refused`) |
| `mock` | `mock` / `real` / `unknown` (declared) |

## State

Stateless; nothing written.
