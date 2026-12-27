# Data model: Regenerate, Vary and Revise reach the connected model

Nothing new is stored. In memory, in the action window:

| Field | Meaning |
|---|---|
| `asking_` | a model is asked by this window; from Create candidate until the action has ended |
| `stopped_` | the person pressed Cancel or Stop: no further request |
| `closesWhenEnded_` | the window closes when the action has ended |
| `stopRequest_` | ends the request under way; empty between two requests |

States of the window:

```text
ready --Create candidate--> asking --answers stored--> ended
                            asking --Cancel--> stopping --> ended (answers stored so far stay)
                            asking --close, Stop--> stopping --> closed, or ended when an answer was not stored
```

New stable code: `ctx.cancelled`: an alternative was not asked for, because the person had cancelled. It stands where `provider.cancelled` stands in the action's record.
