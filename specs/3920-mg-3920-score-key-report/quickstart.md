# Quickstart: MG-3920

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests`
2. Run: `ctest --preset agent-ninja-release -R "^backlog\.cap_0502\.ac01_"` (through the test token).
3. Expected: the test prints `musicxml_keeps_or_reports_check: OK`. With the planted fault (key items removed from the report)
   it is refused inside the test; with the new loop removed from the export the test fails naming the bar 5 and bar 6 items.
4. Also run `^(export\.|musicxml\.|backlog\.cap_0173\.)` to see the score pins unchanged.
