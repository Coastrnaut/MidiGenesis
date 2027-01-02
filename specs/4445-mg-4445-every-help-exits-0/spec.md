# Feature Specification: Every --help prints to the output and exits 0

**Feature Branch**: `feat/specs-done-0101`

**Created**: 2027-01-01

**Status**: Done earlier under MG-4144; this spec was written afterwards

**Input**: MG-4445: "17 commands still exit 2 or fail at --help. Changed public exit code." AC-1: every command in the
program's own list prints its help and exits 0 [planted: one command with 2].

## Background

Nothing is built under this id. MG-4144 ("help works on every command") did the work and has a spec of its own,
`specs/4144-mg-4144-help-works-on-every-command`. This spec states only what MG-4445 asks and where the proof is.

## Clarifications

### Session 2027-01-01

Autonomous run: recommended defaults taken, nobody was asked.

- Q: Which program's list does AC-1 mean? → A: The song command line: `midigenesis`, `midigenesis_ws` and its `studio` commands. They held the 17 commands.
- Q: Is `-h` part of this id? → A: No. AC-1 names `--help` only; `-h` is in MG-4144 and is checked there.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask any command for its help (Priority: P1)

A person or a script asks a command of `midigenesis` or `midigenesis_ws` how it is used, and gets the usage text and a
success code.

**Why this priority**: a script that checks the exit code took 17 commands for broken.

**Independent Test**: take the commands from the program's own list and ask each one for help.

**Acceptance Scenarios**:

1. **Given** the list of commands of `midigenesis`, **When** each is called with `--help`, **Then** it prints its usage on
   standard output, prints nothing on the error output and exits 0.
2. **Given** the list of commands of `midigenesis_ws` and the catalogue of `midigenesis_ws studio`, **When** each is called
   with `--help`, **Then** the same holds.
3. **Given** a command that isn't in the list, **When** it is called with `--help`, **Then** it stays a wrong call, exit 2.

### Edge Cases

- A command is added later and its name is missing from the general help: the check names it.
- `--help` stands among arguments that would write a file or start a run: help is printed and nothing else happens.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every command in the list of `midigenesis`, of `midigenesis_ws` and of `midigenesis_ws studio` MUST print its
  usage on standard output and exit 0 when `--help` is given.
- **FR-002**: The check MUST take the commands from the program's own list, so that a new command is covered without a
  change to the check.
- **FR-003**: A command that isn't in the list MUST keep exit code 2.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the listed commands exit 0 with a usage text and an empty error output.
- **SC-002**: One listed command that exits with another code makes the check fail and is named.

## Assumptions

- "The program" is the song command line: `midigenesis` and `midigenesis_ws`. Internal build tools that aren't shipped are
  not part of this id (MG-1861 asks about every program).
- The planted fault of AC-1 isn't run: this is none of the five areas that still need one (decision 494). SC-002 rests on
  reading the check, which compares each exit code with 0.
- MG-4144 is still pending on 2027-01-01. Its state and this one are recorded separately.
