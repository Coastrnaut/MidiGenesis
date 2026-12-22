# Data Model: MG-1311

## ContinuationMark (view, not stored)
| Field | Rule |
|---|---|
| candidate | candidate id |
| mark | `kept` / `new` / `unknown` |
| label | kept: profile label or id, with " (mock)" when mock, then the model; new: "offline" |

Marks appear only for tasks whose assignment history has the reason `resume: continue offline`.

## composer.prompt_erased event (new, append-only)
`{"seq": <history seq>, "drafts": [{"checkpoint": "<id>", "at": "<utc>", "reason": "timer|stage|close|manual"}]}`,
newest first. It holds no text and no hash of the text.
