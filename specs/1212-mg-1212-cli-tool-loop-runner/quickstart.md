# Quickstart: MG-1212

```text
ctest --preset agent-ninja-release -R "^test_cli_tool_loop$" --timeout 900
```

Expected: the three-turn fake session equals the API loop on the compared fields; budgets recorded on both sides and a
mismatch flagged; limit, swap, uncertain and unknown-tool cases typed; no real CLI and no provider request.

## Results (2026-12-11, slot-8 Release build)

test_cli_tool_loop passed with the fake claude (mock: true; never counts as a real run). The real `claude` CLI was not run. Divergence: the runner uses an interim invoker and stream reader until group A's MG-1206/1207 land; the swap is the CliInvoker seam.
