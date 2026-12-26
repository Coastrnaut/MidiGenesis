# Contract: call limit and rate-limit wait (MG-4822)

`studio role run`, result:

```json
"call_limit": {"ok": true, "limit": 2, "at_provider": 3, "counted": 3, "reserved": 3, "reasons": []}
```

- A run that reaches its limit makes one final request without tools: limit 2 allows 3 requests.
- Not ok: the warning "the call-limit check failed (CODES): AT requests reached the provider, the run counted C, R were reserved, the limit is L plus one final
  request", and with `--events` the line `{"event": "call_limit", ...}` with the same fields. Outcome, exit code and proposals are as without the check.

Studio, after an answer "too many requests" with a named wait:

- Remaining wait up to the longest retry wait (60 s by default): the next request on this connection leaves when it has passed.
- Longer: refused at once, code `budget.rate_limit_wait`, "the provider asked to wait after too many requests; N s are left, longer than the longest wait for a
  request (M s); nothing was sent". The AI song tab: "Nothing was sent: PROVIDER asked to wait after too many requests, and about N seconds are left. Retry this
  step sends the same request once when they have passed; Continue offline uses the built-in planner."
- No named wait: as before.
