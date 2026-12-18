# Quickstart: MG-3588 (validation, no real calls)

1. Build Release through the build token (agent slot rules).
2. `ctest --preset agent-ninja-release -R "core.cli_send_guard|qt.claude_cli_studio_entry|claude_cli_provider|gui.cli_send_preview"`
   with `QT_QPA_PLATFORM=offscreen`.
3. Expected: every refusal row of contracts/cli-send-guard.md passes; the fake claude is started only in the allow
   cases; the factory accepts `studio_claude_cli` and still refuses `studio_compose_claude` with a CLI config.
4. The existing API, local and offline provider tests pass unchanged.

## Evidence (T019)

Run 2026-12-18 02:27-02:50 EST on branch fix/pregate-ticks (origin/proto/1217 022bec9ac plus spec ticks; product
code identical to 022bec9ac), slot-2 Release build (agent-ninja-release), QT_QPA_PLATFORM=offscreen, through the test
token: `ctest -R "^(governance|docs|core|gui|mcp|ai|cli)\.|^test_" -j 8 --timeout 900`. Result: 100% passed, 2081 of
2081, 0 failed; 1 skipped by its own condition (mcp.export_musicxml_xsd). Log: slot-2 build/pg-3588-3589.log, copy at
MidiGenesis-tmp/f-programme/pregate-ticks-ctest-20261218.log.

Quickstart tests, each passed: core.cli_send_guard, test_claude_cli_studio_entry (the qt.claude_cli_studio_entry entry),
test_claude_cli_studio_route, test_claude_cli_provider, test_cli_send_preview (gui.cli_send_preview), cli.proof_d_record.
SC-004's unchanged paths: every other test_claude_cli_* (flags, invoker, preflight, stream, usage_reader), the 282
`governance.`/`docs.` tests and the core, gui and qt (test_*) areas passed in the same run.
