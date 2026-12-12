# Quickstart: all-voice screen mode

Build Release (agent preset), then:

1. `ctest --preset agent-ninja-release -R "^core\.screen_all_voice$"` — inner-voice candidate clear in top mode, hit in
   all_voice; re-rhythmed copy hit in `contour` with containment 1; unrelated reference clear in every representation.
2. `ctest --preset agent-ninja-release -R "^cli\.screen_all_voice$"` — `studio screen --mode all_voice` on the MG-669
   fixtures twice (identical bytes), unrelated source clear everywhere, `--mode nosuch` exits 2.
3. `ctest --preset agent-ninja-release -R "^(core\.r6_screen|cli\.r6_studio_screen|mcp\.r6_screen)$"` — top mode
   unchanged apart from `mode`.
