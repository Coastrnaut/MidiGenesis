# Quickstart: validate MG-1016

1. Configure and build through the build token (`cmake --preset windows-msvc-ninja`, then
   `cmake --build --preset agent-ninja-release`).
2. Through the test token: `ctest --preset agent-ninja-release -R "^evidence\.r8_(inv|invariant)" -j 4 --timeout 900`
   (8 tests: map, map self-test, 3 invariant tests, 3 mutants WILL_FAIL). Expected: all pass.
3. The map check prints the not-yet-retirable list (every entry today: each keeps its `research.r6_eNN` harness row).
4. Targeted: `^(governance|docs)\.` and `governance.r7_test_oracle_allowlist`.
