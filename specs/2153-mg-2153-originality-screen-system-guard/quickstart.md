# Quickstart: MG-2153

Build `mg_core_tests` (token wrapper), then `ctest --preset agent-ninja-release -R "^backlog\.cap_0521\.ac0[12]_"`.
Expected: `reference_guard_check ac01: OK` and `reference_guard_check ac02: OK`. All references are planted synthetic songs built in the test.
