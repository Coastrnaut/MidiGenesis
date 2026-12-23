# Data model: MG-4363

Nothing here is stored; both entities live in memory for one command.

## ArrivedReply

| Field | Meaning |
|---|---|
| text | the reply exactly as received (memory only; shown, never stored) |
| bytes, sha256 | its size and SHA-256 (as in the run file and MG-4205's facts) |
| stop_reason | the named stop reason (`end_turn`, `max_tokens`, ...) |
| turn | 0 for the first reply, 1 for the repair reply (song create); 0 for provider send |
| usable | true only for a whole JSON object reply |
| kind | `cut`, `prose` (not a JSON object) or `whole` (selects the marker lines) |
| inResult | the command's own returned result holds it (provider send's `reply`); a reply after a fallback stays unmarked, and the runner adds it |

## ArrivedReplies

| Field | Meaning |
|---|---|
| replies | in arrival order |
| keptDraft | set when song create's flow reached the plan step with a model plan made from these replies |

States of a reply: arrived, then in the result (seen once standard output succeeds) or kept (draft named), or neither.
If it is neither at the end of the command, it is shown (FR-002). If standard output fails, a reply that is not kept is
named in the FR-011 sentence.
