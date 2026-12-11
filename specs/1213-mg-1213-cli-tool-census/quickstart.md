# Quickstart: MG-1213

```text
ctest --preset agent-ninja-release -R "^test_cli_tool_census$" --timeout 900
```

Expected: every role's census passes; planted extra, missing, changed, built-in and unoffered-call faults fail and are
named; no provider request and no CLI process.

## Results (2026-12-11, slot-8 Release build)

test_cli_tool_census passed: every builtin role's census passes through BridgeHost and McpBridgeServer; planted extra, missing and changed tools fail. Divergence: wiring the census into gen-t records belongs to MG-1215.
