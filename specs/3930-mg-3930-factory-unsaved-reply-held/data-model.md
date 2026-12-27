# Data model: MG-3930

Attempt record (`mg.factory.attempt/1`), only when a file could not be stored:

| Field | Value |
|---|---|
| `unsaved[]` | one entry for each file: `file` (`stream.jsonl`, `reply.txt` or `joined.txt`) |
| `unsaved[].text` | for `reply.txt` and `joined.txt`: the text that the file should hold |
| `unsaved[].replies` | for `stream.jsonl`: the text of each reply, in order; empty when no reply had text |
| `state`, `code` | `held`, `factory.reply_unsaved` for a cell that would be replied or held; otherwise unchanged |
| `reply_sha256`, `joined.sha256` | the hashes of the texts, as for a stored file |
| `bench.state` | `stopped` |

`events.log`, one line for each continuation: event `continuation`, the cell, the attempt, state `sending`, note `continuation N`.

State change: sending → held (or failed, refused, uncertain as today). Only `factory rerun --cell N` leaves it, by a new attempt.
