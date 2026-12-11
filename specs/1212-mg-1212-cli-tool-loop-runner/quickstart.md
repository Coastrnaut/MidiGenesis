# Quickstart: MG-1212

```text
ctest --preset agent-ninja-release -R "^test_cli_tool_loop$" --timeout 900
```

Expected: the three-turn fake session equals the API loop on the compared fields; budgets recorded on both sides and a
mismatch flagged; limit, swap, uncertain and unknown-tool cases typed; no real CLI and no provider request.
