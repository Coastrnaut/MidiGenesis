# Contract: registrations and command lines

| CTest | command | properties (unchanged) |
|---|---|---|
| governance.r6_runner | `mg_core_tests r6_runner_harness runner --repo SRC --python PY --git GIT --midigenesis EXE --studio-core EXE` | LABELS governance, TIMEOUT 600, PASS `r6_runner: OK` |
| governance.r6_runner_method_gate | same, case `method_gate` | PASS `r6_runner_method_gate: OK` |
| governance.r6_runner_raw_p_only | case `raw_p_only` | PASS `r6_runner_raw_p_only: OK` |
| governance.r6_runner_wrong_build | case `wrong_build` | PASS `r6_runner_wrong_build: OK` |
| governance.r6_runner_bin_root | case `bin_root` | PASS `r6_runner_bin_root: OK` |
| governance.r6_claim_table_rules_frozen | case `claim_table_rules_frozen` | PASS `r6_claim_table_rules_frozen: OK` |
| governance.r6_runner_refuses_changed_hash | case `refuses_changed_hash` | PASS `r6_runner_refuses_changed_hash: OK` |
| governance.r6_runner_null_report | case `null_report` | PASS `r6_runner_null_report: OK` |
| governance.r6_test_lists_per_area | `cmake -DROOT -DWORK -DCTEST -DBUILD_DIR -DCONFIG -DOPTIONS=QT=<ON/OFF> -P tests/r6/process/test_lists_per_area.cmake` | none (exit code) |

The OK line is `<name>: OK checks=<n>` (Report), which the unchanged pass regexes match. Exit 2 on usage errors.
Registration: one `mg_r7_converted_test(PROGRAM r6_runner_harness RUNNER mg_core_tests ...)` with empty
ALLOW_INCLUDES/ALLOW_LINKS and SUBPROCESS_SCRIPTS run_experiment.py and freeze.py; one SCRIPT registration for the
test-list check.
