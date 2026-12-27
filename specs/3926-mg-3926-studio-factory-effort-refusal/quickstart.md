# Quickstart: MG-3926

Build `mg_qt_tests`, `midigenesis_ws` and `mg_studio_tests`, then:

```
ctest --preset agent-ninja-release -R "^(test_factory_claude_check|test_factory_ask|cli\.factory_cli_effort)$" --output-on-failure
```

Expected: `test_factory_claude_check` passes (slot `unlistedEffortRefused`; with T009-T012, 3 refusals and 2 passes in both
views, 0 attempts) and
`cli.factory_cli_effort` passes unchanged.
