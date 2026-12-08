# MG-967 retained Python oracles (D2)

Research ruled on D2 before this feature's gate (equivalence checklist section 6.1): accepted with conditions. T1 means
independence from the product code under test, not from third-party libraries; the SQLite and fault oracles may move to
the Qt runner through Qt's SQLite driver only if all four hold: (a) the allow-list is the SQLite/Qt Sql target plus test
support only (no workspace service target or header, no product schema, migration or SQL-string code); (b) the expected
schema (tables, columns, types, indexes, user_version) and the fault outcomes are hand-written constants or
sha256-pinned fixtures, never product DDL; (c) faults are injected at byte level (truncation, flips at pinned offsets,
journal/WAL removal), never through product calls, and SQLite only reads back; (d) one planted schema mismatch and one
planted corruption make the converted oracle fail, both in the T2 mutation log. If any condition is unmet, that oracle
stays Python. Decision owner: research (ruling above); the lead applied it per file.

| file | CTest | condition not met as the oracle is built | outcome |
|---|---|---|---|
| tests/scripts/test_workspace_sqlite_oracle.py | governance.workspace_sqlite_oracle | (b): the expected migration list (versions, sha256 per file, user_version = highest) is derived from the product DDL files in src/workspace/schema at run time, not hand-written or pinned | stays Python (T1 exception) |
| tests/scripts/test_workspace_fault_oracle.py | governance.workspace_fault_oracle | (c): the faults are injected through the product's own test-only statement hook by workspace_fault_fixture (a product call), not at byte level | stays Python (T1 exception) |

Both keep their CTest names, registrations and pass lines unchanged (tests/qt/CMakeLists.txt) and stay on the pending
list of tools/repo_check/checks/no_python_tooling.cpp. Converting either needs a redesign (pinned migration constants;
byte-level fault injection on copies of a written workspace) that changes what the oracle checks, so it is not an
equivalent conversion; it goes to a new id if wanted (cycle-time rule 8), never a reopen of MG-967.

Residual risk (named per the ruling): had they been converted, a defect of the SQLite build shared by the writer (the
adapter, through Qt's driver) and the reader (the converted oracle) could hide in both the write and the read path.
Keeping them on Python's own sqlite3 build avoids that risk for these two oracles. The converted schema oracle (D1)
carries it in a weaker form: it executes the DDL on Qt's SQLite build, which is also the build the product runs the
same DDL on; its expectations are hand-written constants, so a defect would have to accept a violating row in both.
