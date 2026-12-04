# MG-828 (R6-252) evidence: start-screen connection (RP-178 F1-01, F1-02)

Revision (slot HEAD, main merged at fecadfad): `0783f548bff4eda9d5280416902cc4e3ab1dc878`
Branch: feat/mg-828-start-screen-connection, slot .claude/worktrees/slot-5. Preset windows-msvc-release (MSVC, Qt 6.11.1).
No provider contacted: scripted detect runners, scripted MOCK Claude models port (0 requests), 0 provider chains. 0 USD.

## Failing first (test-first, before the implementation)

| Run | Command | Exit | Log sha256 |
|---|---|---|---|
| named tests against the withdraw stub and the unchanged flow (commit 87f525cf) | `ctest --preset windows-msvc-release -R "^(gui\.r6_connect_local_not_ready_explained\|gui\.r6_connect_cancel_restores_offer\|core\.r6_online_offer_withdraw)" -j 8` | 8 (0/3 passed; core: US3-1/2/3/5 fail) | c49856af2a37c7af5b6723d3b5d29dd3517e180c820494274b7cfde2434c1b88 |
| localNotReadyExplained, same build | `mg_studio_tests r6_connect_flow -o ...,txt localNotReadyExplained` | 1 (status '' for no_server: F1-01) | 0d20a779b589c8f1195c0a4a5876adf8a70781970a3685f08468495267438c89 |
| cancelRestoresOffer, same build | `mg_studio_tests r6_connect_flow -o ...,txt cancelRestoresOffer` | 1 (mode Accepted after Cancel: F1-02) | d0eb052219462b1366d75453bb4444d7a7ee75b5c05398865cdd348abb8ad7ce |

## After the implementation (final revision)

| Run | Command | Exit | Result | Log sha256 |
|---|---|---|---|---|
| test-count check | `ctest --preset windows-msvc-release -N -R "^(gui\.r6_connect_local_not_ready_explained\|gui\.r6_connect_cancel_restores_offer\|core\.r6_online_offer_withdraw)"` | 0 | Total Tests: 3 | - |
| named tests | `R6RX=... ctest --preset windows-msvc-release -R %R6RX% -j 8` (below normal) | 0 | 3/3 passed | e526a5c2f305719a42f13fe62e0dc59f3f8317d7a5c5902bc3d0e838538afd72 |
| Release build | `cmake --build --preset windows-msvc-release -j 8` (below normal) | 0 | - | b39e03e89f5ce024ba499fe9e930b769123a04017af318b945b44a17c16efb3b |
| full Release ctest | `ctest --preset windows-msvc-release -j 8` (below normal) | 8 | 1291/1292; governance.r6_premerge_freshness failed under load and passed alone (21 s) | 4979edc91ddc4d551a74ede2c0e84ffc1f6654840f12c4655f5c09d0fc4c0f63 |
| core-release build and tests | - | - | skipped (B6, the lead's gate covers); Qt-free rule guarded by the configure-time mg_core link check and governance.qt_free_core | - |

Test output lines: "local not ready explained: 5 states, 7 scripted detections, 0 model-list requests, 0 chains" (6 journeys plus
the AI settings page's own scripted detection on open); "cancel restores offer: 3 journeys cancelled, 3 scripted detections,
0 model-list requests, 0 chains"; "r6_online_offer_withdraw_check: OK (5 parts)".

Earlier full runs on this branch (before later main merges) found and fixed: ux.capability_map (rows for the two new
controls) and test_round4_accessibility_gate (Tab order: buttons moved into the button row).
