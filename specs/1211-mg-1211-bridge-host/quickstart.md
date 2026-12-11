# Quickstart: MG-1211

```text
ctest --preset agent-ninja-release -R "^test_cli_bridge_host$" --timeout 900
```

Expected: host and runToolLoop give identical results and events for the scripted calls; the locked BASS proposal is
refused the same way; invalid-input and call-cap stops match; nothing runs after a stop.
