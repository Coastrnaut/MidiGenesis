# Data Model: MG-4610

The start record is MG-5228's (`started.jsonl`). A record in `calls.jsonl` gains one field:

| Field | Meaning |
|---|---|
| `reply_saved` | only `false`: a whole answer came and its file couldn't be written. Left out in every other case, also for a denied answer. `reply_kept` keeps its meaning |

User Story 4 (waits): `started.jsonl` gains the event `reply_kept_by_person` for the start whose text the person saved; `told` closes the notice, as in MG-5228.
