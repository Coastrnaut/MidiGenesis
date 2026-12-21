# Contract: the send report

JSON (`mg.ai.send_report/1`), used by tests and later readers:

```json
{"schema": "mg.ai.send_report/1",
 "routes": [
  {"route": "claude_api",
   "models": [{"model": "m", "prepared": 3, "cut": 1}],
   "input_replacements": 1,
   "bind_check": "not_applicable",
   "network_requests": 3},
  {"route": "claude_code", "models": [], "input_replacements": 0, "bind_check": "not_applicable",
   "network_requests": null, "network_requests_note": "the Claude Code program makes its own connections"}]}
```

- Routes appear in the order Claude API, local server, Claude Code; unused ones are left out.
- There is no total over routes or models.
- Text in the provider window, one line per route:
  "Claude API: 1 text replaced before sending; address check does not apply; 3 network requests started. Text cut to fit:
  m 1 of 3 requests."
  Local server: "address used: this computer only" or "address used: not this computer only".
  Claude Code: "network requests not counted (the Claude Code program makes its own connections)".
- With no route used: "No request has been prepared since the program started."
