# Data model: A paid answer of another model is kept

No new record or file format.

| Existing item | Value for this case |
|---|---|
| Refused response | not successful; text empty, `refusedText` = the answer's text, no tool requests, model = the answering model ("" when none was named), status 200 |
| `answer.refused` record | `code` = `connect.served_model_mismatch` or `connect.served_model_not_reported`; `reasons` = the one sentence with both names; `model` = the answering model or ""; `notes` when readable |
| Contextual action | `failure` = that code; `refused` counts the answer |
| Plan attempt | status `refused`, one reason with that code, the plan text as its local-only draft |
| Kept plan | a text file as for every other answer of Compose |
| Verb call record | outcome `failed` with that code; charged when the cost is known |

A plan text over 64 KiB isn't stored as a refused plan, the same bound as for every plan answer.
