# Contract: was everything read to its end?

`StoreReader::whole()` (include/midigenesis/workspace/store.h)

- Answers for everything that was read through this reader (or this write transaction) up to now.
- Yes: every list was read to its last row.
- No: `ws.store.part_read`, "part of the song's records could not be read (<code>: <reason>)". The reason is the store's own text for the failed
  step; it holds no song text, path, key or account.
- Reads nothing itself, writes nothing, repairs nothing.
- Every kind of reader must implement it; there is no default answer, so a new kind can't forget it. The memory store always answers yes.

## Who must ask

A function that decides whether a request may leave, whether a run may be resumed, or which limit, pause or permission holds. It asks **after its last read and
before it decides**, on the same reader, and returns the error as its own. The list is table 5 of [research.md](../research.md), rows 1 to 7.

## Who must not ask

Opening a song, Undo, saving, export, history, storage and views.

## What the person sees

| Place | Words | New? |
|---|---|---|
| Start of an AI run | "Not started: the records of an earlier AI run in this song can't be read (%1) … You can still start offline." | no |
| Resume | "Nothing to resume: the run's records cannot be read (%1)." or "… the run's session cannot be read (%1)." | no |
| Run that is going on, before a request | "The saved session of this run could not be read (%1), so nothing more was sent." | no |
| Role whose own records break off | the run's sentence for a failed role, with the message above | no |
| Plan, AI song window | "Nothing was sent: part of the song's records can't be read (%1)." | **yes** |
| `studio song` | the error's code and message; exit code 3 or whatever the table gives for other `ws.store.*` errors today | message new |

%1 is the code `ws.store.part_read`.
