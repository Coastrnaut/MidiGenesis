# Quickstart: MG-1589

1. Build: `cmake --build --preset agent-ninja-release` (through the build token).
2. `ctest --preset agent-ninja-release -R "^(backlog\.cap_0214\.ac02_all_20_roles_in_song_flow|test_ai_song_flow_roles|core\.ai_song_flow|test_ai_song_flow)$"`
   (QT_QPA_PLATFORM=offscreen). Expected: all pass; the check prints `all_roles_song_flow_check: OK`.
3. Area tests: orchestration (`core.orchestration`, `core.specialist_roles`, role catalog tests).
