# Contract: tests/harness/mutation_driver.cmake

`cmake -DMODE=<mode> ... -P tests/harness/mutation_driver.cmake`

| Mode | Inputs | Output / exit |
|---|---|---|
| run | CASES, LOG, tokens PYTHON CORE_TESTS QT_TESTS STUDIO_TESTS SRC BIN WORK, optional TIMEOUT (default 600) | one log line per case; `mutation run: OK cases=<n>` and exit 0 only if every baseline has old=new=pass and every mutation old=new=fail |
| map-lint | MAP, NEW_SOURCE | `assertion map: OK rows=<n> declared=<m>` or one `ERROR` per defect, exit 1 |
| props-snapshot | BUILD_DIR, REGEX, OUT | snapshot file per data-model.md |
| props-compare | BEFORE, AFTER, optional ADDED (names allowed only in AFTER) | `properties: OK tests=<n>` or one `DIFF <test> <property>` / `MISSING <test>` per defect, exit 1 |

The driver never writes outside WORK/LOG/OUT and never edits tracked files.

Implemented details (T023): `run` also accepts the token @CMAKE@ (the running cmake) and replaces tokens inside each
argument after splitting, so token values with spaces stay one argument; `<BAR>`, `<LB>`, `<RB>`, `<SEMI>` escape `|`,
`[`, `]`, `;` in a case line. `map-lint` takes an optional `CASES` file and then requires one `<group>-inv-<n>`
mutation case per assertion group of the map; row old lines may be written `N.k` for the k-th site on one line.
`props-snapshot` takes `CONFIG` (default Release), redacts absolute paths inside ENVIRONMENT values to `@BIN@`/`@SRC@`
(and other absolute paths to `KEY=<abs-path>`) and writes a `(name)` line per test; `props-compare` also reports
`EXTRA <test>` lines.

Test-only helpers for mutation cases (never run by a CTest of the product): tests/harness/mutate_copy.cmake (a copy of
one script with one literal replacement, run in place of the original; `FILE FROM TO OUT KIND=python|cmake [PYTHON]
[ARGS]`) and the executable mg_tool_standin (tests/harness/standin/tool_standin.cpp; MG_STANDIN_MODE `exit=<n>`,
`touch-ledger`, `tag=<name>`, `copy=<dir>`, `proxy=<exe>` with MG_STANDIN_MATCH / MATCH_EXIT / MATCH_OUT, and
MG_STANDIN_PRINT), which a case points at a product-tool variable or path.
