# Quickstart: MG-1213

```text
ctest --preset agent-ninja-release -R "^test_cli_tool_census$" --timeout 900
```

Expected: every role's census passes; planted extra, missing, changed, built-in and unoffered-call faults fail and are
named; no provider request and no CLI process.
