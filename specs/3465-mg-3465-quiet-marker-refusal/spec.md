# Feature Specification: The quiet marker stops gates, builds and tests

**Feature Branch**: `feat/mg-3434-3465-tooling`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3465 (lesson of 2026-12-12: a gate overlapped a quiet window). Ledger acceptance: AC-1 with the marker present, the build token wrapper (build and test pool) and the gate refuse to start, print the marker's text and path, and start no program; AC-2 without the marker nothing changes; AC-3 a run that has already started is not stopped.

## Background

The quiet marker is the file `QUIET` in the shared build-token folder (`.claude/worktrees/build-tokens/QUIET`). It tells everyone on the machine that a timing run needs the machine alone: no gate, build or test run may start. The build token wrapper (`cmake/build_token.cmake`) already holds this for every pool: no new command starts while the marker exists, the message names the file, its first line and since when, and running commands go on (governance.build_token, cases 31-34). The gate runner (`cmake/gate.cmake`) takes no token and does not look at the marker, so on 2026-12-12 a gate started inside a quiet window.

## Clarifications

### Session 2026-12-18

Autonomous run: recommended defaults taken and recorded.

- Q: Should the gate wait for the quiet window to end, like the token wrapper's wait mode, or refuse at once? → A: Refuse at once with a non-zero exit. The gate never waits, and a scheduled gate is simply started again later.
- Q: Which gate actions count as starting? → A: run and prepare start a gate and are refused. step continues a workflow that has already started and is not refused. The dry commands action starts no program and is not refused.
- Q: Should the build token wrapper change? → A: No. It already refuses every pool and names the file and its first line, so it stays as it is and its tests are only re-run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A gate does not start in a quiet window (Priority: P1)

Whoever runs a timing window needs a gate started during it to refuse before doing anything.

**Independent Test**: start a gate run with the marker present in its token folder.

**Acceptance Scenarios**:

1. **Given** the marker exists with a first line "timing E06, research", **When** a gate run (or a workflow's prepare action) starts, **Then** it exits non-zero, and the message names the marker's path and its first line.
2. **Given** the same refusal, **When** it happens, **Then** no run folder, no gate.owner record and no step exists afterwards, and the gate lock was not taken.

---

### User Story 2 - Nothing changes without the marker (Priority: P1)

**Acceptance Scenarios**:

1. **Given** no marker, **When** the same gate run starts, **Then** it runs its steps and passes as before.
2. **Given** the build token wrapper, **When** the marker exists or not, **Then** its behaviour is unchanged (it already refuses to start any pool while the marker exists).

---

### User Story 3 - A started run is not stopped (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a workflow gate whose prepare action ran before the marker appeared, **When** its next step action starts while the marker exists, **Then** the step is not refused.
2. **Given** builds or tests already running under a token, **When** the marker appears, **Then** they continue (existing wrapper behaviour).

### Edge Cases

- A gate run with the token folder switched off (`GATE_TOKEN_DIR=OFF`) has no token folder, so there is no marker to read; it is not refused (the same rule as the gate lock).
- An empty marker file still refuses; the message then shows the path only.
- The marker may be deleted between the check and the start; the gate then simply starts.
- Resuming a gate run is a new start and is refused while the marker exists.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gate MUST refuse a run or prepare action while `<token folder>/QUIET` exists, exiting non-zero with a message that names the marker's path and its first line.
- **FR-002**: The refusal MUST happen before the gate lock is taken and before any run folder, gate.owner record, step or program starts.
- **FR-003**: The gate MUST NOT refuse a step action (it continues a started workflow) or the dry commands action (it starts no program), and MUST NOT change any behaviour when the marker does not exist.
- **FR-004**: The gate MUST read the marker from the same token folder it uses for the gate lock (GATE_TOKEN_DIR, else MG_BUILD_TOKEN_DIR, else the shared folder beside the main checkout), and skip it when that folder is switched off.
- **FR-005**: The build token wrapper's existing quiet behaviour (all pools, message with path and first line, running commands continue) MUST stay unchanged and keep passing its tests.
- **FR-006**: A test MUST check FR-001..FR-003 on a private copy of the gate in a temporary repository with a private token folder, so it never touches the shared token folder.

### Key Entities

- **Quiet marker**: the file `QUIET` in the token folder; its first line may say who and why.
- **Token folder**: the shared `.claude/worktrees/build-tokens` folder (or the one given).

## Success Criteria *(mandatory)*

- **SC-001**: With the marker present, 100% of gate run and prepare starts refuse, and 0 run folders or gate.owner records are written.
- **SC-002**: Without the marker, the same gate run passes as before.
- **SC-003**: A step action of a started workflow is not refused.
- **SC-004**: The wrapper's quiet tests (cases 31-34) still pass.

## Assumptions

- "Refuse" for the gate means exit at once with the message; the gate never waits (it never waits for the lock either).
- The wrapper already meets AC-1 for the build and test pools; this feature adds the gate and keeps the wrapper unchanged.
- Workflow step actions count as a run that has already started (AC-3).
