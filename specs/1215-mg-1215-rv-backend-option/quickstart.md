# Quickstart: MG-1215

Build `mg_qt_tests` and the test target, then:

```
ctest --preset agent-ninja-release -R "test_real_validation_cli" --timeout 900
```

Expected: dry plans name the backend (none = api); bad values and unsupported commands exit 2; a mock CLI fullsong and
aisong over the fakes write `cli-cells.jsonl` with the FR-009 fields and `mock: true`; an API-key variable refuses the
run with exit 3 and no process started.
