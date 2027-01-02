# Implementation Plan: Every row of the capability map names its workspace

**Branch**: `feat/specs-done-0101` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. The work was done under MG-309 and MG-844 and is on main (89f1c1d619). This plan names the code and the
tests.

## Technical Context

**Language/Version**: C++20 (`mg_repo_check`)

**Where it is**:

| Part | Place |
|---|---|
| The map | `tools/repo_check/data/ux/capability-map.md` |
| The six allowed names and the comparison | `kWorkspaceValues` in `tools/repo_check/checks/ux_capability.cpp` |
| The planted row | case `bad_workspace` in the same file |
| Registration | `tests/repo_check/batches/r6-268.cmake` |

**Testing**: `ux.capability_map` (the map as it is) and `ux.capability_map_negative` (the self-test with planted rows).

**Constraints**: offline; reads files of the repository only.

## Constitution Check

No product, test or build file changes, so no principle is touched. Specs have one home: this folder links to the specs of
MG-309 and MG-844 and copies nothing from them. Passes before and after design.

## Project Structure

Only this folder: spec, plan, research, quickstart, tasks and checklists. No data model (the map's columns are MG-309's) and no
contract of its own.

## Complexity Tracking

None.
