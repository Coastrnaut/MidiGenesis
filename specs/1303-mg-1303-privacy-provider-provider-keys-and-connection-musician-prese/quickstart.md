# Quickstart: MG-1303

Build `mg_core_tests` (connect_presentation_check), `cli_setup_summary_check` and the updated route tests through the
build token, then run:

```text
ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0017\.|test_claude_cli_studio_route$|test_claude_cli_live_guard$|test_cli_send_preview$|test_proof_d_cases$|test_claude_cli_usage_reader$)"
```

Expected: all pass; no network use and no Claude Code start (planted failures and a fake program).
