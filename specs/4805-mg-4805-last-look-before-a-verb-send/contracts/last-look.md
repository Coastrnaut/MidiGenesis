# Contract: the last look

MG-4740's question about the locks is asked first, MG-4805's own (song unchanged, not cancelled) after it, on the same one place of the request; the first refusal wins. A Cancel that is already there is said before either.

| Code | Page |
|---|---|
| `ai.verb.stopped` | "Cancelled. Nothing was written and nothing will be resent." (today's text) |
| `ai.verb.not_stored` | "Nothing was sent (ai.verb.not_stored): <reason>" (MG-4740) |
| `ai.verb.locked` | "Nothing was sent (ai.verb.locked): <lock>" (MG-4740) |
| `ai.verb.song_changed` | "Nothing was sent: the song changed after this preview, so its answer could not be applied. Press Prepare for a new preview." (MG-4260) |

Claude Code window, Stop before the start: "cli.stopped: you stopped it before Claude Code started; nothing was sent" (new).

Outcome record: `refused` with the code, or `cancelled`. Claude Code: no counter, no proof budget row, no call record. Claude API, look before the reservation: no reservation, no call record; look after the wait: the call record is closed as failed and the reservation is released as not sent; a Cancel during the wait: the call record is closed as cancelled and the reservation is released as not sent.
