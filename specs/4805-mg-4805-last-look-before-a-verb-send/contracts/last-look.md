# Contract: the last look

Order in the AI verb panel: cancelled, newest edits stored, lock in the way (not for Ask), song unchanged, cancelled.

| Code | Page |
|---|---|
| `ai.verb.stopped` | "Cancelled. Nothing was written and nothing will be resent." (today's text) |
| `ai.verb.edits_not_stored` | "<reason> Nothing was sent." (MG-4740) |
| `ai.verb.locked` | "Nothing was sent (ai.verb.locked): <lock>" (MG-4740) |
| `ai.verb.song_changed` | "Nothing was sent: the song changed after this preview, so its answer could not be applied. Press Prepare for a new preview." (MG-4260) |

Claude Code window, Stop before the start: "cli.stopped: you stopped it before Claude Code started; nothing was sent" (new).

Outcome record: `refused` with the code, or `cancelled`. Claude Code: no counter, no proof budget row, no call record. Claude API, look before the reservation: no reservation, no call record; look after the wait: the call record is closed as failed and the reservation is released as not sent.
