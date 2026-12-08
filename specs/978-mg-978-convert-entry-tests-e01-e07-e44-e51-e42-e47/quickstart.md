# Quickstart: validating MG-978 (after implement)

Prerequisites: predecessors merged (spec Assumptions); a Release build of the slot (`agent-ninja-release`).

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"`.
2. Feature tests: `ctest --preset agent-ninja-release -R "^research\.r6_e(01|07|44|51|42|47)(_dry_run)?$" -j 8` (through the
   build token); expect each `r6_eNN: OK checks=<n>`.
3. Residual and registry: `ctest ... -R "^governance\.r7_(residual_python|fixture_regeneration|test_oracle_allowlist|tests_no_holdout_names)$"`.
4. Mutation run: `cmake -DMODE=run -DCASES=specs/978-.../evidence/mutation-cases.txt -DLOG=<work>/mutation.log ... -P
   tests/harness/mutation_driver.cmake`; expect `mutation run: OK cases=<n>`.
5. Properties: `props-snapshot` before (main) and after, then `props-compare` with the allowed file; expect
   `properties: OK`.
6. Map lint: `map-lint` per `evidence/assertion-map-eNN.md`; expect `assertion map: OK`.
7. Registration freeze: `git diff --stat main -- scripts/experiments/frozen.json scripts/experiments/multiplicity_registry.json tests/r6/e47/frozen-mapping.json tests/r6/e44/fixtures tests/r6/metamorphic/briefs tests/r6/theory/fixtures/manifest.json` is empty, `git diff main -- docs/lab/paper/v2/deviation-log.md` changes no registration row, and `freeze --check` prints OK.
7a. Class I: `git status --porcelain` shows nothing under out/; `git grep -n "verdict" tests/r6/e42` finds no committed class I record.
7b. `ctest ... -R "^governance\.temp_leak$"` passes with research.r6_e51 listed.
8. Full Release ctest after the final `git merge main`.
