# Quickstart: MG-1007

1. `mg_repo_check capability-catalog --self-test` → OK.
2. `ctest --preset agent-ninja-release -R "^governance\.r8_capability_catalog" -j 4 --timeout 900` (through the test
   token): the driver lists the build's tests, writes the census and the catalog under `r8_capability_catalog/`.
3. Read `summary.txt`: denominators per capability, unmapped count, retry-is-not-pass.
