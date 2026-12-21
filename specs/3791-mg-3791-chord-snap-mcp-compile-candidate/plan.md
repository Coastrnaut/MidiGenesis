# Implementation Plan: Compile a chord-following lead as a candidate and gate it over the tool server

**Branch**: `feat/g-engines-5` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

One test drives the real tool server through the journey for every motif and phrase engine: open a session, compile with
`chord_snap`, gate the candidate. It also makes the refusals. No product code changes unless the test finds a fault.

## Technical Context

**Language/Version**: C++20, no Qt

**Primary Dependencies**: none new

**Storage**: none; candidates live in a temporary session

**Testing**: CTest `mcp.chord_snap_candidate_gate` (new); `core.mcp_authoring_standalone` and `core.chord_aware_engines` stay as they are

**Target Platform**: Windows x64 first; Linux and macOS as they are

**Project Type**: tool server

**Performance Goals**: the test ends below 60 s

**Constraints**: tool names, schemas and texts do not change

**Scale/Scope**: one test program

## Constitution Check

| Rule | Result |
|---|---|
| Qt-free core | Pass: core and tool server only |
| Offline | Pass: the server runs in the test's own process; no provider |
| Permission before writing | Pass: proven with and without the permission |
| No paths in tools | Pass: no argument of the journey names a path; the project folder stays empty |
| Old output unchanged | Pass: no product code changes |

Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

`spec.md`, `plan.md`, `research.md`, `data-model.md`, `quickstart.md`, `contracts/journey.md`, `checklists/`, `tasks.md`

### Source Code (repository root)

```text
tests/core_standalone/mcp_chord_snap_gate_check.cpp   the journey and the refusals
tests/workspace_bridges.cmake                         registration, beside core.mcp_authoring_standalone
```

**Structure Decision**: a test program of its own, since the journey runs over all engines.

## Complexity Tracking

None.
