# Quickstart: MG-3588 (validation, no real calls)

1. Build Release through the build token (agent slot rules).
2. `ctest --preset agent-ninja-release -R "core.cli_send_guard|qt.claude_cli_studio_entry|claude_cli_provider|gui.cli_send_preview"`
   with `QT_QPA_PLATFORM=offscreen`.
3. Expected: every refusal row of contracts/cli-send-guard.md passes; the fake claude is started only in the allow
   cases; the factory accepts `studio_claude_cli` and still refuses `studio_compose_claude` with a CLI config.
4. The existing API, local and offline provider tests pass unchanged.
