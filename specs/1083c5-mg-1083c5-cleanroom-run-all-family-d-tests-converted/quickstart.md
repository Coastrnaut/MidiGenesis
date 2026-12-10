# Quickstart: MG-1083c5

1. Build through the build token (agent-ninja-release), reconfigure after CMake edits.
2. `ctest --preset agent-ninja-release -R "^evidence\.r7_(cleanroom|run_all)$" -j 4 --timeout 900` through the test
   token: 2/2 with the check counts of evidence/old-run.txt.
3. Mutation proof before deletion: `cmake -DROOT=<repo> -DBIN=<Release> -DPYTHON=<python> -DQTBIN=<Qt bin>
   -DORACLE=<oracle export> -DWORK=<scratch> -DLOG=<log> -P evidence/mutation-run.cmake`: every line `agree=yes`.
4. Census: `^governance\.(r8_python_census|r6_no_python_tooling|r6_test_honesty)` pass; also
   `^governance\.r6_cleanroom_` (the shared header edit).
