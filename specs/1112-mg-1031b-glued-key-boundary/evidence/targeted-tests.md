# Evidence: MG-1031b targeted tests (T006)

Slot-2 Release build (full), round8/mg-1079b-followups at 7abae09b5, 2026-12-10, through the tokens. Planted values are fake.

| Test | Result |
|------|--------|
| core.secret_scan_golden (21 glued rows, 5 kept rows, 3-key count) | Passed |
| core.secret_scan_adversarial (9 new glued inputs of 1 MiB; worst 0.051 s per input, limit 2 s) | Passed |
| core.secret_scan_unicode, core.secret_scan_mask, core.leak_check, policy.secret_scan_negative | Passed |
| core.redaction_parity (3179 cases, 485 reviewed differences, 0 failures; new entries tp-sk-after-dash and generated:glued_key) | Passed |
| core.privacy_summary, test_privacy, test_privacy_payload, governance.r6_multikey_redaction | Passed |

Note: the 1 MiB repeated-prefix inputs are single runs over 256 bytes and become `[long token]` first; the four
"runs" inputs (200-byte runs) exercise the glued pass at every start. quality_gate and quality_gate_negative are not
changed by this feature (no file of theirs touched).
