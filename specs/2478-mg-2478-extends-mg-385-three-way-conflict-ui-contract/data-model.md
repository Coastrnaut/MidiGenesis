# Data model: MG-2478

## ConflictAudition (never stored)
| Field | Meaning |
|---|---|
| key | the ConflictRow key "<kind>:<identity>" |
| base, current, incoming | ConflictAuditionSide: `song` (only the row's notes on that side), `absent`, `notes` |
| fromBar, toBar | 1-based, inclusive; the bars all sides' notes sound in |

Rules: Note and Track rows only; other kinds `ws.merge.audition_none`; an unknown key `ws.merge.audition_key`; the staged merge is not changed.
