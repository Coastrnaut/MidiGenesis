# Tasks: Every row of the capability map names its workspace

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)

Nothing is left to build: no setup and no foundation tasks. The code came with MG-309 and MG-844. The boxes stay open until an
independent reader confirms them in a written report.

## Phase 1: User Story 1 - No control without a place (P1)

**Goal**: a row without one of the six workspaces makes the check fail.

**Independent test**: the two tests of [quickstart.md](quickstart.md).

- [x] T001 [US1] Code: only the six names are allowed, for every row, and the message names row and value (FR-001, FR-002), `kWorkspaceValues` in `tools/repo_check/checks/ux_capability.cpp`
- [x] T002 [US1] Test: `ux.capability_map` checks the map as it is (FR-001, SC-001), `tools/repo_check/data/ux/capability-map.md`; Passed in gate 42
- [x] T003 [US1] Test: `ux.capability_map_negative` plants "Mixer" as a workspace and wants the error (FR-003, SC-002), case `bad_workspace` in `tools/repo_check/checks/ux_capability.cpp`; Passed in gate 42
- [x] T004 [US1] Reading: an empty cell and "not placed" go through the same comparison and fail (FR-002; no planted rows of their own, decision 494), `tools/repo_check/checks/ux_capability.cpp`

## Dependencies

None; the four can be read in any order. Log: `.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
