# Data Model: MG-3719

No schema change. Fields whose meaning is tightened:

| Where | Field | Rule after MG-3719 |
|---|---|---|
| attempt `record.json` | `model_served` | CLI route: the model the stream reported; `""` when the program did not start or the stream named none |
| attempt `record.json` | `bench.reached_model` | CLI route: true exactly when the program started; other routes: unchanged (model or reported usage) |
| attempt `record.json` | `usage.input_tokens`, `usage.output_tokens` | 0 for a send refused before the start |

In-memory only (not persisted): `SendOutcome.reachedModel` (optional bool), `RunResult.cell1System` (string).
