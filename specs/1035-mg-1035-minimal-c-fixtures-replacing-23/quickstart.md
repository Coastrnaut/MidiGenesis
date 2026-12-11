# Quickstart: MG-1035

From the slot root, after `cmake --preset windows-msvc-ninja` and the agent Release build (through the build token):

1. `ctest --preset agent-ninja-release -R "^governance\.r8_recorded_history"` -> `recorded history: OK 23 archives`
   and the self-test `OK (2 cases)`.
2. `ctest --preset agent-ninja-release -R "^research\.r8_e07_native"` -> the base run passes (`r6_e07: OK` on the
   native folder); the mutant test passes because E07 fails on E07-212.
3. `ctest --preset agent-ninja-release -R "^governance\.r8_(native_fixture_faults|e07_mutation_groups)$"`.
4. `ctest --preset agent-ninja-release -R "^research\.r6_e07"` -> the archive-fed tests still pass (unchanged).
5. Cost: `cmake -DCORE_TESTS=<bin>/mg_core_tests.exe -DROOT=. -DWORK=<build>/r8-native/cost -P
   tests/fixtures/native/cost.cmake` -> `evidence/cost-samples.tsv`.
