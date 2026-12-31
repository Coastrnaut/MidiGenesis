# Data model: MG-4878

No new store, table or file. In `compose-calls/calls.sqlite` (MG-5309):

| What | Value |
|---|---|
| Row in `provider_attempts` | role `composer_session`; model; way; times; state; the tokens that the model reported. No cost |
| Event `compose.answer_decided` on a row | no answer of this window waited any more |
| Event `compose.ended_early` on a row | found at a later start: the studio ended without closing, and the row had no end or an undecided answer |
| Event `compose.interrupted_told` on a row | the person closed the notice (as in MG-5309) |

`compose-calls-begun.txt` (MG-5309's sign) is written for a row whose role isn't `composer_session`, before that row, and again when such rows are found without it (ruling 596).

A row is named when it has `compose.ended_early` and not `compose.interrupted_told`. Rows that never left or brought no answer (`failed_unsent`, `failed_sent`, `cancelled`) get neither event.
