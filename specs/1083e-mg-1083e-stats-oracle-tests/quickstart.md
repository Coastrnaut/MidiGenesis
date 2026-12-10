# Quickstart: MG-1083e

From the slot root, through the build token:
1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 --target mg_repo_check & call exit %^errorlevel%"`
2. Test: the same wrapper with `-DPOOL=test` and `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^^governance\.r8_(stats_oracle_coverage|python_census)"`.
Expected: `stats oracle coverage: OK (... every method covered: no)`, the self-test OK line, python census OK.

## Results (2026-12-10, T008)

- `^(governance|docs)\.` on the slot (404 tests): 396 passed, 2 skipped (corpus), 6 failed. Known and not fixed here:
  r6_evidence_build_record, r8_dispositions, r8_spec_readers, r8_loc_census. governance.reconcile_no_side_effects failed
  under -j 8 load and passed alone (2.17 s). governance.r6_repo_check_batch_parity failed because the two new
  stats-oracle-coverage tests had no parity record; fixed by tests/repo_check/parity/r8-mg1083e.json, after which
  batch parity and both coverage tests pass (3/3).
