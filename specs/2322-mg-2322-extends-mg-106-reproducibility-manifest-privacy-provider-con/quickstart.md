# Quickstart: MG-2322

Prerequisite: an agent Release build (`agent-ninja-release`) of mg_core_tests and midigenesis.

1. `ctest --preset agent-ninja-release -R "^backlog\.r8_049\.ac01$"` → planted capabilities, hints and audit records
   (real-provider and mock records, all planted; no provider object sends anything) give the expected basis for every
   fact; the session audit JSON carries `model_support` and the same capability fingerprints as before; a manifest built
   with a recorded plan carries `modelRequest.support`, one without is byte-identical to the pre-feature bytes.
2. `ctest --preset agent-ninja-release -R "^(cli\.export|cli\.reproduce|backlog\.r8_049\.ac02)$"` → the five reproduce
   answers with their exit codes (contracts/model-support-record.md), and docs/cli/README.md names both levels.
3. Regression: `ctest -R "^(ai\.capability_fingerprint|backlog\.r8_362\.ac0[1-4])$"`.
4. Governance: `ctest -R "^governance\.(interface_index|r6_test_honesty)$"` (new schema literal).
No step contacts a provider or reads a credential.
