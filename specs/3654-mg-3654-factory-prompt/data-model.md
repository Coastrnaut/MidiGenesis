# Data model: MG-3654

## mg.factory.sheet/1
| Field | Type | Rule |
|-------|------|------|
| schema | string | `mg.factory.sheet/1` |
| id | string | 1-64 chars `[a-z0-9-]` |
| version | int | ≥ 1 |
| dialect | string | `funk` or `industrial` (`factory.sheet_dialect`) |
| chart_version | int | 1, 2 or 3 (`factory.sheet_dialect`) |
| placement | string | `system` or `user` |
| system | string | ≤ 24,000 bytes (`factory.sheet_too_long`) |
| template | string | contains `<<BRIEF>>`; only known slots (`factory.sheet_slot`) |
| format | string | may be empty |
| example | string | may be empty |
| sha256 | string | optional; must match when present |

Text fields use LF only; a CR is refused with `factory.sheet_schema`.

## mg.factory.prompt/1 (manifest)
| Field | Content |
|-------|---------|
| schema | `mg.factory.prompt/1` |
| sheet | {id, version, dialect, chart_version, placement, sha256} |
| sheet_parts | {system, template, format, example}: sha256 of each |
| generated | {brief, lanes, scale, metre, tuning}: sha256 of each |
| brief_sha256 | the brief's own hash |
| system | {sha256, bytes}: the text sent as the system prompt |
| user | {sha256, bytes} |
| sha256 | of the canonical JSON without this field |
