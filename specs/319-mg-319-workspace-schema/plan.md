# Implementation Plan: MG-319 Workspace schema

**Branch**: `worktree-agent-abdf3ed4e67dba437` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Ship migration `src/workspace/schema/0001_initial.sql` (17 STRICT tables, RESTRICT foreign keys with indexes, typed
ID/hash/timestamp checks, bounded payloads), embed it into `mg_core` at build time (CMake generates a byte array),
pin it by SHA-256, and provide a Qt-free migration planner and structural DDL validator (`schema.h`). Two tests:
the core-only standalone check `core.workspace_schema_standalone` (validator on the shipped DDL and on negative DDL
fixtures, migration planning, pin) and the independent SQLite oracle `governance.workspace_schema_oracle` (Python
sqlite3 executes the DDL, seed and negative data fixtures, migration fixtures).

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX); SQL (SQLite dialect, STRICT tables, >= 3.37.0); Python 3 stdlib (oracle)
**Primary Dependencies**: mg_core only; CMake script mode for embedding; Python sqlite3 3.49.1 test-time only
**Storage**: DDL only; no database at runtime in this feature
**Testing**: standalone `workspace_schema_core_check`; Python unittest oracle registered in CTest
**Constraints**: core Qt/network/database-free; DDL bytes LF-normalised before hashing (git checkout line endings)
**Scale/Scope**: 1 SQL file, 2 fixtures (seed + negatives), negative DDL fixtures inline in the C++ test, 1 header,
1 source, 1 CMake module, 2 tests

## Constitution Check

| Principle | Status |
|---|---|
| I Native | Pass |
| II Qt-free core | Pass: validator parses text; no engine linked into mg_core |
| III Modular | Pass: adapter executes DDL later (MG-323) |
| IV Bounded input | Pass: explicit CHECK bounds on every payload column |
| V Test-first | Pass: red phase with missing header/symbols before implementation |
| VI Honest | Pass: oracle is labelled a test-time engine, not the runtime adapter |
| VII Privacy | Pass: no credential columns; opaque provider profile id only |

## Project Structure

```text
src/workspace/schema/0001_initial.sql
cmake/MidiGenesisWorkspaceSchema.cmake     # embeds *.sql as byte arrays (LF-normalised)
include/midigenesis/workspace/schema.h
src/workspace/schema.cpp
src/CMakeLists.txt                          # generated source added to mg_core
tests/core_standalone/workspace_schema_check.cpp
tests/scripts/test_workspace_schema.py
tests/fixtures/workspace/schema/v1_seed.sql, v1_negative.sql
.gitattributes                              # src/workspace/schema/*.sql -text
```

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|---|---|---|
| Build-time embedding | runtime must not read schema files from disk (installed layout, tampering) | raw string literal: MSVC 16 KiB literal limit |
