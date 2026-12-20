# Data Model: MG-2574

## FallbackReason (extended)
- `ConsentDeclined`, id `consent_declined`.
- Message: "Network use was not allowed, so nothing was sent. The studio composes offline with its own algorithms."
- Retry hint: "Choose Continue offline to make the song now, or allow network use the next time you ask for AI."

## Policy transitions for consent_declined
| Mode before | After | Announcement |
|---|---|---|
| Accepted / Connected / Offered | Fallback | one consent_declined (none if the last announcement already is consent_declined in Fallback) |
| Offline | Offline | none |
