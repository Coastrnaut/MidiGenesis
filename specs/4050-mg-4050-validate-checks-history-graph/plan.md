# Implementation Plan: validate, health and the write guard report damage in the history graph

**Branch**: `fix/studio-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One helper in the command line, `historyProblems(WorkspaceService&)`, runs the full history check (verifyGraph(true)) and
turns each finding that is not a recorded remark into a `history: <code> <subject>: <detail>` problem. `validate` and
`health` add its lines to their problems; `guardIntegrity` becomes `guardFacts` (integrity state plus problems, the history
included), and a helper `guardRecheck` refuses with `ws.health.corrupt` naming the first problem, the count and the ways
out. The six write-guard call sites use `guardRecheck`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core workspace (verifyGraph, health), mg_workspace_qt SQLite store, mg_ws_cli
**Storage**: the song's SQLite workspace, read only by the checks
**Testing**: mg_qt_tests in-process command test (planted commit-record letter; byte-identical database), a survey run
over the fixtures (research.md)
**Target Platform**: Windows x64 (Linux, macOS dev)
**Project Type**: command line over the workspace core
**Performance Goals**: the check's time on the surveyed songs recorded; no new bound beyond "once per writing command"
**Constraints**: the history check and health stay as they are; no writes; the studio window's check is MG-4049. Second
reading (2026-12-23): historyProblems moves into mg_core (damage_context, Qt-free) so the `midigenesis_ws studio` host
(studio_host.cpp openStudioProject) and every writing `midigenesis_ws` command run one guard, recheckForWrite
**Scale/Scope**: src/cli_ws/ws_cli.cpp, src/cli_ws/studio_host.cpp, src/workspace/damage_context.cpp, plus tests and docs

## Constitution Check

- Qt-free core untouched (PASS). Offline, nothing contacted (PASS). No schema or MGL change (PASS).
- Stored songs replay unchanged; the survey shows healthy songs are not refused (PASS once research.md R1 is filled).
- Spec folder and user's-way tests with planted faults (PASS).

## Project Structure

```text
src/cli_ws/ws_cli.cpp                                  validate, health, guardFacts, guardRecheck, recheckForWrite, 6 call sites
src/cli_ws/studio_host.cpp                             openStudioProject: recheckForWrite once at the opening for writes
src/workspace/damage_context.cpp                       historyProblems (shared, Qt-free)
tests/cli/ws_provider/test_mg4050_history_damage.cpp   validate, health, command refused, read-only still works, clean song,
                                                       a `studio` write refused (fr003_studio_command)
docs/cli/README.md                                     validate and health rows name the history check
```

## Complexity Tracking

None.
