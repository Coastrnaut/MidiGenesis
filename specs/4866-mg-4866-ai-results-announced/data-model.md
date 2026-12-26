# Data model

Nothing is stored. Three values live in memory:

| Name | Where | Meaning |
|---|---|---|
| refusal count | composer session | grows by 1 with each refusal; never falls |
| last seen refusal count | alert center | a higher count is announced once, with the status text of that moment |
| candidates stored | window of Regenerate, Vary, Revise | true when at least one candidate of this action is in the song |

Connection status after a reached cost limit: paused, cause "budget stop", offline, Retry offered. This state exists already. When the
status bar shows another provider at that moment, it changes to the Claude API first.
