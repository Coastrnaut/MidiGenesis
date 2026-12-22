# Quickstart: MG-2310

1. Build `mg_core_tests` through the build token (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^(backlog\.r8_037\.ac01|backlog\.cap_0187\.|cli\.r6_studio_lab_rank_pools)$"` through
   the test token: all pass; ac01 prints the jazz warning and `1 of 3 candidates ...`.
3. Planted fault: skip the warning loop; ac01 fails.
