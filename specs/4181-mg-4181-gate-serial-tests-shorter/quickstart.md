# Quickstart: the proof runs

For the slot the lead names. Needs a Release build of this branch (`agent-ninja-release`) after a fresh configure, because
builds do not re-run CMake. All runs go through the test pool.

1. Settings: list the tests and check that the 15 changed tests no longer have RUN_SERIAL, that core.experiment_receipts keeps
   the lock `experiment_review_scratch`, and that the other 55 are unchanged.

   ```text
   ctest --preset agent-ninja-release --show-only=json-v1
   ```

2. Proof: the changed tests and their neighbours in one call, 24 places, five times each, reruns off.

   ```text
   cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 24 --repeat until-fail:5 --timeout 1800 -R "^(core\.experiment_|evidence\.|test_crash_|test_fault_|test_workspace_|backlog\.r8_17[23]\.|backlog\.cap_0392\.)" -E "^core\.experiment_(coverage|arm|runner_fixes|scaffold)$" -LE "tier_extended|full|history"
   ```

   Expected: every one of the 15 passes five times. A failure of one puts it back to serial, with the failure as its reason.
   The four tests left out share the lock of core.experiment_receipts, so they can never run beside it.
   `--timeout` is only the default for tests without their own limit.

3. Record start, end, what else ran and the results in [evidence/proof.md](evidence/proof.md).

4. After the next two gates, in amendments/001.md (this folder is not edited after its gate): write the serial part and the changed tests' times (SC-004) and any rerun of a changed test (SC-005).
