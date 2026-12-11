# Quickstart: MG-1210

After a Release build (build token):

```text
ctest --preset agent-ninja-release -R "^test_cli_bridge_server$" --timeout 900
```

Expected: list equals the parent's definitions byte for byte; bridged and in-process answers equal; unlisted tool and
other methods refused; a closed pipe ends the bridge with an error answer.

## Results (2026-12-11, slot-8 Release build)

test_cli_bridge_server passed (listing, call round trip, refusals, line bound, end-to-end child over a local pipe). governance.architecture needed an allow entry for the same-user QLocalSocket pipe (dependency-rules.json, noted lead decision). Divergence: the `mg_real_run tool-bridge` entry point belongs to MG-1215.
