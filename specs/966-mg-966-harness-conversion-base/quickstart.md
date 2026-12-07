# Quickstart and conversion guide (groups HA-HE)

## Validate MG-966
1. Configure and build Release through the build token (CLAUDE.md slot rules).
2. `ctest --preset agent-ninja-release -R "^(governance\.r7_test_oracle_allowlist|governance\.r7_tests_no_holdout_names|governance\.r7_harness_mutation_driver|core\.r7_harness_helpers)$"`
   - expect four passes; each log shows its planted cases detected.

## Convert one harness (MG-967..MG-982)
1. `git merge main`; take the property snapshot of main's tests you convert:
   `cmake -DMODE=props-snapshot -DBUILD_DIR=<build> -DREGEX=<names> -DOUT=specs/<f>/evidence/properties-main.txt -P tests/harness/mutation_driver.cmake`.
2. Count the old assertion sites and write `evidence/<stem>.assertion-map.md` (contracts/assertion-map.md).
3. Write the C++ test (or cmake -P script) with `mgh::Report`; each check carries its map id; expected values come only
   from hand-written constants, sha256-pinned fixtures or an independent reference outside the product; never a round
   trip through the code under test. A retained Python script stays a subprocess (T4).
4. Register it with `mg_r7_converted_test(...)` and keep the same `add_test` name, labels, RUN_SERIAL, timeout,
   working directory, skip condition and pass condition (now pointing at the new command).
5. Write `evidence/<stem>.mutation-cases.txt`: one baseline case, every planted case of the old harness, one inverted
   condition per assertion group (planted input or test-only stand-in subject only). Run `-DMODE=run` while the old
   harness still exists; commit the log.
6. `-DMODE=map-lint`, then snapshot the branch and `-DMODE=props-compare`; commit both snapshots.
7. In the same commit as the replacement and its evidence, delete the old Python harness and drop its line from the
   pending list in tools/repo_check/checks/no_python_tooling.cpp. In the same commit update
   tests/r6/end_user_paths/honesty-reasons.json (`governance.r6_test_honesty`): remove the old program key (for example
   from `python-checks`; a key that matches no test is a defect), and give a new cmake -P script with a pass pattern its
   key (the script file name, lower case) in `cmake-scripts`; a C++ program on a runner falls under `test-runners`.
8. Inputs D, S and P only; never registered mode, out/r6-holdout or its backup.
