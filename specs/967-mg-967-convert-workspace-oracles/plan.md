# Implementation Plan: Convert the workspace oracles and checks to C++/CTest

**Branch**: `feat/mg-966-969-harness-base` (group HA) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Eight Python harnesses under tests/scripts/ become C++ programs or cmake -P scripts beside them (same stem, new
extension), registered through MG-966's `mg_r7_converted_test` in the same CMake files and guard blocks, with the same
`add_test` names and properties. Each conversion lands in one commit with its assertion map, mutation case file and
log, and property snapshots under `specs/967-mg-967-convert-workspace-oracles/evidence/`, and deletes its old harness.
The two adapter oracles (SQLite, fault) stay Python until research rules on D2 (spec FR-007).

| Old | New source | Runner / form | Registered in | Links (ALLOW_LINKS) | Subject (SUBJECT_*) |
|---|---|---|---|---|---|
| test_workspace_schema.py | tests/scripts/test_workspace_schema.cpp | mg_qt_tests program `workspace_schema_oracle` | tests/qt/CMakeLists.txt (moved from tests/governance, D1) | Qt6::Sql, Qt6::Core | include/midigenesis/workspace/*, src/workspace/*.cpp; mg_workspace_qt, mg_core |
| test_workspace_envelope.py | tests/scripts/test_workspace_envelope.cpp | mg_core_tests program `workspace_envelope_oracle` | tests/governance/CMakeLists.txt | none | include/midigenesis/workspace/*, core sha256; mg_core |
| test_reconcile_no_side_effects.py | tests/scripts/test_reconcile_no_side_effects.cpp | mg_core_tests program `reconcile_no_side_effects` | tests/governance/CMakeLists.txt | none | mg_repo_check (subprocess), src/mgl/lint.cpp (text) |
| ws_cli_check.py | tests/scripts/ws_cli_check.cpp | mg_core_tests program `ws_cli_check` | tests/workspace_cli.cmake | none | midigenesis_ws, midigenesis_ws_mcp, midigenesis (subprocesses); mg_ws_cli, mg_workspace_qt |
| timeline_readonly_check.py | tests/scripts/timeline_readonly_check.cmake | cmake -P | tests/timeline.cmake | none | timeline sources (text) |
| test_baseline_tool.py | tests/scripts/test_baseline_tool.cmake | cmake -P | tests/catalog/CMakeLists.txt | none | baseline_tool (subprocess) |
| test_workspace_sqlite_oracle.py | (D2) tests/scripts/test_workspace_sqlite_oracle.cpp | mg_qt_tests, only if D2 accepted | tests/qt/CMakeLists.txt | Qt6::Sql, Qt6::Core | mg_workspace_qt |
| test_workspace_fault_oracle.py | (D2) tests/scripts/test_workspace_fault_oracle.cpp | mg_qt_tests, only if D2 accepted | tests/qt/CMakeLists.txt | Qt6::Sql, Qt6::Core | mg_workspace_qt |

Command lines change only in the interpreter part (`${Python3_EXECUTABLE} -I x.py args` becomes `<runner> <program>
args` or `${CMAKE_COMMAND} -D... -P x.cmake`); the arguments, ENVIRONMENT, PASS_REGULAR_EXPRESSION, RUN_SERIAL and
TIMEOUT are copied. The guard `if(Python3_EXECUTABLE)` / `if(Python3_FOUND)` is replaced by the guard the new form
needs (none for cmake -P and mg_core_tests programs inside the same block; the Qt block for the schema oracle), recorded
on each map's `guard:` line.

## Technical Context

**Language/Version**: C++20, CMake >= 3.25 script mode
**Primary Dependencies**: MG-966 tests/harness (subprocess, json_canon, files/sha256, report); Qt6::Sql (QSQLITE driver)
for the schema oracle only
**Storage**: temporary work folders under the tests build folder; fixtures in tests/fixtures/workspace (byte-unchanged)
**Testing**: the eight existing CTest names; mutation driver runs; property comparison
**Target Platform**: Windows x64 (record); sources portable through tests/harness
**Project Type**: test conversion
**Performance Goals**: each test within its current TIMEOUT (unset = CTest default 1500 s; 60, 600 where set)
**Constraints**: T1 (no workspace code or core sha256 in oracles), T2 (properties equal to main at implement time),
no new ENVIRONMENT key, no Python added
**Scale/Scope**: ~1,100 lines of C++ and ~200 lines of cmake -P replacing 1,105 Python lines (D2 files excluded)

## Constitution Check

| Principle | Result |
|---|---|
| I Windows toolchain | pass |
| II Offline; mg_core untouched and Qt-free | pass |
| V Evidence-backed (maps, mutation logs, snapshots) | pass |
| VI Honest quality (OK lines only on success; D1/D2 disclosed) | pass |
| VII Privacy (no holdout, no user paths in evidence: snapshots tokenise build/source paths) | pass |
| C++/CMake tooling, Python only where unavoidable | pass (D2 files retained with reason) |

Post-design re-check: pass.

## Project Structure

```text
specs/967-mg-967-convert-workspace-oracles/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/conversions.md
└── evidence/ (created at implement: <stem>.assertion-map.md, <stem>.mutation-cases.txt, <stem>.mutation-log.txt,
    properties-main.txt, properties-branch.txt, retained.md)
tests/scripts/  (new .cpp/.cmake beside the .py, which are deleted one by one)
tests/qt/CMakeLists.txt, tests/governance/CMakeLists.txt, tests/workspace_cli.cmake, tests/timeline.cmake,
tests/catalog/CMakeLists.txt (registration edits only)
tools/repo_check/checks/no_python_tooling.cpp (pending-list lines removed with each deletion)
```

**Structure Decision**: new sources beside the old ones keep the one-to-one mapping obvious and stay inside HA's files.
Shared files touched: the five CMake files (registration lines only) and no_python_tooling.cpp (one list); coordinate
with any open group touching the same lines by merging main before each conversion.

## Ordering

- Needs MG-966 T003-T018 (helper, harness library, mutation driver). Order inside MG-967: timeline and baseline (cmake
  -P, smallest) first, then envelope, reconcile, ws CLI, schema.
- Each conversion: snapshot main -> map -> new test -> mutation run with the old harness present -> props compare ->
  one commit (new + evidence + deletion + pending-list line).
