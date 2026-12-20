# Quickstart: MG-1715

1. Build `mg_core_tests` (agent-ninja-release preset, through the build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0259\.ac03_offline_lane_song$"` prints `offline_lane_check: OK`.
3. By hand: `midigenesis_ws studio song create --project P --brief brief.json --lane offline --until generate --out-dir OUT --json` shows `lane.stages_skipped` with 3 entries and writes `OUT/song.mid` and `OUT/song.mgl`.
