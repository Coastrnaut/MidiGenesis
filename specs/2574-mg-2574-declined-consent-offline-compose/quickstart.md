# Quickstart: MG-2574

Build (token): `--target mg_core_tests mg_studio_tests`.

Run: `ctest --preset agent-ninja-release -R "^(core\.online_offer_consent_declined|backlog\.r8_301\.ac01|core\.online_offer|test_declined_consent_offline)$"`

Expected: all pass (see contracts/declined-consent.md for the counters).

## Fail check (SC-002), run 2026-12-20

- Old behaviour put back in the slot only: the generic text without the offline fallback.
- `backlog.r8_301.ac01` then failed: `declineLeadsToOfflineCompose` failed on a compared value; the first try did not start (Qt was not on the path) and was not counted.
- Change removed, rebuilt: `backlog.r8_301.ac01` passed. Nothing of the old behaviour was committed.
