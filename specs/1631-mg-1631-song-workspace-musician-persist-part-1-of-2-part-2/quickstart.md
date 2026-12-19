# Quickstart: time stop

Build `mg_core_tests` and `midigenesis_ws` (agent-ninja-release, through the build token), then:

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0228\.ac02_|core\.full_song_standalone$|core\.compose_route|cli\.ws_compose_time_limit_usage$)" --timeout 900
```

Expected: all pass. The new check plants a stop in the last stage (counting clock, one worker) and checks: every merged
window's notes are on the composed draft; complete sections and the last complete one; the remaining windows are exactly
the refused ones and are not in the message; the review stage was skipped; main unchanged; a run without a limit gives the
same report JSON as before (no `time_stop` key). The command-line refusal is `cli.ws_compose_time_limit_usage` (`midigenesis_ws compose DIR --time-limit 0`: usage error, nothing written).
