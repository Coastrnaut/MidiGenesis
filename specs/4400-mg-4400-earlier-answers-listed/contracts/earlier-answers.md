# Contract: earlier answers are listed (MG-4400)

`ContextActionService`
- `create(..., UnfinishedAction* unfinished = nullptr)`: error `ctx.kept_unlisted` when answers are stored but the hand-over failed; then
  `*unfinished` is set. Every other error: no answer was stored.
- `finish(UnfinishedAction&)`: the hand-over; can be called again until it succeeds. Sends nothing.

Window texts (n, m and the reason vary):
- storing failed later: "2 of 3 alternatives stored; they wait in Approvals. The rest stopped: ws.store.busy after 3 request(s); nothing was
  sent again. The song has not changed. 1 more answer arrived but could not be stored: <reason>."
- hand-over failed: "2 of 3 answers are stored in the song but are not listed in Approvals yet: <reason>. Press Open approvals to list
  them when the song can be written; opening the song again lists them too. 1 more answer arrived but could not be stored: <reason>.
  Nothing was sent again. The song has not changed."
- only the action's end failed: "3 of 3 answers are stored in the song and listed in Approvals, but the end of the action isn't recorded
  yet: <reason>. Open approvals records it when the song can be written. Nothing was sent again. The song has not changed."

| # | Situation | Outcome | Test |
|---|---|---|---|
| 1 | third answer not storable | 2 listed, record 3 requests, 1 unstored | laterStoreFails, core "later store fails" |
| 2 | song locked for good | the message, then listed by the button | handOverFails, core "hand-over again" |
| 3 | first answer not storable | failure as today | core "first store fails" |
| 4 | refused answer kept, then storing fails | failed, names where it is kept | core "refused, then store fails" |
