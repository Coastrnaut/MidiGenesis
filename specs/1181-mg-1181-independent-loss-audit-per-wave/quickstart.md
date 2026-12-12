# Quickstart: MG-1181 (validation guide, after implementation)

1. Build Release through the build token (CLAUDE.md slot rules).
2. Run `governance.wave_loss_audit` and `governance.wave_loss_audit_negative` through the test token. Expected: the
   real tree passes (at delivery `wave audit: OK (0 waves, 0 obligations)`); each planted tree fails with its own code.
3. Before the first signed wave: the auditor writes `tests/fixtures/wave_audits/<wave-id>.tsv`, and the check passes
   before the lead lands the wave.
