# Quickstart: MG-3449 validation

Prerequisites: a configured `windows-msvc-ninja` slot; scripted mock providers only (no key, no network).

1. Build: `mg_core_tests` and `mg_studio_tests` through the build token.
2. Core: `ctest --preset agent-ninja-release -R "^core\.send_rights$"`. Expect `send_rights_check: OK`: material
   classification (own, smf-import, song-text-import, Create), the check (missing, wrong hash, matching), the record
   line keys, a write failure refused, and a model-provider transport stand-in that never calls the mock without a
   confirmation.
3. GUI (offscreen): `ctest --preset agent-ninja-release -R "^test_send_rights$"`. Expect: imported song + No -> zero
   mock calls and `send.rights_declined`; Yes -> one call and one record line; own song -> no question, no
   `send-rights.jsonl`; each transport refuses an unconfirmed imported request.
4. Regression: `ctest -R "^(core\.api_verb_route|test_api_verb_route|test_ai_verbs_gui)$"` stays green (own-song bytes).
