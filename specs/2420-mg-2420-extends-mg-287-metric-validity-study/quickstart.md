# Quickstart: MG-2420

1. Build `mg_core_tests` and `validity_tool` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_147\.ac0[1-3]$"` -> 3 pass; also the existing MG-287 validity tests (`-R validity`) pass unchanged.
3. Each `MG2420_PLANT=acNN` build fails its case.
