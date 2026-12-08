# Quickstart: validate MG-970

Prerequisites: MG-966 merged on the branch; MG-908, MG-910 (bundle, self-check) and MG-953, MG-954 (clean room,
reproduce) on main; Release build in the slot (`agent-ninja-release`, through the build token).

1. Fixture hashes before: `cmake -E sha256sum` over tests/r6/pipeline/bundle/golden-manifest.json,
   tests/r6/pipeline/cleanroom/compare-golden.json, tests/r6/pipeline/selfcheck/planted-report.json and
   tests/r6/pipeline/bundle/fixture-run/** into evidence/fixtures-sha256.txt.
2. Property snapshot of main (after `git merge main`): `cmake -DMODE=props-snapshot -DBUILD_DIR=<main build>
   -DREGEX="^governance\.r6_(bundle|cleanroom|selfcheck|reproduce)_" -DOUT=evidence/props-main.txt -P
   tests/harness/mutation_driver.cmake`.
3. Build and run the converted tests (build token, -j 8, below normal):
   `ctest --preset agent-ninja-release -R "^governance\.r6_(bundle|cleanroom|selfcheck|reproduce)_"` -> 12 pass.
4. Mutation run per area before deleting the old file: `-DMODE=run -DCASES=evidence/mutation-bundle.cases
   -DLOG=evidence/mutation-bundle.log ...` -> `mutation run: OK cases=<n>`.
5. Map lint per file: `-DMODE=map-lint -DMAP=evidence/map-test_bundle_verify.md -DNEW_SOURCE=...` -> OK.
6. Branch snapshot and `props-compare` against props-main.txt -> `properties: OK tests=12`.
7. `ctest -R "^governance\.(r7_test_oracle_allowlist|r7_tests_no_holdout_names|r6_test_honesty)$"` -> pass.
8. Fixture hashes after equal step 1.
