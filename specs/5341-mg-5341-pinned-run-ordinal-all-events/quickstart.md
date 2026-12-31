# Quickstart: MG-5341

After a Release build, from the repository root:

```text
ctest --preset agent-ninja-release -R "ws_event_ids|damage_context|mg_4114|studio.*(repeat|resume|pinned)"
```

Expected: all pass. `core.ws_event_ids_per_run` is red on the test commit: "a long history: both events at the pinned ms count".

The test commit `b4e46ca178` alone does not compile: `tests/core_standalone/pass_through_reader.h` lacks the closing `};` of its class.
The red run is therefore `b4e46ca178` plus this one line, not `b4e46ca178` alone.
