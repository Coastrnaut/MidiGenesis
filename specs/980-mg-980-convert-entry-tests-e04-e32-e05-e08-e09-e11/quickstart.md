# Quickstart: verify MG-980

Run from the slot root through the build token (CLAUDE.md slot rules). Never run binaries from a gate worktree.

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`.
2. Converted tests (expected: each prints `r6_eNN: OK checks=<n>`, n not below its old count):
   `ctest --preset agent-ninja-release -R "^(research\.r6_e04|research\.r6_e32|research\.r6_e05|research\.r6_e08|research\.r6_e09|research\.r6_e11)$" -j 8 --timeout 900`
   (through the same token wrapper).
3. Kit checks over the new files: `-R "^governance\.r7_(residual_python|fixture_regeneration|recorded_inputs_no_peek|test_oracle_allowlist|tests_no_holdout_names)$"`
   (expected: OK lines; these six entries counted as converted).
4. Mutation run (MG-966 driver): `cmake -DMODE=run -DCASES=specs/980-.../evidence/mutation-cases.txt -DLOG=<work>/mutation.log ... -P tests/harness/mutation_driver.cmake`
   (expected: `mutation run: OK cases=<n>`; every old planted case fails in both, every baseline passes in both).
5. Map lint per entry: `cmake -DMODE=map-lint -DMAP=specs/980-.../evidence/map-eNN.md -DNEW_SOURCE=tests/r6/eNN/test_eNN.cpp -P tests/harness/mutation_driver.cmake`.
6. Properties: `props-snapshot` before and after, then `props-compare` (expected: only the declared FAIL expression).
7. Registration intact: `freeze --check` prints OK; `git diff main -- scripts/experiments/frozen.json` and the pinned files
   show nothing.

Expected failure demonstrations: a planted stale fixture fails regeneration naming the first differing JSON path; editing
one fixture byte fails the manifest check; a residual file that assigns a literal to a baseline constant fails
`governance.r7_residual_python`.
