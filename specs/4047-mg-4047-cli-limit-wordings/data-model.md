# Data model: MG-4047

## Usage limit (`limit` in the attempt record and in the send's stream facts; only when a limit ended the reply)

| Field | Values |
|---|---|
| kind | session, weekly, credit, model, unknown |
| source | `event` or `text` |
| words | the known part that matched, for example `session limit`; "" for an event whose words named nothing |
| model | the model family in lower case for kind model, else "" |
| reset_text | the reset time as Claude Code wrote it, "" when it gave none |
| resets_at | seconds since the epoch, null when not given in seconds |

## Unknown error (`error_key` in the send's stream facts; only with code `cli.error_result`)

A sha256 of the error's words without those that hold a digit.

## States

- cell: `sending` → `refused` (limit, throttle, login, overload) or `failed` (unknown error). Only a rerun starts the next attempt.
- run: see [contracts/limits.md](contracts/limits.md).
