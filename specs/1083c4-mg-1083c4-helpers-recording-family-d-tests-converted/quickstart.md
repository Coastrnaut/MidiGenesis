# Quickstart: MG-1083c4

1. Build through the build token (agent-ninja-release), reconfigure first after a CMake edit.
2. `ctest --preset agent-ninja-release -R "^research\.r7_(recording_step|helpers)$" -j 4 --timeout 900` through the
   test token: expect 2/2, recording step with its unchanged pass line.
3. Mutation proof (before the old file is reduced): `cmake -DROOT=<repo> -DBIN=<Release> -DPYTHON=<python>
   -DWORK=<scratch> -DLOG=<log> -P evidence/mutation-run.cmake`: every line `agree=yes`.
4. Census: `^governance\.(r8_python_census|r6_no_python_tooling|r6_test_honesty)` pass.
