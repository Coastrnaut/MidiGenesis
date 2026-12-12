# Quickstart: diversity search reference screen

1. `ctest --preset agent-ninja-release -R "^core\.screen_qd_reference$"` - the song as its own approved reference
   flags at least one candidate; an unrelated reference flags none; exclude leaves no flagged id; no references gives
   the same report as before (no reference_screen).
2. `ctest --preset agent-ninja-release -R "^cli\.screen_qd_reference$"` - `studio lab qd --references` twice
   identical, flagged not empty; exclude; bad policy exit 2.
3. `ctest --preset agent-ninja-release -R "^(cli\.r6_studio_lab_commands|test_diversity_search)$"` - unchanged.
