# Quickstart: MG-4970

After gate 6, from the worktree, through the tokens:

1. Build `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "^core\.util_(save_.*|replace_file)$" -j 8 --timeout 900`: the MG-4970 cases pass (a
   leftover of an ended child process stays while it is younger than 7 days, and the next save removes it when it is older; one named
   with the test's own id is kept; the look-alike names, a folder and a link of the pattern's name are kept; a leftover that is held
   open stays and the save succeeds; a save near the length limit works).
3. Plants (each red with its own case, then green): no clearing; liveness not checked; looser name match; mark not compared; the age not looked
   at; no second name. Only after the owner's yes.
4. `ctest -R "^cli\.group5_midi_export_e2e$" --repeat until-fail:20 -j 8`.
5. By hand, not a test: `mg_core_tests util_file_io_check timing <folder>` prints the median time of one save beside 0, 1,000 and
   10,000 files.
