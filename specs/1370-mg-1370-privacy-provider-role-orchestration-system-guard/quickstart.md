# Quickstart: MG-1370

Build through the build token, then run through the test token:

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0084\.|^backlog\.r8_297\.ac01$" -j 8
```

Expected:
- `backlog.cap_0084.ac01_stop_song_api_refusal_stop_reason` passes: 1 call per refused request (3 shapes), plan.refused,
  no offline plan; a malformed non-refusal reply is still repaired.
- The alias names pass unchanged; `backlog.r8_297.ac01` (MG-2570 no-resend) still passes.
- Planted fault (the adapter drops the refusal) makes the check fail with 2 calls.
- 0 network, 0 USD.
