# Data model

Nothing is stored. These values live in memory:

| Name | Where | Meaning |
|---|---|---|
| refusal count | composer session | grows by 1 with each refusal except a refused AI change; never falls |
| refusal text | composer session | the words of the last refusal, without the session's own line behind it |
| last seen refusal count | alert center | a higher count is announced once, with the refusal text |
| candidates stored | window of Regenerate, Vary, Revise | true when at least one candidate is in the song and no answer was refused, left unstored or unlisted |
| panel limit reached | status bar | true while the last request of the AI panel was stopped by the cost limit; false after a request that had room, and after another limit, price, model, connection or song |

The state of the connected AI isn't changed by "panel limit reached".
