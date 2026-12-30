# Feature Specification: Every attempt failed ends with the exit code of a refused plan

**Feature Branch**: `feat/g17-small-faults` (ledger id MG-5330, spec folder `specs/5330-mg-5330-attempts-failed-exit-code`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5330; audit of MG-1406 (`audit-700/commands-faults.md`, `closeout/reads-audit-commands.md` section 4).

## Background (facts at 99bcdd641e)

`studio song create --attempts N` makes the song of a plan N times and keeps the best. When no attempt gives a song, the contract of MG-1406
asks for "exit code of a refused plan", which is 5. The error code `studio.song.attempts_failed` has no row in the program's table of exit
codes, so the command ends with 1, the code of an internal error. A script then reports a fault of the program where the plan is at fault.

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: Which number? → A: 5, as for `studio.song.plan` (a plan that is refused). MG-1406's contract says so.
- Q: Do the message or the list of attempts change? → A: No.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A script sees that the plan is at fault, not the program (Priority: P1)

A person runs the command in a script that decides by the exit code: 5 means "change the plan", 1 means "report a bug".

**Why this priority**: it is the whole fault.

**Independent Test**: run the command with three attempts on a plan whose parts stay silent, and read the exit code and the answer.

**Acceptance Scenarios**:

1. **Given** a plan that gives no note at any seed, **When** the command runs with `--attempts 3`, **Then** it exits 5 with
   `studio.song.attempts_failed`.
2. **Given** the same run, **When** the answer is read, **Then** the message, the list of the three attempts with their reasons and "nothing is
   saved on the draft" are as before.
3. **Given** the table of error codes in the command line guide, **When** a person looks up `studio.song.attempts_failed`, **Then** it says 5.

### Edge Cases

- Some attempts fail and one gives a song: exit 0 as before.
- `--attempts 1`: a refused plan exits 5 with `studio.song.plan`, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command MUST exit 5 when every attempt failed.
- **FR-002**: The error code, the message, the listed attempts and what is stored MUST NOT change.
- **FR-003**: The table of error codes in `docs/cli/README.md` MUST have the row `studio.song.attempts_failed` with 5.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 runs with every attempt failed exits 5 (before: 1).
- **SC-002**: 0 changes in the message, the list and the song.

## Assumptions

- Nothing is sent by this change; the command's consent, budget and no-resend rules stay as they are.
- A script that waited for exit code 1 here has to change; none is known in this repository.
