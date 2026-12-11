# Contract: r7_repro_harness

    mg_core_tests r7_repro_harness --case reproduce|tracks|release --mg-evidence EXE --midigenesis EXE
        --studio-core EXE --python EXE --source DIR

- Output: one `FAIL <id>: <detail>` line per failed check; last line `<name>: OK (<n> checks)` or
  `<name>: FAILED (<k> of <n> checks)` with name r7_reproduce, r7_reproduce_tracks or r7_release; exit 0 only on OK.
- Environment: MG_R7_ORACLE_RUNNER (optional) selects the oracle export, as before.
- CTest: names, LABELS evidence, TIMEOUT 900, ENVIRONMENT QT_QPA_PLATFORM=offscreen, PASS_REGULAR_EXPRESSION
  `<name>: OK`, FAIL_REGULAR_EXPRESSION `FAIL ` unchanged.
