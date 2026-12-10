# Quickstart: validate MG-1074

From the slot root (build and ctest only through the build/test token; see CLAUDE.md):

1. Build: `cmake --build --preset agent-ninja-release -j 8` (token wrapper).
2. Run: `ctest --preset agent-ninja-release -R "^(core\.shell_simple|test_first_song_task_path|test_simple_mode|test_first_run_accessibility)$" -j 8 --timeout 900`
   with `MG_FIRST_SONG_REPORT=build/logs/mg1074-first-song.json` (QT_QPA_PLATFORM=offscreen is set by the test).
3. Expect: all pass; the JSON report has `routes[page].interactions <= routes[menu].interactions`, pointer and
   outbound counts 0, `export.parsed` and `export.notes_match_song` true, human fields "not evaluated".
4. Logs: `build/logs/r8-ct-1074.log` (ctest output) and the JSON report above.
