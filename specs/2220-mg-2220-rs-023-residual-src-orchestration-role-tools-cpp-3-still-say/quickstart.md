# Quickstart: MG-2220

1. From the slot root: `cmake -DROOT=. -P tests/governance/claims/no_benefit_claim.cmake` prints
   `no_benefit_claim: OK <N> files`.
2. Planted: `cmake -DROOT=. -DPLANT=<tmp> -P tests/governance/claims/no_benefit_claim.cmake` prints
   `no_benefit_claim: OK planted rejected src/planted.cpp:1`.
3. Through CTest in the release build: `ctest --preset agent-ninja-release -R "^backlog\.cap_0579\."` (2 tests pass).
4. The role tool set document check still passes unchanged: `ctest --preset agent-ninja-release -R "r6_280|role_toolsets"`.
See [contracts/claim-check.md](contracts/claim-check.md).
