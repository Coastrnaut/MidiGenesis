# Quickstart: MG-1211

```text
ctest --preset agent-ninja-release -R "^test_cli_bridge_host$" --timeout 900
```

Expected: host and runToolLoop give identical results and events for the scripted calls; the locked BASS proposal is
refused the same way; invalid-input and call-cap stops match; nothing runs after a stop.

## Results (2026-12-11, slot-8 Release build)

test_cli_bridge_host passed: host and runToolLoop agree on results and events, the locked BASS proposal is refused alike, the cap (iterations x per-turn calls) stops the loop. Divergences: the per-turn limit becomes a whole-loop cap; the CLI iteration number is 1 for every call; journal-replayed answers carry no thinking.
