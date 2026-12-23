# Feature Specification: Claude Code is not used when its help lacks a flag we need (MG-4116)

**Feature Branch**: `feat/mg-4116-required-flags`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-4116 (re-check of MG-1205, 2026-12-22; predecessor MG-1205). The studio and the factory read Claude
Code's `--help` and run the flag check of MG-1205, but use only its answer for `--effort` and ignore that a required flag
is missing (the studio's program probe, the factory's start, the invoker). `mg_real_run` passes `--max-turns` unchecked when
no `--cli-help` file is given. A Claude Code that lacks a flag we rely on (for example `--strict-mcp-config` or
`--no-session-persistence`) could then run without the isolation the owner's rules require.

## Clarifications

### Session 2026-12-22

- Q: Where does the studio refuse a Claude Code whose help lacks a required flag? → A: When the send is prepared (before the preview and the consent question) and again at Send; the help is read once when the program is found, and the result is kept with the program.
- Q: Which calls give Claude Code tools today? → A: None of the studio's sends and none of the factory's calls pass the MidiGenesis tools; only mg_real_run's tool cells do. So `--mcp-config` and `--allowedTools` are demanded only for those cells; every other required flag is demanded everywhere.
- Q: Is there a last safety check where the command line is built? → A: Yes: the command-line builder refuses with `cli.flags_missing` any flag it would pass that the kept help report marks missing, so no path can start such a call even if an earlier check is skipped.
- Q: What does mg_real_run record when no `--cli-help` file is given? → A: The flag source "no help read"; no optional flag is passed and the parent enforces the turn cap (as when the help lacks `--max-turns`).
- Q: What is a "help that cannot be read"? → A: The program does not start, does not end within 20 s, ends with a code other than 0, or prints only white space; the refusal says which and names no flag.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A Claude Code without a required flag is refused before anything starts (Priority: P1)

A person chooses the Claude Code backend in the studio, or starts a factory batch on a CLI arm. The installed Claude Code's
help does not list one of the flags the backend needs. The studio or the factory refuses with `cli.flags_missing`, names
the missing flag, and does so before the consent question and the preview, so no call starts.

**Why this priority**: a missing isolation flag would run a cell without the rules the owner approved (CLAUDE.md CLI
exception).

**Independent Test**: a stand-in program whose help lacks one required flag; studio and factory refuse with the code and
the flag's name; the stand-in's call counter shows no start other than `--version` and `--help`.

**Acceptance Scenarios**:

1. **Given** a stand-in whose help lacks `--no-session-persistence`, **When** the studio's Claude Code backend is chosen
   and a send is prepared, **Then** it refuses with `cli.flags_missing` naming `--no-session-persistence`, before consent
   and preview, and starts no call (AC-1).
2. **Given** the same stand-in, **When** a factory batch starts on a CLI arm, **Then** it refuses with `cli.flags_missing`
   naming the flag before consent and before the first send (AC-1).
3. **Given** a stand-in whose help cannot be read (exits non-zero, times out or prints nothing) twice, and no earlier help
   of the same program file is stored, **When** a send starts, **Then** it refuses with `cli.flags_missing` naming each needed
   flag that could not be confirmed, and starts no call; **Given** the same with a stored help of that program file that lists
   every needed flag, **Then** the call goes on (lead ruling 2026-12-23).
4. **Given** the planted fault "the flag check's result is ignored", **When** the tests run, **Then** at least one fails.

### User Story 2 - Tool flags are demanded only where tools are used (Priority: P2)

`--mcp-config` and `--allowedTools` are needed only when the call gives Claude Code the MidiGenesis tools. A Claude Code
whose help lacks them may still serve calls without tools; a call with tools is refused (AC-3).

**Acceptance Scenarios**:

1. **Given** a help without `--mcp-config` and `--allowedTools`, **When** a call without tools is prepared, **Then** it
   is not refused for them.
2. **Given** the same help, **When** a call with tools is prepared, **Then** it is refused with `cli.flags_missing`
   naming both.

### User Story 3 - mg_real_run passes no unchecked optional flag (Priority: P2)

Without `--cli-help`, `mg_real_run` passes no optional flag (`--max-turns`, `--effort`): the parent enforces the turn cap
and the record says the flags were not checked (AC-4).

**Acceptance Scenarios**:

1. **Given** no `--cli-help` file, **When** a CLI run is planned, **Then** the command line holds neither `--max-turns`
   nor `--effort`, and the record's flag source says no help was read.
2. **Given** a `--cli-help` file that lists `--max-turns`, **When** planned, **Then** `--max-turns` is passed as today.

### User Story 4 - The fullest command line matches the flag table (Priority: P2)

The fullest command line the backend can build (tools, every optional flag) is compared with the flag table: every flag on
it is a table row, and every required row is on it (AC-5).

**Acceptance Scenarios**:

1. **Given** the fullest command line, **When** compared, **Then** no flag is missing from the table and no required row
   is missing from the line.
2. **Given** the planted fault "a row removed from the table", **When** the tests run, **Then** the comparison fails.

### Edge Cases

- Several required flags are missing: all of them are named, in table order.
- The help lists a flag only in its short form (`-p`): it counts as present, as MG-1205 reads it today.
- The forbidden `--bare` is listed in the help: that is normal and changes nothing (it is never passed).
- The fake stand-in of the tests: the same check runs on its help; no exception for it.
- The help was read before (the program was found earlier in the session): the stored report is used, not a second read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio's Claude Code backend and the factory's CLI start refuse with `cli.flags_missing` when the flag
  check reports a missing required flag for the call they will make; the message names each missing flag in table order
  and says that nothing was sent.
- **FR-002**: The refusal of FR-001 comes when the send is prepared, before the consent question, before the preview and
  before any call other than `--version` and `--help`, and again at Send.
- **FR-003** (lead ruling 2026-12-23): When the help cannot be read (no normal exit, exit code not 0, time-out, empty
  output), it is read once more. If it still cannot be read, the last help read in full from the same program file (same
  SHA-256 and version), stored when it was read, confirms the flags. A call is refused with `cli.flags_missing` only when a
  flag it needs cannot be confirmed, and the message names that flag. An unreadable help alone stops nothing; nothing is
  ever sent without a needed isolation flag.
- **FR-004**: `--mcp-config` and `--allowedTools` count as required only for a call that gives Claude Code tools; for a call
  without tools their absence is not a refusal.
- **FR-005**: `mg_real_run` without `--cli-help` passes no optional flag and records the flag source as "no help read";
  with `--cli-help` it keeps today's check.
- **FR-006**: A test compares the fullest command line with the flag table in both directions (AC-5).
- **FR-007**: The API and offline paths are unchanged; no provider is contacted by any check.
- **FR-008**: The command-line builder refuses with `cli.flags_missing` any flag it would pass that the program's help
  report marks missing (last safety check for every path).

### Key Entities

- **Flag table**: MG-1205's list of required, optional and forbidden flags with their purposes.
- **Flag report**: the result of checking a help text against the table (present rows, missing required flags).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a stand-in lacking any one required flag, 0 calls start in the studio and the factory, and the message
  names that flag (one test per path).
- **SC-002**: With a help unreadable twice and no stored help, 0 calls start and the message names the unconfirmed flags;
  with a stored help of the same program file, the call goes on.
- **SC-003**: Both planted faults (result ignored; a table row removed) make at least one test fail.
- **SC-004**: Without `--cli-help`, `mg_real_run`'s planned command line holds no optional flag.

## Assumptions

- `cli.flags_missing` is the code for both the studio and the factory (ledger wording); the factory keeps its other codes.
- Which calls use tools is known before the send (the call's tool list); the studio's role tasks with MCP tools count as
  calls with tools.
- Tests use the fake stand-in program only; `claude` is never run.
