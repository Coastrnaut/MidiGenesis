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

- Q: Where does the studio refuse a Claude Code whose help lacks a required flag? → A: When the send is prepared (before the preview and the consent question) and again at Send; the help is read before the first send that needs it, and the result is kept with the program file it came from (see the session of 2026-12-23).
- Q: Which calls give Claude Code tools today? → A: None of the studio's sends and none of the factory's calls pass the MidiGenesis tools; only mg_real_run's tool cells do. So `--mcp-config` and `--allowedTools` are demanded only for those cells; every other required flag is demanded everywhere.
- Q: Is there a last safety check where the command line is built? → A: Yes: the command-line builder refuses with `cli.flags_missing` any flag it would pass that the kept help report marks missing, so no path can start such a call even if an earlier check is skipped.
- Q: What does mg_real_run record when no `--cli-help` file is given? → A: The flag source "no help read"; no optional flag is passed and the parent enforces the turn cap (as when the help lacks `--max-turns`).
- Q: What is a "help that cannot be read"? → A: The program does not start, does not end within 20 s, ends with a code other than 0, or prints only white space; the refusal says which and names no flag.

### Session 2026-12-23

These answers follow an independent reader's findings. Nobody was asked; the recommended answers were taken.

- Q: Which places start a factory run on Claude Code, and does the same check hold for all of them? → A: Three: the command line (`midigenesis_ws factory`), the studio's Run page and the studio's Ask view. One shared check serves all three, before anything is sent. The Ask view makes the check before it shows a plan; the Run page and the command line make it when the run is started, and the plan may have been approved before that (FR-002). A test lists every place that starts Claude Code, and a new place turns it red.
- Q: How long does the answer of a help hold? → A: For the exact program file it came from (its SHA-256; for a launcher script also the version the program names). When that changes, the version and the help are asked again before the next call. A changed version between the studio's preview and Send refuses that send, because the consent and the preview name the version.
- Q: What happens to a factory run when Claude Code changes in the middle? → A: The check is made again before every song. When it refuses, that song is not sent, the run stops with `factory.claude_check` and the songs left stay open.
- Q: What does a tool loop of mg_real_run do when nothing confirms `--max-turns` or `--resume`? → A: Neither is passed. The runner ends the program itself after the last turn of the budget and records `enforced_by_parent`. The final turn without tools needs `--resume`; when that is not confirmed it is refused with `cli.flags_missing`.
- Q: Does that final turn work with the real Claude Code? → A: No. Its help says that a session started with `--no-session-persistence` cannot be resumed, and every tool loop is started with that flag. The final turn works only with the stand-in.
- Q: May the studio's window stand still while Claude Code is searched for? → A: No. "Find Claude Code" waits beside the window. Asking an updated or unreadable program again when a send is prepared, or when the Ask view makes a plan, may still hold the window, for at most 60 s (the version and two reads of the help, 20 s each).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A Claude Code without a required flag is refused before anything starts (Priority: P1)

A person chooses the Claude Code backend in the studio, or starts a factory batch on a CLI arm. The installed Claude Code's
help does not list one of the flags the backend needs. The studio or the factory refuses with `cli.flags_missing`, names
the missing flag before anything is sent (when exactly: FR-002), so no call starts.

**Why this priority**: a missing isolation flag would run a cell without the rules the owner approved (CLAUDE.md CLI
exception).

**Independent Test**: a stand-in program whose help lacks one required flag; studio and factory refuse with the code and
the flag's name; the stand-in's call counter shows no start other than `--version` and `--help`.

**Acceptance Scenarios**:

1. **Given** a stand-in whose help lacks `--no-session-persistence`, **When** the studio's Claude Code backend is chosen
   and a send is prepared, **Then** it refuses with `cli.flags_missing` naming `--no-session-persistence`, before consent
   and preview, and starts no call (AC-1).
2. **Given** the same stand-in, **When** a factory batch starts on a CLI arm from the command line, from the studio's Run
   page or from the studio's Ask view, **Then** each refuses with `cli.flags_missing` naming the flag
   before the first send, the Ask view already before it shows the plan (AC-1).
3. **Given** a stand-in whose help cannot be read (exits non-zero, times out or prints nothing) twice, and no earlier help
   of the same program file is stored, **When** a send starts, **Then** it refuses with `cli.flags_missing` naming each needed
   flag that could not be confirmed, and starts no call; **Given** the same with a stored help of that program file that lists
   every needed flag, **Then** the call goes on (lead ruling 2026-12-23).
4. **Given** the planted fault "the flag check's result is ignored", **When** the tests run, **Then** at least one fails.
5. **Given** a program that was checked and then replaced by one whose help lacks a needed flag, under the same path,
   **When** the next send is prepared, sent or started as a factory run, **Then** the new program's help is read and the
   call is refused naming the flag.
6. **Given** a factory run of three songs whose program is replaced in the same way after the first song, **When** the
   second song is due, **Then** it is not sent, the run stops with `factory.claude_check`, and the third stays untouched.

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
3. **Given** a tool loop without a confirmed `--max-turns`, **When** it reaches its turn budget, **Then** the runner ends the
   program, the loop reads as it does with the flag, and the record says `enforced_by_parent`.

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
- The help was read before (the program was found earlier in the session) and the program file is the same: the kept answer
  is used, not a second read.
- The program file changed since its help was read (Claude Code updated itself): the kept answer no longer counts; the new
  file is asked for its version and its help.
- The program is a launcher script, which stays the same when the program behind it is updated: its version is asked before
  each call, and a changed version makes the kept answer void.
- The program file cannot be read, or the new program names no version: refused with `cli.binary_unreadable` or
  `cli.version_unreadable`; nothing is sent.
- A single call carries no system prompt: `--system-prompt` is still demanded, as every other flag of the table that is
  not for tools only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio's Claude Code backend and the factory's CLI start refuse with `cli.flags_missing` when the flag
  check reports a missing required flag for the call they will make; the message names each missing flag in table order
  and says that nothing was sent.
- **FR-002**: The refusal of FR-001 comes when the send is prepared, before the consent question, before the preview and
  before any call other than `--version` and `--help`, and again at Send. In the factory one shared check
  serves the three starting places (command line, Run page, Ask view), always before anything is sent. The Ask view makes it before it
  shows the plan, so before the person can approve. On the Run page and on the command line, making the plan starts no program, and the
  person may approve the plan first; the check comes at Start (`factory run`), and when it refuses, nothing is sent and the approval is
  not used.
- **FR-003** (lead ruling 2026-12-23): When the help cannot be read (no normal exit, exit code not 0, time-out, empty
  output), it is read once more. If it still cannot be read, the last help read in full from the same program file (same
  SHA-256 and version), stored when it was read, confirms the flags. A call is refused with `cli.flags_missing` only when a
  flag it needs cannot be confirmed, and the message names that flag. An unreadable help alone stops nothing; nothing is
  ever sent without a needed isolation flag.
- **FR-004**: `--mcp-config` and `--allowedTools` count as required only for a call that gives Claude Code tools; for a call
  without tools their absence is not a refusal.
- **FR-005**: `mg_real_run` without `--cli-help` passes no optional flag, in a single request and in a tool loop, and
  records the flag source as "no help read"; with `--cli-help` it keeps today's check and passes only what that help
  lists. In a tool loop without a confirmed `--max-turns` the runner keeps the turn budget itself; a final turn that needs
  an unconfirmed `--resume` is refused with `cli.flags_missing`. Known limit: every tool loop is started with
  `--no-session-persistence`, and Claude Code cannot resume such a session, so the final turn works only with the stand-in.
- **FR-006**: A test compares the fullest command line with the flag table in both directions (AC-5).
- **FR-007**: The API and offline paths are unchanged; no provider is contacted by any check.
- **FR-008**: The command-line builder refuses with `cli.flags_missing` any flag it would pass that the program's help
  report marks missing (last safety check for every path). A call that comes without any help report is refused too, unless
  the caller says openly that no help was asked for (only `mg_real_run` without `--cli-help`).
- **FR-009**: A help report counts only for the program file it was read from (SHA-256; for a launcher script also the
  version). No call starts from another file on it; the version and the help are asked again first. `mg_real_run` asks
  nothing: a changed program file is refused with `cli.flags_missing`, the refused request or tool loop is in the run's
  records, and nothing more starts.
- **FR-010**: The factory makes the check again before every song. A refusal there sends nothing, stops the run with
  `factory.claude_check` and leaves the songs that are left untouched.
- **FR-011**: While "Find Claude Code" waits for the program, the studio's window goes on working.
- **FR-012**: A test names every place that starts Claude Code and every caller of the shared check; a new place fails it.

### Key Entities

- **Flag table**: MG-1205's list of required, optional and forbidden flags with their purposes.
- **Flag report**: the result of checking a help text against the table (present rows, missing required flags).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a stand-in lacking a required flag, 0 calls start from each of the four paths (a single studio send, the
  command line's factory, the Run page, the Ask view), and the message names that flag (one test per path).
- **SC-002**: With a help unreadable twice and no stored help, 0 calls start and the message names the unconfirmed flags;
  with a stored help of the same program file, the call goes on.
- **SC-003**: Both planted faults (result ignored; a table row removed) make at least one test fail.
- **SC-004**: Without `--cli-help`, `mg_real_run`'s command lines, planned and run, single request and tool loop, hold no
  optional flag.
- **SC-005**: A call without a help report, and one with a report that marks a passed flag missing, build 0 command lines.
- **SC-006**: After the program file is replaced by one that lacks a needed flag, 0 further calls start: single send, new
  factory run, and the rest of a running factory run.
- **SC-007**: While the search for Claude Code takes 600 ms, a 20 ms timer in the window fires at least 5 times.
- **SC-008**: A file that starts a program and is not on the list makes the list test fail.

## Assumptions

- `cli.flags_missing` is the code for both the studio and the factory (ledger wording); the factory keeps its other codes.
- Which calls use tools is known before the send (the call's tool list); the studio's role tasks with MCP tools count as
  calls with tools.
- Tests use the fake stand-in program only; `claude` is never run.
