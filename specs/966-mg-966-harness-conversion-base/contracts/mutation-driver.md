# Contract: tests/harness/mutation_driver.cmake

`cmake -DMODE=<mode> ... -P tests/harness/mutation_driver.cmake`

| Mode | Inputs | Output / exit |
|---|---|---|
| run | CASES, LOG, tokens PYTHON CORE_TESTS QT_TESTS STUDIO_TESTS SRC BIN WORK, optional TIMEOUT (default 600) | one log line per case; `mutation run: OK cases=<n>` and exit 0 only if every baseline has old=new=pass and every mutation old=new=fail |
| map-lint | MAP, NEW_SOURCE | `assertion map: OK rows=<n> declared=<m>` or one `ERROR` per defect, exit 1 |
| props-snapshot | BUILD_DIR, REGEX, OUT | snapshot file per data-model.md |
| props-compare | BEFORE, AFTER, optional ADDED (names allowed only in AFTER) | `properties: OK tests=<n>` or one `DIFF <test> <property>` / `MISSING <test>` per defect, exit 1 |

The driver never writes outside WORK/LOG/OUT and never edits tracked files.
