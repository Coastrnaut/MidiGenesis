# Contract: r7_pipeline_harness

```text
mg_core_tests r7_pipeline_harness --case cleanroom|run_all --mg-evidence EXE --midigenesis EXE --studio-core EXE
    --python EXE --source DIR
```
- Environment: MG_R7_ORACLE_RUNNER (optional; else oracle_evidence.py's cached archive), QT_QPA_PLATFORM=offscreen.
- Exit 0 and last line `r7_cleanroom: OK (<n> checks)` / `r7_run_all: OK (<n> checks)`.
- Otherwise `FAIL <id>: <message>` lines and `<name>: FAILED (<k> of <n> checks)`, exit 1.
