# Quickstart: validate MG-828

1. `cmake --preset windows-msvc` (CMake files changed), then build Release at below-normal priority, `-j 8`.
2. Count check: `ctest --preset windows-msvc-release -N -R "^(gui\.r6_connect_local_not_ready_explained|gui\.r6_connect_cancel_restores_offer|core\.r6_online_offer_withdraw)"` -> `Total Tests: 3`.
3. Run the three tests (offscreen, timeout 300): all pass; output shows 0 model-list requests and 0 chains.
4. Expected: see contracts/connection-flow.md and spec User Stories 1-3.
