# Quickstart: check MG-4745

```text
ctest --preset agent-ninja-release -R "claude_cli_stream|core.factory_run|cli.factory_limit_wait|cli.factory_cli_route|factory_run_page" -j 8
```

Expected: ten lines (five cases, two arms) with the limit's code; advices without a rerun command; the planted old folder has the same hash afterwards.
Planted faults: table in spec.md.
