# Quickstart: MG-871 validation

From the slot root, through the build token (CLAUDE.md slot rules):

1. Build: `cmake --build --preset agent-ninja-release`.
2. Named tests: `ctest --preset agent-ninja-release -R "^(core\.r6_multikey_rollover|core\.r6_multikey_caps|core\.r6_multikey_no_resend|test_credentials_multikey|governance\.r6_multikey_redaction)$"` → 5/5 pass.
3. Expected: rollover only on cap and credit refusals (see contracts/key-ring.md), one notice + one ledger + one
   journal record per rollover, provider calls == requests, planted keys absent from every scanned output.
