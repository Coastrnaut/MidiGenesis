# Quickstart: MG-975

1. Build: `cmake --build --preset agent-ninja-release` (through the build token).
2. Run: `ctest --test-dir build/windows-msvc-ninja -C Release -R "^(evidence\.r7_runner_failure_standins|governance\.r7_recorded_inputs_no_peek|governance\.r7_fixture_regeneration|governance\.r7_residual_python)$"`
   -> 4/4 pass.
3. Planted failures are in each test's self-tests (FS, NP-001..015, FR-001, RS-001/002); the run prints the check count.
4. Certificate (candidate SHA only, not CTest): `mg_core_tests r7_recorded_inputs_no_peek --repo . --git git --work <tmp> --certificate --forbid <sealed folder> --forbid <its backup>` (the operator names both folders; no test source does).
