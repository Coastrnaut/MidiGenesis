---

description: "Task list for MG-1285"
---

# Tasks: The gate runs the pinned commit's own gate script

**Input**: Design documents from `/specs/1285-mg-1285-gate-runs-pinned-commit-gate-cmake/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/gate-script.md

**Tests**: asked for by the acceptance; each has a planted fault.

**Format**: `[ID] [P?] [Story] Description`. [P] = other files, no open dependency.

## Phase 1: Setup

- [x] T001 Register `governance.gate_pinned_script` in `tests/governance/CMakeLists.txt`

## Phase 2: Foundational

- [x] T002 Move the worktree pinning of `_gate_prepare` in `cmake/gate.cmake` into its own macro that runs before the step
  names are judged, with unchanged messages (FR-002)

## Phase 3: User Story 1 - The candidate's own steps are run (P1)

**Goal**: steps, defaults and filters are those of the pinned commit.

**Independent Test**: the marker-step cases of `governance.gate_pinned_script`

- [x] T003 [US1] Write the planted candidate cases in `tests/governance/gate_pinned_script_test.cmake`: marker step, default
  list, hash equal to the committed file, exit code, workflow actions, resume, old commit (US1, FR-005, FR-007)
- [x] T004 [US1] Hand over in the run, prepare and step actions of `cmake/gate.cmake`; refuse an old commit (FR-001, FR-005, FR-007)
- [x] T005 [US1] Write `gate_script_sha256` ("64 lower-case hexadecimal digits", CRLF read as LF) into the `build` block in
  `cmake/gate.cmake` (FR-006)

## Phase 4: User Story 2 - The hand-over happens once (P1)

**Goal**: no loop, and no way around the pinned script.

**Independent Test**: the guard cases of `governance.gate_pinned_script`

- [x] T006 [US2] Add the guard cases to `tests/governance/gate_pinned_script_test.cmake`: one hand-over line, none with the
  guard, refusal of the guard on another script (FR-003, FR-004)
- [x] T007 [US2] Add the option `GATE_SCRIPT_PINNED` and the equality check to `cmake/gate.cmake` (FR-003, FR-004)

## Phase 5: User Story 3 - A manifest without the script hash is refused (P2)

**Goal**: the evidence check notices a missing hash.

**Independent Test**: the new cases of `mg_repo_check gate-evidence selftest`

- [x] T008 [US3] Add the rule and its planted cases (missing and new, missing and old, malformed) in
  `tools/repo_check/checks/gate_evidence.cpp` (FR-008)

## Phase 6: Polish

- [x] T009 Describe the hand-over in `docs/guides/build.md` and in the header of `cmake/gate.cmake`
- [x] T010 Run the existing gate tests and the new ones; plant the three faults of SC-003; record the results in `analysis.md`

## Dependencies

T002 before T004. T004 before T006 and T007. T008 is independent of T002 to T007.

## Parallel example

T008 is in other files than T004 to T007.

## Implementation strategy

US1 with US2 is the smallest safe step; US3 then keeps it in force.
