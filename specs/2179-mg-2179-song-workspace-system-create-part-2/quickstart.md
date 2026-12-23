# Quickstart: MG-2179

1. `ctest --preset agent-ninja-release -R "^core\.composer_new_song$"` - title rule, summary, planted extra track named,
   planted bypass has no mark, studio input route.
2. `QT_QPA_PLATFORM=offscreen ctest --preset agent-ninja-release -R "^backlog\.cap_0542b\.ac01_one_new_song_creation_path$"`
   - wizard, AI window Apply and `midigenesis_ws create` with the title "Night Drive" give equal summaries; empty
   titles give "Untitled song"; the AI chart is version 2.
3. Regression: `^(test_quick_start_wizard|test_simple_mode|cli\.pad_bass_guard_new_songs)$`.
No step contacts a provider (the AI window is given a fixture chart string).
