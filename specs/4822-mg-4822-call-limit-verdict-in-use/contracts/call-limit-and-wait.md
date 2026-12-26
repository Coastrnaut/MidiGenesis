# Contract: call limit and rate-limit wait (MG-4822)

`studio role run`, result:

```json
"call_limit": {"ok": true, "limit": 2, "at_provider": 3, "counted": 3, "reserved": 3, "reasons": []}
```

- A run that reaches its limit makes one final request without tools: limit 2 allows 3 requests.
- Not ok when a count does not fit or the final request brought no usable answer in words (`ceiling.final_not_text`, `ceiling.final_not_answered`): the warning "the call-limit check failed (CODES): AT requests reached the provider, the run counted C, R were reserved, the limit is L plus one final
  request", and with `--events` the line `{"event": "call_limit", ...}` with the same fields. Outcome, exit code and proposals are as without the check.

Studio, after an answer "too many requests" with a named wait:

- Remaining wait up to the longest retry wait (60 s by default): the next request on this connection leaves when it has passed.
  While it waits, once a second:
  - AI song tab: "Waiting N s before asking PROVIDER, which asked for this pause after too many requests. Nothing has been sent yet; Cancel step now costs nothing."
  - composer session: "Waiting N s before the next request (PROVIDER): the provider asked for this pause after too many requests. That request has not been sent yet;
    Cancel now adds no cost."
  - AI verbs tab (Claude API): "Waiting N s before sending to BACKEND: the provider asked for this pause after too many requests. This request has not been sent yet;
    Cancel send now adds no cost."; Cancel: "Cancelling the wait; the request had not been sent when you cancelled."
  - window of an AI action: "Waiting N s before asking the model: its provider asked for this pause after too many requests. This request has not been sent yet;
    Cancel now adds no cost."

  A plan request is recorded only after the wait; opening another song or branch in it says "Not asked: another song was opened while the plan request waited. Nothing
  was sent." or "Not asked: another song or branch was opened while the plan request waited. Nothing was sent."

  When the request leaves, the text from before is back. The seconds appear within a tenth of a second after the wait has begun.
  Cancel in the wait, for a request that was recorded before the pause was known first "Cancelling the wait; the plan request had not been sent when you cancelled.",
  then "Cancelled while waiting: the plan request to PROVIDER was not
  sent and costs nothing. You can ask again; Continue offline uses the built-in planner."; in the session "Cancelling the wait; the request that was held back had not
  been sent when you cancelled.", then today's "Cancelled: no further role runs."; in the action's window today's "Cancelled: nothing was sent, and no candidate was
  stored."
- Longer: refused at once, code `budget.rate_limit_wait`, "the provider asked to wait after too many requests; N s are left, longer than the longest wait for a
  request (M s); nothing was sent". The AI song tab: "The plan request to PROVIDER was held back: MESSAGE. Retry this step sends the same request once when the
  wait is over; Continue offline uses the built-in planner."
- No named wait: as before.
