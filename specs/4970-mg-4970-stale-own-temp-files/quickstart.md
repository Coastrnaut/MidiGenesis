# Quickstart: MG-4970

After gate 6, from the worktree, through the tokens:

1. Build `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "^core\.util_file_io" -j 8 --timeout 900`: the MG-4970 cases pass (a planted
   leftover of an ended child process is removed by the next save; one named with the test's own id is kept; the
   look-alike names are kept; a read-only leftover stays and the save succeeds).
3. Plants (each red with its own case, then green): no clearing; liveness not checked; looser name match.
4. `ctest -R "^cli\.group5_midi_export_e2e$" --repeat until-fail:20 -j 8`.
