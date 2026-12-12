# Implementation Plan: Family D slice h: workspace SQLite oracle in native form beside the Python oracles

**Branch**: `round8/mg-1083efh-famd` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Add `tests/scripts/test_workspace_sqlite_oracle_native.cpp` (program workspace_sqlite_oracle_native in mg_qt_tests,
declared through mg_r7_converted_test with ALLOW_INCLUDES Qt Core/Sql classes and ALLOW_LINKS Qt6::Core Qt6::Sql). It
starts the product fixture (workspace_sqlite_fixture) with QProcess, reads its JSON line, opens workspace.sqlite read-only
through QSQLITE and performs the 27 checks of test_workspace_sqlite_oracle.py against hand-written constants: the ten
pinned (version, sha256) migrations, the 24-table set, application id 1296520011, the seven durability keys. `--plant
schema|corrupt` edits a copy and the run must fail. Three CTest entries; the Python oracles stay registered unchanged.

## Technical Context

**Language/Version**: C++20, Qt 6 (Core, Sql); CMake presets
**Primary Dependencies**: tests/harness (Report, sha256Hex, files.h; product-free), Qt QSQLITE driver
**Storage**: the fixture's work folder under the build tree
**Testing**: governance.workspace_sqlite_oracle_native, _planted_schema, _planted_corrupt; governance.workspace_sqlite_oracle
(Python, unchanged); governance.r7_test_oracle_allowlist
**Target Platform**: Windows x64 of record (Linux/macOS build the same source)
**Constraints**: no workspace header or library linked into the oracle; src/workspace never read at run time; mg_core untouched
**Scale/Scope**: one source file (~300 lines), one CMake block

## Constitution Check

- I Native toolchains: C++/CMake, no new Python (PASS).
- II Offline core: mg_core untouched; the oracle is a Qt test program (PASS).
- V Test-first, evidence: assertion map, planted failures registered (PASS).
- VI Honest quality: the residual risk (shared SQLite build) is restated; the Python is not removed before review (PASS).

## Project Structure

```text
tests/scripts/test_workspace_sqlite_oracle_native.cpp      # new oracle
tests/qt/CMakeLists.txt                                     # mg_r7_converted_test + 3 add_test beside the Python block
specs/1083h-mg-1083h-workspace-oracles/evidence/test_workspace_sqlite_oracle.assertion-map.md
specs/1083h-mg-1083h-workspace-oracles/evidence/open-items.md
tests/governance/r8/family_d_slices.tsv                      # MG-1083h row outcome
```

**Structure Decision**: follow MG-967's test_workspace_schema.cpp layout (Report ids, MG_TEST_MAIN_ARGS).

## Complexity Tracking

None.
