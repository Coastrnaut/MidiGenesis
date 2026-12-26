# Contract: texts

All texts are defaults; the owner may change them.

| Place | Text |
|---|---|
| Reason, another model | `this run is pinned to <A>; the answer came from <B> and was not used. Nothing was sent again` |
| Reason, no name | `this run is pinned to <A>; the answer did not name its model and was not used. Nothing was sent again` |
| Later request | unchanged: `this run is pinned to <A> and an earlier answer did not name that model; nothing was sent. Connect again or change the pinned model to go on` |
| Contextual action | the reason, then the existing sentence that names AI activity, Refused AI answers |
| "Ask AI for a plan" | `the model's plan was not used: <reason>`, then the existing sentence about Show refused plan |
| AI session, title of the entry | `AI session <run>: an answer of another model` |
| AI session, not stored | the reason, then `The answer could not be kept in the song: <cause>` |

Codes are unchanged: `connect.served_model_mismatch`, `connect.served_model_not_reported`.

Added to the reason of a plan: `. The plan is larger than 64 KiB, so only its beginning is kept`; after a repair request `. The answer to the repair request is kept, not the plan before it` or, without a text, `. The plan before the repair is kept`.
