# Quickstart: validating MG-979 (after implement)

Prerequisites: predecessors merged (spec Assumptions); a Release build of the slot (`agent-ninja-release`).

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"`.
2. Feature tests: `ctest --preset agent-ninja-release -R "^research\.r6_e(48|49|39|50|56|58)(_dry_run)?$" -j 8` (through the
   build token); expect each `r6_eNN: OK checks=<n>`.
3. Residual and registry: `ctest ... -R "^governance\.r7_(residual_python|fixture_regeneration|test_oracle_allowlist|tests_no_holdout_names)$"`.
4. Mutation run: `cmake -DMODE=run -DCASES=specs/979-.../evidence/mutation-cases.txt -DLOG=<work>/mutation.log ... -P
   tests/harness/mutation_driver.cmake`; expect `mutation run: OK cases=<n>`.
5. Properties: `props-snapshot` before (main) and after, then `props-compare` with the allowed file; expect
   `properties: OK`.
6. Map lint: `map-lint` per `evidence/assertion-map-eNN.md`; expect `assertion map: OK`.
7. Registration freeze: `git diff --stat main -- scripts/experiments/frozen.json scripts/experiments/multiplicity_registry.json scripts/experiments/validated_methods.json tests/r6/e39/controls tests/r6/e48/stored-fact-map.json tests/fixtures/r6/manifest.json tests/r6/mgl/taxonomy/taxonomy.json` is empty, `git diff main -- docs/lab/paper/v2/deviation-log.md` changes no registration row, and `freeze --check` prints OK.
7a. Seeds: no `capture_seed` in tests/r6/e49/fixtures/manifest.json lies in 20261203..20261212.
8. Full Release ctest after the final `git merge main`.
