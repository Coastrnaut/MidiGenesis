# Quickstart: MG-3915

Build (agent tree): `midigenesis_ws`, `mg_core_tests`, `mg_qt_tests`. Then:

```
ctest --preset agent-ninja-release -R "^cli\.factory_cli_effort$" --output-on-failure
```

Expected: `factory_cli_effort: OK`, and the log prints `factory_cli_effort: high argv: ...` (also xhigh, max), each
with one `[--effort] [<level>]` pair after `[--strict-mcp-config]` (the factory sends the system text on standard
input, so there is no `[--system-prompt]`). Fake Claude Code only; nothing is sent to a model.

Regression: `ctest -R "(factory|claude_cli|cli_send|usage_reader|proof_d)"`.
