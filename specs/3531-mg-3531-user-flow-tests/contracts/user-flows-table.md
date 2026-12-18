# Contract: the flow table and its check

`cmake -DSRC=<repo> -DBUILD=<build> -DCTEST=<ctest> [-DCONFIG=<cfg>] -DWORK=<dir> -P tests/docs/user_flows/user_flows.cmake`

- Reads `tests/docs/user_flows/user-flows.tsv` (rules in data-model.md) and the registered test names from `ctest -N`.
- Refusals (each a line `USER_FLOWS <reason>` and a non-zero exit): wrong field count, bad id, repeated id, missing audit
  id, unknown state, covered without a test, empty note, unregistered test.
- Then checks six planted copies (bad field count, repeated id, missing id, unknown state, covered without a test,
  unregistered test); each must be refused.
- Success: one line `user flows: 19 rows (covered C, open O); 6 planted copies refused: OK` and exit 0.

CTest: `docs.user_flows`, label docs, judged by its exit code.

# Contract: studio.startup_workspace

`cmake -DSTUDIO=<midigenesis_studio> -DWS=<midigenesis_ws> -DWORK=<dir> -P tests/qt/studio_startup_workspace.cmake`

1. `midigenesis_ws create <WORK>/song --title "Flow W7-60"` exits 0.
2. `midigenesis_studio --smoke-window --workspace <WORK>/song` exits 0 and prints `main window shown: yes`.
3. `<WORK>/song/workspace.lock` reads `"state": "released"`.
4. `midigenesis_ws compose <WORK>/song --seed 1 --rounds 0` exits 0.
5. Planted: a copy of the description with the state set to held must be refused by step 3's check.
6. Prints `studio_startup_workspace: OK`; any failure ends with FATAL_ERROR.

# Contract: core.propose_change_fuzz

`mg_core_tests propose_change_fuzz_check [planted]` prints `propose_change_fuzz_check: OK (512 cases, ...)` or, planted,
`propose_change_fuzz_check: planted fault caught` and exits 0 only then.
