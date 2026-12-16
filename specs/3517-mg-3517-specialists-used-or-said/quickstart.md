# Quickstart: MG-3517

Tests (deferred to the final test run): `ctest --preset agent-ninja-release -R "^(ai\.song_specialists_said|test_ai_song_flow|test_role_catalog_panel)$"`

By hand: `midigenesis_ws studio song create --brief brief.json --until generate --input song.mgworkspace --json` prints `specialists`.
