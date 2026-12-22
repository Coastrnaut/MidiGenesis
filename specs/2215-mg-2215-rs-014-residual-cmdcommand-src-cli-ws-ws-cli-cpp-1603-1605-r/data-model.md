# Data model: MG-2215

## RequestRead (result of one bounded read)

| Field | Meaning |
|---|---|
| outcome | `complete` (end of input within both limits), `oversize` (more than 1,048,576 bytes seen), `timeout` (limit passed first) |
| text | the request bytes, only when outcome is `complete`; otherwise empty (partial bytes discarded) |

Rules: size limit 1,048,576 bytes inclusive; time limit 30 s from the start of the read; `oversize` wins when both
happen together. A read error counts as end of input.

## Refusals

| Outcome | Code | Exit | Message |
|---|---|---|---|
| oversize | ws.command.size | 4 | the request is larger than 1 MiB; nothing was executed |
| timeout | ws.command.timeout | 4 | the request did not arrive on standard input within 30 seconds; nothing was executed |
