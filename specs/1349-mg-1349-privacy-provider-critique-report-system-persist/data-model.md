# Data model: MG-1349

## CriticSchemaEntry (returned by `orch::criticProviderSchemas()`)
| Field | Type | Rule |
|-------|------|------|
| name | string | `critic.mgl_diff`, `critique.tool.<tool name>`, `critique.report.v1`; unique |
| role | `reply` \| `tool_input` | |
| sent | bool | true when a send path hands it to a provider; false for `critique.report.v1` (validation-only) |
| schema | Json | built by the real builder at call time |

Order: critic.mgl_diff, the tools in the order critiqueClientTools returns them, critique.report.v1.

## LimitFinding (test output)
| Field | Rule |
|-------|------|
| name | the entry name |
| path | from the check's problem text, "/" for the root |
| reason | the check's reason, including the keyword or the limit exceeded |

Printed as `<name>:<path>: <reason>`. Codes printed by the test: `critic_schema.limit` (finding on a sent entry),
`critic_schema.unlisted` (a tool or reply schema without an entry), `critic_schema.planted_missed` (a planted defect gave
no finding with the real step), `critic_schema.step_not_proven` (the step-skipped run gave a finding).
