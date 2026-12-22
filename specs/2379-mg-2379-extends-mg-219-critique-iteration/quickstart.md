# Quickstart: MG-2379

Build `mg_core_tests` and `test_orch_iteration` (a Qt test, run with QT_QPA_PLATFORM=offscreen) through the build token, then run through the test token:
`ctest --preset agent-ninja-release -R "^(backlog\.r8_106\.ac0[1235]|test_orch_iteration)$"`.
Expected: the four ac tests and the MG-219 tests pass. Contract: contracts/iteration-policies.md.
