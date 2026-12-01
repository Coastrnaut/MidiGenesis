# Implementation Plan: MG-323 SQLite adapter

**Branch**: `worktree-agent-a96623e3bc1ab1894` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

New library `mg_workspace_qt` (src/workspace_qt/, include/midigenesis/workspace_qt/) implementing the MG-322 storage
port with Qt Core + Qt Sql (QSQLITE, SQLite bundled with Qt 6.11.1). `SqliteWorkspaceStore::open(path, options)` opens
one thread-owned connection, sets and verifies WAL / synchronous=FULL / foreign_keys=ON, checks the engine version,
applies or verifies the embedded MG-319 migrations, and serves `read()` (deferred read transaction) and `write()`
(BEGIN IMMEDIATE) through prepared statements. A Qt test runs the service end-to-end on real files with negative
cases; a fixture executable produces a workspace that an independent Python sqlite3 oracle verifies.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core (workspace store/service/schema/blob), Qt6::Core, Qt6::Sql (QSQLITE plugin)
**Storage**: one SQLite database file per workspace (schema MG-319)
**Testing**: `test_workspace_sqlite` (QtTest), `governance.workspace_sqlite_oracle` (Python sqlite3 over a file written
by `workspace_sqlite_fixture`), `governance.workspace_access` (extended static check), CMake architecture guard
**Target Platform**: Windows x64
**Constraints**: header free of Qt includes (pimpl) so mg_core header globbing stays Qt-free; no Qt Network/Widgets;
values only via bound parameters; one transaction per connection at a time; thread affinity enforced
**Scale/Scope**: 1 header, 2 sources, 1 Qt test, 1 fixture tool, 1 Python oracle, CMake

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free core | Pass: adapter is a separate library; CMake guard asserts mg_core links no Qt and mg_workspace_qt links only mg_core, Qt6::Core, Qt6::Sql |
| III Modular / optional integrations | Pass: GUI and CLI unchanged; storage behind the MG-322 port |
| IV Bounded input | Pass: schema CHECKs, blob bound, prepared statements |
| V Test-first | Pass: red build logged first |
| VI Honest | Pass: process-kill / power-cut durability not claimed here; only settings and round trips are verified |
| VII Privacy | Pass: no credentials or paths stored; logs redact the user profile |

Post-design re-check: pass.

## Thread and transaction boundaries

- A store object is bound to the thread that called `open()`; calls from another thread return `ws.store.thread`.
- `read()`: `BEGIN` + a first read to pin the WAL snapshot; reader destruction ends it (`COMMIT`).
- `write()`: `BEGIN IMMEDIATE`; busy after the busy timeout -> `ws.store.busy`; `commit()` -> `COMMIT`, failure -> `ROLLBACK`
  and typed error; destruction without commit -> `ROLLBACK`.
- At most one open transaction per store (`ws.store.busy` otherwise).
- Pragmas are set outside any transaction at open and verified by reading them back.

## Project Structure

```text
include/midigenesis/workspace_qt/sqlite_store.h
src/workspace_qt/CMakeLists.txt, sqlite_store.cpp, sql_split.cpp (DDL statement splitter)
src/CMakeLists.txt                 (add_subdirectory + architecture guard)
tests/workspace_qt/test_workspace_sqlite.cpp
tests/tools/workspace_sqlite_fixture.cpp
tests/scripts/test_workspace_sqlite_oracle.py
tests/CMakeLists.txt
scripts/workspace_access_check.py  (adds a no-concatenated-SQL rule for the adapter)
```

## Complexity Tracking

Pimpl in the public header (avoids Qt includes in a header the core glob might list). Statement splitter needed because
QSqlQuery::exec runs one SQLite statement at a time (S472).
