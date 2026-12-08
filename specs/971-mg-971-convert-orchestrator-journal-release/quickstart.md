# Quickstart: validate MG-971

Prerequisites: MG-966 and MG-970's HB shared code on the branch; MG-950, MG-955, MG-916 on main; Release slot build.

1. Fixture hashes before (plan-golden.json, fixtures/entries.md, fixtures/analyses/*) into evidence/fixtures-sha256.txt.
2. `props-snapshot` of main with `-DREGEX="^governance\.r6_(pipeline|journal|release|evidence_build)_"`.
3. Build; run `ctest --preset agent-ninja-release -R "^governance\.r6_(pipeline|journal|release|evidence_build)_"`
   -> 17 pass (the kill-point census runs as four parallel shards).
4. pyrandom self-check: the census program prints `pyrandom: OK` before drawing; a planted wrong constant must fail.
5. Mutation runs per area before deletion -> `mutation run: OK`; map lint per file -> OK.
6. Branch snapshot and `props-compare` -> `properties: OK tests=17`.
7. `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`, `governance.r6_test_honesty` pass.
8. Fixture hashes after equal step 1.
