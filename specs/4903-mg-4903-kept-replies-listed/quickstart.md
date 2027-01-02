# Quickstart: kept Claude Code answers

Targets: `mg_core_tests`, `mg_studio_tests`. Configure first: there are new tests.

```text
ctest --preset agent-ninja-release -R "cli_kept_replies|palette_catalogue|shell_levels|panel_help|cli_parity|studio_audit|resource|transcripts_message"
```

Expected: all pass. `core.cli_kept_replies` covers the contract with synthetic folders. `test_cli_kept_replies` sends once with the stand-in, starts the studio again and reads the answer from the list.

By hand: Tools > Claude Code replies..., choose an entry, Copy.

Not covered: a real Claude Code answer.
