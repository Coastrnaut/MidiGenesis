# Quickstart: MG-1083c3

1. Build through the build token (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^evidence\.r7_(reproduce|reproduce_tracks|release)$" -j 4 --timeout 900`
   through the test token: expect 3/3 with the check counts of evidence/old-run.txt.
3. Mutation proof (before the Python files are deleted): `cmake -DROOT=<repo> -DBIN=<Release> -DPYTHON=<python>
   -DORACLE=<oracle export> -DWORK=<scratch> -DLOG=<log> -P evidence/mutation-run.cmake`: every line `agree`.
4. Census: `^governance\.(r8_python_census|r6_no_python_tooling|r6_test_honesty)` pass.
