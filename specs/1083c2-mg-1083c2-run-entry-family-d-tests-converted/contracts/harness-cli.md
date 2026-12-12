# Contract: r7_run_harness

```
mg_core_tests r7_run_harness --case run_entry|run_rendering|runner_context
    --mg-evidence EXE --dev-bin DIR [--standin EXE] --repo DIR --python EXE --git EXE
```
- Environment: MG_R7_ORACLE_RUNNER (export root); missing -> exit 1 naming it.
- Output: `FAIL <id>: <message>` per failed check; last line `r7_run_entry: OK (<n> checks)` or
  `r7_run_entry: FAILED (<k> of <n> checks)`; rendering prints `r7_run_rendering: OK|FAIL (...)`, context
  `r7_runner_context: OK|FAILED (...)` (old pass and fail lines).
- Exit: 0 when every check held, 1 otherwise.
- run_entry needs --standin (mg_evidence_standin_cli).
