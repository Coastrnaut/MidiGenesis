# Outside converge: MG-3461

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **converged**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

| Item | (a) Product caller | (b) Registered gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 net.redirect entry | catalogue src/shell/recovery.cpp (Qt-free); shown from Models > Provider studio > Check connection: ProviderStudio check (src/gui/provider_studio.cpp:1225-1230, consent first) -> runProvider :1250 -> net.* failure branch :1379-1384 (recoveryText of the code; transport text only to the log); also role-task redirect text via MG-1077's route (test_cloud_regression) | core.shell_recovery Passed; test_redirect_recovery_text (loopback 307 stand-in) Passed; test_provider_studio Passed (all tier_gate) | exact net.redirect sentences checked by core.shell_recovery and test_redirect_recovery_text (no address, 1 connection) |
| FR-002 every net.* code has an entry | same | core.net_recovery_codes (tier_gate) Passed | - |
| FR-003 no facts inserted | recovery.cpp network entries fixed text; provider_studio.cpp:1382 calls recoveryMessage(code) without facts | core.shell_recovery Passed (facts given do not change network text) | checked |
| FR-004 source scan check | test-only by design (tests/core_standalone/net_recovery_codes.cmake, tests/shell.cmake:107-109) | core.net_recovery_codes Passed | - |
| FR-005 planted case | test-only by design (tests/shell.cmake:110-113) | core.net_recovery_codes_planted (tier_gate) Passed | - |
| FR-006 old messages and network behaviour unchanged | no change to src/qt network layer for this id | core.shell_recovery, test_served_model_text, test_mg4379_lost_settings_window Passed | - |
| SC-001 18 codes non-general | as FR-002 | core.net_recovery_codes Passed | - |
| SC-002 planted fails 1/1 | as FR-005 | Passed | - |
| SC-003 0 messages with key/payload/address | as FR-003 | core.shell_recovery, test_redirect_recovery_text Passed | checked |

Earlier Phase 5 Convergence task T009 (window route) is implemented at provider_studio.cpp:1379-1384 and tested by
test_redirect_recovery_text. Egress: the check runs only after consent (provider_studio.cpp:1225-1228); the redirect is
refused, not followed. No gap.
