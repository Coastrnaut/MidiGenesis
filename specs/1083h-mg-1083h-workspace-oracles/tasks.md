# Tasks: Family D slice h (native SQLite workspace oracle beside the Python oracles)

**Input**: specs/1083h-mg-1083h-workspace-oracles/ (spec.md, plan.md, research.md, data-model.md, contracts/oracle-cli.md)

## Phase 1: Setup

- [X] T001 Write the assertion map (one row per `check(` of tests/scripts/test_workspace_sqlite_oracle.py, id WSO-<old line>, kind exact | pinned-constant) in specs/1083h-mg-1083h-workspace-oracles/evidence/test_workspace_sqlite_oracle.assertion-map.md

## Phase 2: User Story 1 - Native SQLite oracle (P1)

- [X] T002 [US1] Implement tests/scripts/test_workspace_sqlite_oracle_native.cpp: QProcess fixture run, JSON line via QJsonDocument, read-only QSQLITE open, every WSO check with hand-written constants (ten pinned migrations "version (1..10), sha256 (64 hex)", 24 tables, application id 1296520011, seven durability keys), OK line through mgh::Report
- [X] T003 [US1] Add `--plant schema|corrupt` (copy workspace.sqlite after a checkpoint on the copy; schema: change the highest schema_migrations sha256; corrupt: 64 bytes 0xFF at offset 4096) in the same file
- [X] T004 [US1] Register in tests/qt/CMakeLists.txt beside the Python block: mg_r7_converted_test(NAME governance.workspace_sqlite_oracle_native PROGRAM workspace_sqlite_oracle_native RUNNER mg_qt_tests ... ALLOW_LINKS Qt6::Core Qt6::Sql OLD_HARNESS tests/scripts/test_workspace_sqlite_oracle.py) and three add_test entries (native, _planted_schema, _planted_corrupt)

## Phase 3: User Story 2 - Python oracles stay; open items (P1)

- [X] T005 [US2] Write specs/1083h-mg-1083h-workspace-oracles/evidence/open-items.md (research review before test_workspace_sqlite_oracle.py goes; fault oracle stays Python under D2 (c)) and record the outcome in the MG-1083h row of tests/governance/r8/family_d_slices.tsv

## Phase 4: Polish

- [X] T006 Build mg_qt_tests through the build token; run governance.workspace_sqlite_oracle(_native*), governance.workspace_fault_oracle, governance.r7_test_oracle_allowlist and governance.r8_python_census through the test token; record a mutation log (dev pass, both plants fail, Python passes on the same build) in specs/1083h-mg-1083h-workspace-oracles/evidence/mutation-log.txt
- [X] T007 Run `^(governance|docs)\.` targeted tests and the touched area (tests/qt workspace tests `workspace`) through the test token; note results in quickstart.md

## Phase 5: Research positions a6 (2026-12-10)

- [X] T008 Record research's a6 positions (draft section 4, research/paper c2b002b01) in specs/1083h-mg-1083h-workspace-oracles/evidence/open-items.md: the native SQLite oracle retires the Python only after three conditions (status: none holds on this branch, so nothing is retired); the fault oracle is redesigned as a native judge under a new id (brief to the lead), not a Python exception

## Dependencies

T001 → T002 → T003 → T004 → T006 → T007; T005 independent.

## Implementation strategy

MVP = US1 (the native oracle with its plants); US2 is records only.
