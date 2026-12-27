# Quickstart: A changed consent text asks again (MG-4374)

Needs a build of `mg_qt_tests` and `mg_studio_tests` or whatever program holds the two tests; no real Claude Code and no network.

```powershell
ctest --preset agent-ninja-release -R "^(test_cli_send_preview|test_claude_cli_studio_route)$"
```

Expected: both pass. With the planted fault `planted-4374-no-comparison.patch` exactly the rows about another text and a missing fingerprint fail.
