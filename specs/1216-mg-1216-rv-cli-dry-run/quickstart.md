# Quickstart: MG-1216

`ctest --preset agent-ninja-release -R test_real_validation_cli --timeout 900`: the dry-run case checks the cli_plan,
the cell bounds and tools, `run worst_estimate_usd`, and that the fake's record file (FAKE_CLAUDE_RECORD) is absent.
