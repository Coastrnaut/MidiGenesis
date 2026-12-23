# Quickstart: MG-2500
`ctest --preset agent-ninja-release -R "^backlog\.r8_227\.ac01$|^core\.large_song_path$|^cli\.r6_bench_smoke$" -j 8 --timeout 900`
Manual: `studio bench run --params "{\"large_only\":true}" --out bench.json` and read `edit_latency.active_track_edit`.
