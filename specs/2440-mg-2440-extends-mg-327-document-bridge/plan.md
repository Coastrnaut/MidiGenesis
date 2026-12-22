# Implementation Plan: MG-2440 stale gesture reapply and discarded redo (extends MG-327)

**Branch**: `feat/r7-g113-build` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free core unit beside the document bridge: `interveningChange` lists the versions committed on a branch since a
gesture's base (newest-first history walk, reversed), and `reapplyGesture` carries the person's change from the base to
the edited song onto the current head with the existing three-way merge (MG-384) and stores it through the bridge's own
edit path. Two CTest checks in `mg_core_tests` cover AC-1 and AC-2, each with a planted fault.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, AppleClang)
**Primary Dependencies**: mg_core only (workspace service, document bridge, selective merge)
**Storage**: the workspace store through WorkspaceService (no schema change)
**Testing**: CTest; `mg_core_tests` standalone check program (tests/core_standalone)
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: library (mg_core)
**Performance Goals**: one history read (at most 1000 versions) and one merge per call
**Constraints**: no Qt, no network; no existing document-bridge file changes; no stored-data or golden change
**Scale/Scope**: two functions, one header, one source, one test file, two tests

## Constitution Check

- Qt-free core: the new unit links only mg_core (pass).
- Song Workspace Service is the single writer: reapply commits only through `DocumentBridge::edit` (pass).
- Locks, stale refusal and transactional commit kept: the bridge and service checks run unchanged; a clash stores nothing (pass).
- No silent behaviour change: the stale refusal stays; reapply only on request (pass).
- Every feature has its spec folder and tests (pass).

## Project Structure

```text
include/midigenesis/workspace/stale_reapply.h   (new)
src/workspace/stale_reapply.cpp                 (new, picked up by the src glob)
tests/core_standalone/gesture_reapply_check.cpp    (new)
tests/workspace_bridges.cmake                    (two test registrations)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  (only if the gate's core filter drops them)
```

**Structure Decision**: new files only, plus registrations in the existing bridge test list.

## Complexity Tracking

None.
