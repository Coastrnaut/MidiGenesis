# Quickstart: MG-3356

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis_ws midigenesis_studio_core` (through the build token).
2. Run: `ctest --preset agent-ninja-release -R "^(backlog\.mg3356\.|core\.r7_seam_table|cli\.r7_seam_table|cli\.r7_seam_section_ends)"`.
3. Expect: `r7_seam_table_check: OK` for the attribution mode; the two planted modes print failures (their PASS pattern is the failure count); the existing seam-table tests still pass unchanged.
