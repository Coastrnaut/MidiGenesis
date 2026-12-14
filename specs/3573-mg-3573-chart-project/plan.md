# Implementation Plan: Studio project from an MG Chart

**Branch**: `feat/mg-3570-3574-chart-parity` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free workspace module `chart_project` builds a chart version (MG-3571 score + source text metadata + per-note
provenance), edits one placement in the text (option or private copy) with exact byte preservation, commits through
`WorkspaceService::commit`, and supplies `checkAiChartNotes`, which `WorkspaceService` calls in its commit checks (one
call after the declared-scope check) to refuse engine changes of AI-written notes with `ws.service.ai_notes_protected`.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (workspace service and envelope, mgl/chart.h)
**Storage**: the existing workspace store (memory store in the test; the persistent store in the studio)
**Testing**: `core.chart_project` (mg_core_tests chart_project_check), written and compiled, not run (BUILD-1000)
**Target Platform**: Windows x64 primary; Linux, macOS development
**Project Type**: library
**Constraints**: Qt-free; offline; no second store; no change to songs without chart metadata
**Scale/Scope**: songs of up to a few thousand notes

## Constitution Check

- Qt-free core: new code in src/workspace and include/midigenesis/workspace. PASS
- Single durable song workspace (Round 3 rules): versions go through WorkspaceService::commit/restore only. PASS
- Locks and transactional changes: the chart edit is a normal commit, so lock, stale and scope checks apply. PASS
- AI notes rule (owner 13 Dec 23:30): refusal in the service's own commit checks, so every path is covered. PASS
- Offline: no provider. PASS

## Project Structure

```text
include/midigenesis/workspace/chart_project.h
src/workspace/chart_project.cpp          # chartEnvelope, importChart, setPlacementOption, copyPatternForPlacement,
                                         # commitChartEdit, chartSourceOf, checkAiChartNotes
src/workspace/service.cpp                # one call to checkAiChartNotes in the commit checks
tests/mgl/chart_project_check.cpp        # core.chart_project (in the chart test folder beside 3570..3572)
tests/mgl/CMakeLists.txt
```

Allowed callers (FR-009, clarification 1): kind approval (person), merge (person), undo/redo/restore, a person's
chart edit (proposed has chart provenance and a different `mgchart.source_sha256`), an interactive person's manual or
lock edit. Refused: agent patch, MGL compile, constraints changes that alter notes, any agent/system caller, any
non-interactive caller outside the chart edit.

## Complexity Tracking

None.
