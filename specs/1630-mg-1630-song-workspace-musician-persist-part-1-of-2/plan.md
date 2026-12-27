# Implementation Plan: A failed compose leaves no files behind

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The behaviour is on main (MG-878). This feature adds the AC's test name as a second registration of the MG-878 script
with its own work folder, and one explicit check in the script that the song database file is absent after each
refusal. No product code changes.

## Technical Context

**Language/Version**: CMake script mode (tests) | **Primary Dependencies**: midigenesis_ws | **Storage**: none |
**Testing**: CTest | **Target Platform**: Windows x64 (CI Linux, macOS) | **Constraints**: the existing test name and
its result unchanged | **Scale/Scope**: about 0.5 h

## Code read

- src/cli_ws/ws_cli.cpp:636-648 `openExistingForWrite`: a missing folder -> ws.cli.not_found, a folder without
  `kDatabaseFileName` ("workspace.sqlite", include/midigenesis/workspace_qt/project_lock.h:22) -> ws.cli.not_workspace,
  both before `openForWrite` (which takes the lock and creates the database). `cmdCompose` (:1965) parses its options,
  then calls `openExistingForWrite(dir)` (about :2040) before anything else touches the folder.
- src/cli_ws/ws_cli.cpp:850-853 create refuses a non-empty folder (by design).
- tests/cli/ws_paths/compose_empty_folder.cmake: cases missing, empty, unrelated x compose, album set; exit 3, the
  code, "nothing was created", "run create first"; the recursive listing before and after must match; create after
  the refusal must succeed except for the unrelated folder; prints "cli.r6_compose_empty_folder: OK refusals=6 ...".
- tests/cli/CMakeLists.txt:945-956 registration of cli.r6_compose_empty_folder (TIMEOUT 900, Qt PATH environment).

## Design

- compose_empty_folder.cmake: after the listing comparison add `if(EXISTS "${dir}/workspace.sqlite")
  message(FATAL_ERROR "${kind} ${cmd}: a song database was left in the folder")` (the AC's failure, named); an optional
  `-DNAME=` sets the name in the final OK line (default `cli.r6_compose_empty_folder`), so the line names the test that
  ran.
- tests/cli/CMakeLists.txt after :950: `add_test(NAME backlog.cap_0228.ac01_failed_compose_leaves_no_files COMMAND
  ${CMAKE_COMMAND} -DWS=... "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/cap0228_ac01_compose" -DNAME=backlog.cap_0228.ac01...
  -P .../compose_empty_folder.cmake)`; added to the existing `set_tests_properties(...)` list (TIMEOUT 900, environment)
  and PASS_REGULAR_EXPRESSION "backlog.cap_0228.ac01_failed_compose_leaves_no_files: OK refusals=6".

## Constitution Check

No product change; offline; compose's route is offline only (no provider, no spend); no metric rows; tests use a work
folder in the build tree. Song kinds: workspace songs (compose writes a workspace). PASS; post-design PASS.

## Project Structure

```text
tests/cli/ws_paths/compose_empty_folder.cmake
tests/cli/CMakeLists.txt
```

## Complexity Tracking

About 0.5 h; no split.
