# Data model: MG-4316

**Outcome of a stop** (memory): `accepted` | `refused` | `not_sent` | `unknown`, and a reason in words.

**Batch record** (`<song>/batches/<key>.json`), one optional field:

| Field | Value | Present |
|---|---|---|
| `stop_accepted` | time, `YYYY-MM-DDTHH:MM:SSZ` | only in state `submitted`, after an accepted stop; removed when the batch is closed. Another form makes the record invalid |

**Account of a batch** (the person's settings, never the song): record key (32 hex digits) and the account's name as in the chosen account. Written before the batch is sent, removed when it is refused, uncertain or closed. At most 200
entries; the oldest leaves first. If it cannot be written, the batch is not sent.

| Stop | State at the provider | Record | Batch in the window |
|---|---|---|---|
| accepted | ended | `cancelled`, `answered` / `cancelled` per request | closed |
| accepted | still working | `submitted` + `stop_accepted` | open |
| refused, not sent, unknown | ended, no begun stop | `finished` | closed |
| refused, not sent, unknown | ended, stop was begun | `cancelled` with outcomes | closed |
| refused, not sent, unknown | still working or not known | unchanged | open |
| any | ended, results do not match | unchanged | open, no result used |
