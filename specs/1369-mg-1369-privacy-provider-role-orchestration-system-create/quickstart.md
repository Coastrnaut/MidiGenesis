# Quickstart: MG-1369

Build through the build token, then run through the test token:

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0083\.|^core\.r6_cap_hits$" -j 8
```

Expected:
- `backlog.cap_0083.ac01_pace_provider_call_rate_limit_header` passes: 1500 ms wait logged with source requests; the
  token case waits to the tokens reset; a 429 gives 1 send, 0 resends; off gives no wait and no field.
- Planted fault (a fixed 1 s sleep in place of the header wait, test switch) makes the check fail.
- 0 network connections; 0 USD.
