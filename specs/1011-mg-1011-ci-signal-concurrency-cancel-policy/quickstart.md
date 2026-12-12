# Quickstart: MG-1011

1. Configure a slot tree (Ninja agent preset) through the build token.
2. Run `ctest --preset agent-ninja-release -R "^build\.ci_signal_policy$" --output-on-failure` (test token).
   Expected: `ci_signal_policy: OK` and the five planted cases reported as refused.
3. Negative by hand: copy `.github/workflows` to a scratch folder, set `cancel-in-progress: true` in one file and run
   `cmake -DWORK=<scratch>/w -DWORKFLOWS=<scratch> -DSELFTEST=OFF -P tests/cmake/ci_signal_policy_test.cmake`:
   expect `FAIL R1`.
4. After the paid window (lead): push the merged branch, start one manual run per workflow, push again and confirm
   the manual runs finish; confirm the run summaries show the slowest tests and queue facts.
