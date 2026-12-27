# Quickstart: MG-1321

Prerequisite: an agent Release build (`agent-ninja-release`) of mg_core_tests and the studio CLI (midigenesis_ws).

1. `ctest --preset agent-ninja-release -R "^backlog\.cap_0035\.ac0[1-3]_"` → three passes with a mock provider and
   planted ledgers: a confirmed credit rejection retries the same cell once on the authorized key with an identical
   hash and two entries (ac01); unauthorized or ineligible keys get no retry (ac02); a planted disconnect gets no retry,
   no key change, and the replay is refused (ac03).
2. `ctest --preset agent-ninja-release -R "^cli\.cap_0035_keys_retry$"` → the three person rows and the `keys list`
   fields per contracts/cell-retry.md.
3. Regression: `ctest -R "^(core\.r6_multikey_.*|governance\.r6_multikey_redaction|cli\.r6_studio_keys.*)$"` unchanged.
4. Governance: `ctest -R "^governance\.(interface_index|r6_test_honesty)$"` after regenerating the interface index.

Operator step (not an agent): authorizing real keys and running paid lanes. No step contacts a provider.
