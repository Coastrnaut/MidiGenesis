# Quickstart: MG-2574

Build (token): `--target mg_core_tests mg_studio_tests`.

Run: `ctest --preset agent-ninja-release -R "^(core\.online_offer_consent_declined|backlog\.r8_301\.ac01|core\.online_offer|test_declined_consent_offline)$"`

Expected: all pass (see contracts/declined-consent.md for the counters).
