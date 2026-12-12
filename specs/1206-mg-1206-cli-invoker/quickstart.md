# Quickstart: MG-1206

Build Release through the build token, then `ctest --preset agent-ninja-release -R "^test_claude_cli_invoker$"
--timeout 900` through the test token. Expected: argument equality with the fake's record, no `--bare`, no credential
variable in the child, cell folder outside the repository and removed, timeout / idle / cancel stops, refusals.
