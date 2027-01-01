# Data model: MG-4017

No stored field is added.

| Name | Field | Rule |
|---|---|---|
| `CallEstimate` (estimate_overrun.h) | `inputEstimate`, `inputUsed`, `outputEstimate`, `outputUsed` | tokens; estimate of input = reserved input + kept context. There is none for a call that was not sent, has not ended, or reported no usage |
| Input limit (Role settings) | `budget.maxLoopInputMultiple` | 0 = no limit, else 1..64; 0 with an offline provider. The field takes 0 to 999, so that a wrong number can be refused aloud |
