# Contract: mg_qt_tests workspace_sqlite_oracle_native

    mg_qt_tests workspace_sqlite_oracle_native <fixture-exe> <work-dir> [--program NAME] [--plant schema|corrupt]

Prints `FAIL <id>: <message>` lines, then `workspace_sqlite_oracle_native: OK checks=<n>` (exit 0) or
`workspace_sqlite_oracle_native: FAILED <f> of <n> checks` (exit 1).
CTest: governance.workspace_sqlite_oracle_native (pass on the OK line), governance.workspace_sqlite_oracle_native_planted_schema
and _planted_corrupt (pass on the FAILED line and, for schema, `FAIL WSO-080` (the recorded schema_migrations rows differ from the pins)).
