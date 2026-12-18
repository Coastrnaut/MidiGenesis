# Quickstart: MG-3682

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests` (through the build token, `-j 8`).
2. Run: `ctest --preset agent-ninja-release -R "^core\.chart_reference$"`. Expected output: `chart_reference_check: OK`,
   with a line `ids 50 agree`.
3. Planted failures are part of the test. Each planted copy prints its refusal line (`missing take.empty`,
   `duplicate pattern.bend`, `unknown pattern.wobble`) before OK.
4. Read `docs/mgl/chart.md`. Look up any id from an MG-3674 manifest by searching for its backticked heading.
5. Regression: `ctest -R "^(core\.nollm|cli\.nollm|mgl\.chart|cli\.factory_prompt|core\.factory_harness)"` passes
   unchanged.
6. Evidence: the targeted test logs go to `C:/GIT/MidiGenesis-tmp/f-programme/slot7-*.log`. CTest's own log is in
   `build/windows-msvc-ninja/Testing/Temporary/LastTest.log`.
