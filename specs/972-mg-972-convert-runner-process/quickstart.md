# Quickstart: MG-972

1. Configure and build the slot (`agent-ninja-release`).
2. `ctest --test-dir build/windows-msvc-ninja -C Release -R "^(governance\.r6_runner.*|governance\.r6_claim_table_rules_frozen|governance\.r6_test_lists_per_area)$"`
   -> all pass, each printing its OK line.
3. Mutation run (before the old files are deleted): `cmake -DROOT=<repo> -DBIN=<copied binaries> -DPYTHON=<python>
   -DWORK=<scratch> -P specs/972-mg-972-convert-runner-process/evidence/mutation-run.cmake` -> `mutation run: OK`.
4. Property comparison: `props-snapshot` before (main) and after, `props-compare` -> `properties: OK`.
5. `ctest -R "^(governance|docs)\."` and `governance.r7_test_oracle_allowlist` pass.
