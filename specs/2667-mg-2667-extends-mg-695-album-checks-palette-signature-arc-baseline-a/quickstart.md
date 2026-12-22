# Quickstart: MG-2667

Build `mg_core_tests` and `midigenesis_ws`, then
`ctest --preset agent-ninja-release -R "^(core\.album_timbre_consistency|cli\.album_timbre|core\.r6_album_palette)$"`.
Expected: all pass. By hand: `studio album timbre --project P --json` on a project with an album.
