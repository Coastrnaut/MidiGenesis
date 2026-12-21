# Quickstart: MG-2620

Build (token): `--target mg_core_tests mg_qt_tests`.

Run: `ctest --preset agent-ninja-release -R "^(backlog\.r8_347\.ac01|test_sent_effort_adapters|core\.provider_ops|docs\.audit_fields|core\.r6_pin_model|test_claude_messages|test_local_compatible|test_audit_replay)$"`

Expected: all pass; see contracts/audit-effort.md.

## Fail check (SC-002), run 2026-12-20

- Old behaviour put back in the slot only: the sent effort not written to the audit record.
- `backlog.r8_347.ac01` then failed: exit 1, nine failed checks (records 1, 3 and 4, the JSON values, both round trips and the length limit).
- Change removed, rebuilt: `backlog.r8_347.ac01` passed. Nothing of the old behaviour was committed.
