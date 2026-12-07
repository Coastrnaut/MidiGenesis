# Quickstart: MG-992

From the slot root (Windows, through the build token):

1. Configure and build: `cmake --preset windows-msvc-ninja`, then build `agent-ninja-release`.
2. Run the check: `ctest --preset agent-ninja-release -R "^governance\.r7_windows_only_labels$"` -> passes, prints
   `r7_windows_only_labels: OK` with the count of windows_only tests and the 5 planted cases refused.
3. List the labelled tests: `ctest --preset agent-ninja-release -L windows_only -N` -> 3 tests on Windows, all run.
4. Full suite: `ctest --preset agent-ninja-release -j 8 --timeout 900` -> same results as before plus the new test.
5. Linux (MG-993 CI job): the 3 tests are reported "Not Run (Disabled)"; the CI skip report prints each reason.
