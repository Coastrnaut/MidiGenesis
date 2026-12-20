# Quickstart: MG-2620

Build (token): `--target mg_core_tests mg_qt_tests`.

Run: `ctest --preset agent-ninja-release -R "^(backlog\.r8_347\.ac01|test_sent_effort_adapters|core\.provider_ops|docs\.audit_fields|core\.r6_pin_model|test_claude_messages|test_local_compatible|test_audit_replay)$"`

Expected: all pass; see contracts/audit-effort.md.
