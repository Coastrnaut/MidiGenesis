# Quickstart: MG-2704

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis_ws midigenesis_studio_core` (through the build token).
2. Core check: `ctest --preset agent-ninja-release -R "^core\.album_dup_controls$"` - expects `album_dup_controls_check: OK`;
   transpose and time-scale probes caught on main-01..04, the mode-change miss rate printed, every planted fault rejected.
3. CLI: `ctest --preset agent-ninja-release -R "^cli\.album_dup_controls$"` - default output equal to a run before the
   flag existed (no `controls` key), controls present and byte-identical on rerun.
4. Regression: `ctest -R "^(core\.r6_album_dup_(guard|mask)|cli\.r6_album_duplicates)$"` still pass.
