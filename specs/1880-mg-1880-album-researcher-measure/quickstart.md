# Quickstart: MG-1880

Build `mg_core_tests` and run `ctest --preset agent-ninja-release -R "^cli\.studio\.album_continuity_percentile$"`;
it prints `album_g147_check: OK continuity` (independent recomputation for 3 and 4 tracks; planted: one control
order, a different control set; sampled run reproducible for the seed).
