# Data model: MG-657

## ModelSelectionRecord (run-record fragment; audit top-level `model_selection`)

| Field | JSON | Type | Rule |
|---|---|---|---|
| selection | `selection` | enum `pinned` \| `newest` \| `best_available` \| `none` | `none` when no Claude selection was made |
| model | `model` | string | selected model id; empty for `none` |
| pinnedModel | `pinned_model` | string | the pinned id; empty unless `selection == pinned` |
| reason | `reason` | string | human sentence, no secret (the connector's selection reason) |
| announcement | `announcement` | string | `model not pinned; using <id>` for `newest` / `best_available`; empty otherwise |
| capabilityProbe | `capability_probe` | string | always `not_probed` |

Validation on read: object with exactly these six fields' types (strings); unknown `selection` value → `audit.format`.

## AuditRecord (extended)

New always-written fields: `selection` (string, default `none`), `pinned_model` (string, default ""), `pin_held` (bool,
default true), `capability_probe` (string, default `not_probed`). `requested_model` stays optional and is also written
for a refused wrong-model call (pinned id requested, other id sent by the caller).

## State

`ClaudeConnector::commit` → `ConnectResult.selection` → caller assigns `SessionAudit.modelSelection` → every
`RecordingProvider::send` stamps records.
