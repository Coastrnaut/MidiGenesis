# Quickstart: MG-1300

Build `mg_core_tests` and `mg_qt_tests`, then
`ctest --preset agent-ninja-release -R "backlog\.cap_0014\.|test_claude_connect"`.
Expected: pass; 0 model-list calls for wrong values (1 for the plant); 0 canary files (1 for the plant); readiness
lines "Connection: connected ..." and "Plan check: invalid (...)".

## Results (slot-7, Release, Ninja)

| Test | Result |
|------|--------|
| backlog.cap_0014.ac01_keyring_unavailable_no_canary | Passed |
| backlog.cap_0014.ac02_wrong_value_zero_calls | Passed |
| backlog.cap_0014.ac03_statuses_apart | Passed |
| core.claude_connect | Passed |
| test_claude_connect | Passed |
| test_credentials, test_credentials_multikey | Passed |

Wrong provider and url values: 0 model-list calls (plant 1). Keyring unavailable or locked: connect fails StoreFailed,
offers work_offline and local_model, 0 canary files (plant found). Readiness lines kept apart; ac03 plan invalid
(plan.llm.no_mgl). Product guards (`agent-ninja-product`): 2533 of 2533 passed.
