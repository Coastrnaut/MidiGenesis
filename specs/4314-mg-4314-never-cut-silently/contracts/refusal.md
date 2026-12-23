# Contract: the refusal of a text that is too long

## Code

`privacy.text_too_long`, kind "policy refused", no HTTP status, never repeated by the program.

## Message

For a message over the limit:

> the text is too long to send: a message has 412345 bytes, the limit is 400000; it was not cut and nothing was sent; choose
> fewer tracks or bars, or a shorter text

- "a message" becomes "the instructions" or "a tool answer" for the other two places.
- The numbers are plain digits, in bytes.
- The message holds no part of the text.

For a text that could not be checked for private data:

> the text is too long to send: it has more than 8388608 bytes and could not be checked for private data; it was not cut and
> nothing was sent; choose fewer tracks or bars, or a shorter text

## Order

1. Raw media (`privacy.raw_media`) is checked first, as today.
2. Private data is replaced.
3. The size is measured. Over the limit: this refusal.
4. Only then budget, consent, key and network.

## The question before the send

`refusalBeforeSend(request)` gives the same failure that `send(request)` would give for points 1 and 3, or nothing. It books
nothing, sends nothing and changes no report. A provider that does not know gives nothing; its `send` then decides.

## Other codes

These routes refuse with a code of their own; nothing is sent and nothing is booked there either.

| Code | Where | Limit |
|---|---|---|
| `cli.request_too_large` | Claude Code, unchanged | the person's setting, for the whole request |
| `studio.critique.plan_too_long` | `studio critique s5a`, new, exit code 7 | 48,000 bytes for the plan |
| `batch.privacy_refused` | the batch of the provider window, unchanged code, the message of this contract | 400,000 bytes for one message |
| none; the role's report says "payload not minimized: payload of N bytes exceeds the 8192-byte budget" | the first request of a Composer role, unchanged | 8,192 bytes for the request |

## The remark in a role's song summary

The song summary for a role shortens the value of a constraint to 120 bytes. The entry of that constraint then has the field
`"shortened_from_bytes": 300`, the size of the whole value in bytes. It is missing when the value is whole or was replaced by
`[redacted]`.
