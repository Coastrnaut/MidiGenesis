# Data model: MG-2577

## ContextFit
| Field | Rule |
|-------|------|
| state | `unknown` when context is 0; `too_small` when planned input + output limit > context; else `fits` |
| context, plannedInput, outputLimit | tokens |
| message | empty unless too_small; text in spec Clarifications |

## LimitView (one per: context_tokens, model_max_output_tokens)
| Field | Rule |
|-------|------|
| key, label | as describeParameters |
| authority | `provider` (models_api, local_server), `your_setting` (override), `unknown` (capability_table, default, or value 0) |
| value | the provider's or person's value as text; "unknown" otherwise |
| assumption | empty unless unknown: "working assumption N tokens (<source label>)" or "none" when 0 |
