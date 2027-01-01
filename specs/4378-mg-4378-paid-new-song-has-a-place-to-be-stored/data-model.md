# Data model

No new table and no migration.

| Item | Where | Rule |
|---|---|---|
| Mark of an AI step | field `run` of the line's `branch.created` event (MG-4447) | written with the line by the person's step, never later; the id of the session, the action or the Vary job |
| First version of the proposal line | an `agent_patch` by the role, its base is the version the step was started on | the only change that the exception covers |
| Refused answer | MG-4131's `answer.refused` record | now also when the store refuses; code and sentence of the refusal, the notes as change, no words of the answer |
| Result row of a Vary alternative | `variant.result` event | outcome Refused, code, words, requests and tokens counted |

**States of a proposal**: stored on its line -> approved (one version of the person's on the main line) or rejected (line stays). A second change of the line by an agent: refused.
