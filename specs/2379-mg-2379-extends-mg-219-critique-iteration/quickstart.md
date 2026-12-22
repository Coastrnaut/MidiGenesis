# Quickstart: MG-2379

Build `mg_core_tests` and `test_orch_iteration` through the build token, then run through the test token:
`ctest --preset agent-ninja-release -R "^(backlog\.r8_106\.|unit\.test_orch_iteration|test_orch_iteration)"`.
Expected: the four ac tests and the MG-219 tests pass. Contract: contracts/iteration-policies.md.
