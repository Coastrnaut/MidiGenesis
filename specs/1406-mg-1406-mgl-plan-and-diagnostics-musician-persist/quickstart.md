# Quickstart: MG-1406

1. Build `mg_core_tests` (agent-ninja-release, through the build token).
2. `ctest --preset agent-ninja-release -R "^cli\.studio_song\.best_of_n_plan$"` prints `studio_song_best_of_n_check: OK`.
3. By hand: `midigenesis_ws studio song create --project P --brief brief.json --attempts 4 --until generate --json` and read `result.attempts`.
