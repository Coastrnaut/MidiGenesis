# Quickstart: proving MG-5205

Run in a slot the lead names, never beside a gate. `D` is this folder; commands go through the usual wrappers
(cmake/msvc_env.cmake and cmake/build_token.cmake with -DPOOL=test).

1. **Only the lock differs (SC-002).** Configure the parent of the branch, save `ctest --preset agent-ninja-release --show-only=json-v1`;
   configure the branch, save it again. Compare every test's properties. Expected: the same test names; RESOURCE_LOCK gone from
   the tests of evidence/changed-tests.txt; nothing else. The parent is main at the commit merged last (cbf88a195b).
2. **Guard (FR-005).** `ctest --preset agent-ninja-release -R "^governance\.r8_serial_locks_b$"`. Expected: passed. The script itself
   plants a copied lock and must refuse it.
3. **Five runs (SC-003).** Two test tokens run other tests with `-j 8` until the third ends. The third runs
   `ctest --preset agent-ninja-release -j 8 --timeout 900 --repeat until-fail:5 --tests-from-file D/evidence/changed-tests.txt`.
   Expected: every test passes five times. A failing test gets its lock back in the registration, its name goes to the guard's
   short list and to evidence/tests.tsv with the failure as the reason.
4. **Two gates (SC-004, SC-005).** From the gate's test log: the tests at the end that run with nothing beside them, are not
   RUN_SERIAL and hold the lock. Expected: under 120 s together; no changed test failed or passed only on the rerun.
